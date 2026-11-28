# Groceries / «Продукты» — план разработки

> Центр приложений для Arch Linux на C. Бэкенды: **libalpm** и **Flatpak**.
> UI: GTK4 + libadwaita, визуально повторяющий GNOME Software.
> Локализация: EN, RU (минимум). Лицензия: **GPL-3.0-or-later**.
> App ID: **`org.svyata.Groceries`**.

## Среда разработки (проверена на целевой машине)

| Компонент | Версия / наличие |
|---|---|
| `libalpm` (pacman) | **16.0.1** (`/usr/include/alpm.h`) |
| GTK | **4.24.2** |
| libadwaita | **1.10.0** |
| flatpak (libflatpak) | **1.18.6** |
| appstream (libappstream) | **1.2.3** |
| libxmlb | есть (`/usr/include/libxmlb-2`) |
| Сборка/локализация | gcc, meson, ninja, gettext, glib-compile-resources, appstreamcli, xsltproc, flatpak-builder, desktop-file-validate |
| Отсутствует | `blueprint-compiler`, `itstool`, `valgrind`, `clang` (нужно добавить как `makedepends` при необходимости) |

---

## 1. Цели и границы

**Цель:** нативный центр приложений для Arch Linux на C, максимально быстрый, с бэкендами
**libalpm** (репозитории Arch) и **Flatpak**, визуально повторяющий **GNOME Software**
(GTK4 + libadwaita), с локализацией EN/RU.

**В скоупе v1.0**
- Обзор/Explore (баннеры, категории, подборки), Поиск, Установлено, Обновления, Страница приложения.
- Установка/удаление/обновление через libalpm и Flatpak (user+system).
- Метаданные AppStream, скриншоты, описания, лицензии, размеры, зависимости.
- Локализация UI + метаданных (en, ru).

**Вне скоупа v1.0 (v1.x+)**
- Отзывы/рейтинги (ODRS/ODE), fwupd/прошивки, Snap, контейнеры, родительский контроль.

**Ключевое архитектурное следствие требований**
`libalpm` меняет систему только под root'ом и держит лок на `/var/lib/pacman/db.lck`.
GUI не может (и не должен) их выполнять. Значит нужен **привилегированный демон по D-Bus +
polkit** — как `pamac-daemon` / PackageKit. Это центральное решение проекта.

---

## 2. Технологический стек

- **Язык:** C17, GLib/GObject/GIO (объектная модель, main loop, асинхронность через
  `GTask`/`GAsyncResult`), никакого C++/Rust — по требованию «быстро на C».
- **UI:** GTK4 + libadwaita (те же виджеты, что и в актуальном GNOME Software).
- **Сборка:** Meson (>=1.0) + Ninja, модуль `gnome` для пост-обработки.
- **Локализация:** gettext (`i18n` модуль Meson), `po/`; переводы `.desktop`/`.metainfo`
  через `msgfmt --desktop` и `appstreamcli`/`itstool`.
- **Метаданные:** libappstream (`AsPool`, `AsComponent`) + **libxmlb** (`XbSilo`) для кэша
  и мгновенного поиска.
- **Backends:** libalpm 16 и libflatpak.
- **D-Bus/polkit:** `GDBus` (system bus), интерфейс `org.svyata.Groceries.Daemon`,
  policy `org.svyata.Groceries`.
- **UI-разметка:** XML `.ui`, либо Blueprint `.blp` (потребуется `blueprint-compiler` в `makedepends`).

**Лицензия.** Проект — **GPL-3.0-or-later**. Это совместимо с адаптацией `.ui` и структуры
окна GNOME Software (тоже GPL-3.0-or-later), что и даёт «пиксель-в-пиксель».

---

## 3. Архитектура

