# data/meson.build

# Desktop entry
install_data ('org.svyata.Groceries.desktop.in',
  install_dir: datadir / 'applications',
  rename: 'org.svyata.Groceries.desktop',
)

# GSettings schema
install_data ('org.svyata.Groceries.gschema.xml',
  install_dir: datadir / 'glib-2.0' / 'schemas',
)

# AppStream metadata
install_data ('org.svyata.Groceries.metainfo.xml',
  install_dir: datadir / 'metainfo',
)

# Custom CSS
install_data ('style.css',
  install_dir: pkgdatadir,
)

# Icons
install_data ('icons/hicolor/scalable/apps/org.svyata.Groceries.svg',
  install_dir: datadir / 'icons' / 'hicolor' / 'scalable' / 'apps',
)
install_data ('icons/hicolor/symbolic/apps/org.svyata.Groceries-symbolic.svg',
  install_dir: datadir / 'icons' / 'hicolor' / 'symbolic' / 'apps',
)

# D-Bus interface description (for clients / documentation)
install_data ('dbus/org.svyata.Groceries.Daemon.xml',
  install_dir: datadir / 'dbus-1' / 'interfaces',
)

# D-Bus system activation service
daemon_service_conf = configuration_data ()
daemon_service_conf.set ('DAEMON_EXEC', prefix / libexecdir / 'groceries-daemon')
configure_file (
  input: 'org.svyata.Groceries.Daemon.service.in',
  output: 'org.svyata.Groceries.Daemon.service',
  configuration: daemon_service_conf,
  install: true,
  install_dir: datadir / 'dbus-1' / 'system-services',
)

# polkit policy
install_data ('org.svyata.Groceries.policy',
  install_dir: datadir / 'polkit-1' / 'actions',
)

# systemd unit
configure_file (
  input: 'groceries-daemon.service.in',
  output: 'groceries-daemon.service',
  configuration: daemon_service_conf,
  install: true,
  install_dir: systemd_system_unit_dir,
)
