# Groceries

[English](#english) | [Русский](#русский)

## English

**Groceries** is a fast application center for Arch Linux, written in C with
GTK4 and libadwaita. It installs, updates and removes packages from the official
repositories via **libalpm**, and manages **Flatpak** applications and runtimes.

The user interface is modelled after GNOME Software.

- **Language:** C17 (GLib / GObject / GIO)
- **UI:** GTK4 + libadwaita
- **Backends:** libalpm (Arch repositories), libflatpak
- **Metadata:** AppStream + libxmlb
- **Localization:** gettext (English, Russian)
- **License:** GPL-3.0-or-later
- **App ID:** `org.svyata.Groceries`

### Architecture

The GUI runs unprivileged. Package transactions are performed by a privileged
D-Bus service, `groceries-daemon`, guarded by polkit — because libalpm requires
root and holds a lock on the pacman database.

```
 GUI (GTK4/libadwaita, no root)          groceries-daemon (root, system D-Bus)
   window / pages  <-- AppStream cache     polkit auth
   plugin loader ------------------------>  ALPM backend (libalpm)
   Flatpak backend (user)                   Flatpak backend (system)
```

### Building

```sh
meson setup build
ninja -C build
```

Optional backends can be toggled with `-Dalpm=enabled|disabled|auto` and
`-Dflatpak=enabled|disabled|auto`.

### Development plan

See [PLAN.md](PLAN.md).

## Русский

**Продукты** (Groceries) — быстрый центр приложений для Arch Linux на языке C
с GTK4 и libadwaita. Устанавливает, обновляет и удаляет пакеты из официальных
репозиториев через **libalpm**, а также управляет приложениями и средами
**Flatpak**.

Интерфейс повторяет GNOME Software.

- **Язык:** C17 (GLib / GObject / GIO)
- **Интерфейс:** GTK4 + libadwaita
- **Бэкенды:** libalpm (репозитории Arch), libflatpak
- **Метаданные:** AppStream + libxmlb
- **Локализация:** gettext (английский, русский)
- **Лицензия:** GPL-3.0-or-later
- **App ID:** `org.svyata.Groceries`

### Архитектура

GUI работает без прав root. Транзакции пакетов выполняет привилегированный
D-Bus-сервис `groceries-daemon` под контролем polkit — так как libalpm требует
root и держит блокировку базы данных pacman.

### Сборка

```sh
meson setup build
ninja -C build
```

### План разработки

См. [PLAN.md](PLAN.md).