```
                    +-------------------------------------------+
                    |  GUI-процесс (без root) — GTK4/libadwaita  |
                    |                                           |
                    |   Окно и страницы <--- AppStream/XMLB     |
                    |        |                  кэш (поиск)       |
                    |   Plugin Loader                           |
                    +-------+--------------------------+--------+
                            |                          |
              +-------------v----------+   +-----------v---------------------+
              | Рабочие потоки GUI     |   | groceries-daemon                |
              | Flatpak backend (user) |   | (root, system D-Bus)            |
              +------------------------+   |   polkit auth                   |
                                           |   ALPM backend  — libalpm 16    |
                                           |   Flatpak backend — system      |
                                           +---------------------------------+
```

**Логические слои**
1. **Ядро/модель** — `GsApp` (уникальный ID вида `source:id`, например `system/firefox`
   и `flatpak/org.mozilla.firefox/x86_64/stable`), `GsAppList`, `GsCategory`.
2. **Интерфейс бэкенда** `GsPlugin` — асинхронные vfunc'ы: `list_installed`, `search`,
   `get_details`, `install`, `remove`, `update`, `refresh_metadata`, `launch`. Один loader
   агрегирует результаты нескольких бэкендов и дедуплицирует по AppStream-ID.
3. **Бэкенды** — ALPM и Flatpak; user-Flatpak в процессе GUI, системные операции — через демон.
4. **Метаданные** — построение XMLB-кэша из системного AppStream + Flatpak-экспортов +
   матчинг компонентов на пакеты по `<pkgname>`/`<launchable>`.
5. **UI** — страницы на libadwaita.

**Почему XMLB-кэш критичен для «быстро»:** GNOME Software ищет по каталогу через
скомпилированный `XbSilo`. Строим силос один раз в `~/.cache/groceries/appstream.xmlb`
и инвалидируем по mtime/версии каталогов. Поиск XPath по ~50 тыс. компонентов —
миллисекунды, без блокировки UI. Все backend-операции — в worker-потоках, UI обновляется
сигналами на главном потоке.

---

## 4. Бэкенд ALPM (детально)

**Чтение (без root, в GUI или демоне):**
- `alpm_initialize(root, dbpath, &err)`, настройка `dbpath`/`gpgdir`/`logfile`.
- `alpm_parse_config(handle, cb, NULL)` — уважать `/etc/pacman.conf` (`Include`, зеркала,
  `IgnorePkg`, `HoldPkg`, `SigLevel`, `ParallelDownloads`).
- `alpm_register_syncdb()` по репозиториям, `alpm_db_get_pkgcache()` → установленные и
  доступные пакеты; `alpm_pkg_get_*` для деталей (размер, зависимости, группы, packager,
  builddate, причина установки).

**Запись (только в демоне под root):**
- `alpm_trans_init/add_pkg/remove_pkg`, `alpm_trans_prepare` → разбор вопросов и конфликтов,
  `alpm_trans_commit`, `alpm_trans_release`.
- `alpm_sync_sysupgrade` для обновлений, `alpm_db_update` для `-Sy`, `alpm_fetch_pkgurl`
  для загрузок.
- Прогресс: `alpm_option_set_eventcb` (`ALPM_EVENT_*`: download/upgrade/scriptlet/hook),
  вопросы: `alpm_option_set_questioncb` (выбор провайдера, замена пакета, конфликты).
- **ALPM-хуки** (`/usr/share/libalpm/hooks`) выполняются на `commit` — транслировать их
  вывод в UI.
- Проверка подписей через `gpgme` + `archlinux-keyring` (зависимость рантайма).
- Аккуратная обработка `db.lck` (в т.ч. устаревший лок) и повторный вход после сбоя.

**Проблема привилегий — решение:** `groceries-daemon` как systemd-сервис на system bus;
каждый изменяющий метод защищён polkit-действием
(`org.svyata.Groceries.install/remove/update`). Это изолирует libalpm в один процесс
(отсутствие гонок за БД), даёт один лок и позволяет качать/ставить асинхронно,
не блокируя GUI.

---

## 5. Бэкенд Flatpak (детально)

- Установки: `flatpak_installation_new_user()` и `flatpak_installation_new_system()`.
- Список: `flatpak_installation_list_installed_refs`, `_list_installed_refs_for_update`,
  `_list_remote_refs_sync`, ремоты через `flatpak_installation_list_remotes`.
- Операции: `flatpak_transaction_new_for_installation` +
  `flatpak_transaction_add_install/_add_update/_add_uninstall` → `flatpak_transaction_run`;
  прогресс — сигналы `new-operation`/`operation-done`/`operation-error` и объекты
  `FlatpakTransactionProgress`.
- Обновление AppStream Flatpak: `flatpak_installation_update_appstream_full()`.
- Запуск установленного: `flatpak_installation_launch`.
- **Права/разрешения** (страница Permissions как в GNOME Software): парсинг метаданных
  рефа (`context`/`socket`/`filesystem`) через хелперы libflatpak; отображение категориями
  (Network, Filesystem, Devices).
- System-операции идут через тот же демон + polkit, либо через собственный polkit Flatpak.

---

## 6. Метаданные и матчинг

- Каталоги: системные `app-info`/`swcatalog` (libappstream знает свои пути) +
  Flatpak-экспорты (`/var/lib/flatpak/appstream/...`).
- `AsPool` для парсинга; построение XMLB-silo и индексов по `id`, `pkgname`, `launchable`,
  `keywords`, `categories`.
- **Матчинг ALPM↔AppStream** по компоненту `<pkgname>`/предоставлению и `desktop-id`.
  Пакеты без метаданных показываются как «обычные» записи (имя/описание/размер из pacman) —
  это известное ограничение, оформляем отдельным стилем карточки.

---

## 7. UI: повтор GNOME Software

Структура окна (libadwaita), которую воспроизводим 1:1:
- `AdwApplicationWindow` + `AdwToolbarView`/`AdwHeaderBar`, `AdwNavigationSplitView`
  (сайдбар), `AdwToastOverlay`.
- Страницы: **Explore** (баннеры `AdwCarousel` + плитки), **Search** (инкрементальный ввод),
  **Installed** (список/группировка), **Updates** (сгруппированные обновления +
  «Обновить всё»), **Details** (заголовок, кнопка Установить/Удалить/Открыть, скриншоты
  `AdwCarousel`, описание, права, изменения, зависимости).
- Компоненты плиток/строк (`GsAppTile`, `GsAppRow`), `AdwStatusPage` для пустых состояний
  и ошибок, `AdwSpinner` для загрузки, отложенная подгрузка иконок/скриншотов.

«Пиксель-в-пиксель» достигается тем, что используем **те же виджеты, отступы (12/18/24 px
по HIG) и иерархию**, что и GNOME Software; для сверки — эталонные скриншоты и сравнение
с реальным окном (harness описан в тестах).

---

## 8. Локализация (en, ru и далее)

- `po/LINGUAS` = `ru` (и `en` как база; исходные строки — английские).
- `po/POTFILES.in`, генерация `.pot` через `xgettext`, сборка — `i18n.gettext('groceries',
  preset: 'glib')`.
- Переводимые `.desktop` (`Name[ru]=Продукты`) и `.metainfo.xml`
  (`<name xml:lang="ru">Продукты</name>`, описания по локалям) — через `msgfmt --desktop`
  и `appstreamcli`/`itstool`.
- GSettings-строки, размеры/числа/даты — через GLib (локаль-зависимо). Каркас сразу делаем
  i18n-ready, чтобы добавлять языки без переписывания.

---

## 9. Структура репозитория

```
groceries/
├─ meson.build, meson_options.txt, COPYING (GPL-3.0), README.md
├─ data/
│  ├─ org.svyata.Groceries.desktop.in
│  ├─ org.svyata.Groceries.metainfo.xml
│  ├─ org.svyata.Groceries.gschema.xml
│  ├─ icons/                     # символические + масштабируемые
│  ├─ polkit/org.svyata.Groceries.policy
│  ├─ dbus/org.svyata.Groceries.Daemon.service
│  └─ systemd/groceries-daemon.service
├─ po/  (LINGUAS, POTFILES.in, ru.po, …)
├─ src/
│  ├─ main.c, gs-application.{c,h}
│  ├─ core/      gs-app, gs-app-list, gs-category, gs-plugin.h, gs-plugin-loader
│  ├─ backends/alpm/     gs-plugin-alpm, gs-alpm-utils
│  ├─ backends/flatpak/  gs-plugin-flatpak, gs-flatpak-utils
│  ├─ metadata/  gs-appstream (XMLB-кэш), gs-desktop
│  ├─ daemon/    groceries-daemon.c, org.svyata.Groceries.Daemon.xml
│  └─ ui/        gs-window, gs-overview-page, gs-installed-page,
│                gs-updates-page, gs-details-page, gs-search-page,
│                gs-app-tile, gs-app-row, *.ui/.blp
└─ tests/        fixtures/, *.c
```

**Идентификаторы/бренд**

| Поле | Значение |
|---|---|
| Имя | Groceries / «Продукты» |
| App ID | `org.svyata.Groceries` |
| Бинарник | `groceries` |
| Демон | `groceries-daemon`, шина `org.svyata.Groceries.Daemon` |
| polkit | `org.svyata.Groceries.*` |
| D-Bus-имя | `org.svyata.Groceries` |
| Лицензия | GPL-3.0-or-later |

---

## 10. План по этапам (roadmap)

```
P0 Скелет, Meson, i18n, D-Bus/polkit каркас        ~1.5 нед.
P1 Модель GsApp + Plugin Loader                    ~2.5 нед.
P2 Flatpak read (списки, детали, поиск)            ~2.5 нед.
P3 ALPM read-only (pacman.conf, DB)                ~3 нед.
P4 AppStream + XMLB-кэш, матчинг                   ~3 нед.
P5 Каркас окна GNOME Software                      ~3.5 нед.
P6 Страницы Overview/Search/Installed              ~3.5 нед.
P7 Updates + Details                               ~2.5 нед.
P8 Flatpak install/remove/update                   ~3 нед.
P9 Демон ALPM + polkit, транзакции (крит. путь)    ~4 нед.
P10 i18n ru, a11y, пиксель-прогон                  ~2.5 нед.
P11 Тесты, упаковка PKGBUILD, релиз                ~3 нед.
```

Итого ориентировочно **~10–12 недель** для одного разработчика при параллелизации
P2/P3/P4/P5–P7.

**P0. Скелет и инфраструктура**
- Meson-проект, `gnome.post_install`, сборка пустого окна.
- GSettings-схема, `.desktop`, `.metainfo.xml`, иконка-заглушка.
- Каркас gettext, `ru.po` с парой строк.
- Заготовки D-Bus-интерфейса и polkit-policy, systemd-unit демона-заглушки.
- `meson_options.txt`: `alpm=enabled`, `flatpak=enabled`.

**P1. Ядро модели**
- `GsApp` (уникальный ID, свойства), `GsAppList`, `GsCategory`.
- Интерфейс `GsPlugin` (async vfunc'ы), `GsPluginLoader` (агрегация/дедуп).
- Механизм worker-потоков (`GTask`) и диспетчеризация сигналов в UI-поток.

**P2. Flatpak: чтение**
- Инициализация user/system installations, ремоты, списки установленных/доступных,
  детали, запуск. Влить как `GsPlugin`.

**P3. ALPM: чтение**
- Открытие handle, `alpm_parse_config`, syncdb, перечисление установленного/доступного,
  детали, группы, зависимости.
- Производительность: единичное открытие handle, кэш в памяти, без блокировки UI.

**P4. Метаданные**
- `AsPool` + построение XMLB-silo и инвалидация кэша.
- Матчинг компонент↔pacman-пакет и ↔Flatpak-ref; объединение дубликатов (один app,
  несколько источников).

**P5. Каркас UI**
- `AdwApplicationWindow`, sidebar (`AdwNavigationSplitView`), хедер, тосты, навигация.
- Тёмная/светлая тема, HIG-отступы.

**P6. Страницы Overview/Search/Installed**
- Баннеры (`AdwCarousel`), категории, плитки, incremental search, группировка
  установленного, статусы загрузки/пустоты.

**P7. Updates + Details**
- Сгруппированные обновления, «обновить всё», прогресс; страница приложения
  (скриншоты, права, зависимости, изменения).

**P8. Flatpak: транзакции**
- Установка/удаление/обновление с прогрессом и обработкой ошибок; системные — через polkit.

**P9. Демон ALPM + транзакции (критический путь)**
- `groceries-daemon`, D-Bus API + polkit, очередь запросов, `trans_prepare/commit`,
  обработка конфликтов/провайдеров, хуки, подписи, прогресс.
- Тесты в изолированном `root`/`dbpath`.

**P10. Локализация, доступность, пиксель-прогон**
- Полный `ru.po`, переводы .desktop/metainfo, a11y (ATK/atspi, клавиатура),
  сверка скриншотов с GNOME Software.

**P11. Тесты, упаковка, релиз**
- Юнит/интеграционные тесты, ASAN, `PKGBUILD`, релиз 1.0.

---

## 11. Тестирование и контроль качества

- **Юнит-тесты:** GLib `GTest` (`g_test_add_func`), запуск через Meson `test()`.
- **ALPM в изоляции:** тесты на `alpm_initialize` с временными `root`/`dbpath` и
  fixture-конфигом (`alpm_parse_config`) — реальная система не затрагивается.
  Проверяем резолвинг зависимостей, конфликты, провайдеров.
- **Flatpak в изоляции:** временная установка через `FLATPAK_USER_DIR`/temp-путь,
  фиктивные ремоты.
- **UI/pixel-perfect:** эталонные PNG GNOME Software + сравнение (скриншот окна + diff,
  пороги по HIG-отступам); обход дерева виджетов через AT-SPI;
  `gtk4-builder-tool validate` для `.ui`.
- **Статический анализ/память:** `-Wall -Wextra -Werror`, `gcc -fanalyzer`
  (clang/valgrind в системе нет — при необходимости добавить как `makedepends`).
- **Метаданные:** `appstreamcli validate` для нашего `.metainfo.xml`,
  `desktop-file-validate` для `.desktop`.

---

## 12. Риски и меры

| Риск | Влияние | Мера |
|---|---|---|
| Root-требования libalpm | высокое | Демон + polkit (PackageKit/pamac-подобный), изоляция libalpm в одном процессе |
| Полное покрытие AppStream для pacman-пакетов | среднее | Fallback-карточки из данных pacman; сопоставление по `pkgname`/`launchable` |
| Паритет с pacman (hooks, `IgnorePkg`, `SigLevel`, конфликты, выбор провайдера) | высокое | `alpm_parse_config` + `questioncb`/`eventcb`, интеграционные тесты на fixtures |
| Потокобезопасность libalpm | высокое | Один handle на процесс/поток с сериализацией; каждая транзакция — эксклюзивно |
| «Пиксель-в-пиксель» vs лицензия | среднее | Проект под GPL-3.0-or-later, если адаптируем UI GNOME Software |
| Groceries как Flatpak не имеет доступа к host libalpm | среднее | Основная поставка — `PKGBUILD`; опциональный Flatpak-режим только с Flatpak-бэкендом |
| Отзывы/рейтинги (сеть/приватность) | низкое | Вынести в v1.x, за фича-флагом |
| Отсутствие `blueprint-compiler`/`itstool` | низкое | Добавить в `makedepends` либо писать `.ui` вручную |

---

## 13. Немедленные шаги (старт P0)

1. Зафиксировано: лицензия **GPL-3.0-or-later**, App ID **`org.svyata.Groceries`**.
2. `meson.build` + `gnome`-модуль; пустое `AdwApplicationWindow` собирается и запускается.
3. `meson_options.txt` (alpm/flatpak), `add_project_arguments`.
4. GSettings-схема, `.desktop.in`, `.metainfo.xml`, символическая иконка.
5. Каркас gettext + `po/LINGUAS` (`ru`) + первая строка `ru.po`.
6. D-Bus XML-интерфейс + polkit-policy + systemd-unit демона-заглушки (демон стартует,
   отвечает `Ping`).
7. `tests/meson.build` с одним smoke-тестом.
