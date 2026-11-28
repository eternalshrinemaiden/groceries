# src/daemon/meson.build

daemon_deps = [
  glib_dep,
  gio_dep,
  gio_unix_dep,
  alpm_dep,
]
if polkit_dep.found ()
  daemon_deps += polkit_dep
endif

groceries_daemon = executable ('groceries-daemon',
  'groceries-daemon.c',
  dependencies: daemon_deps,
  include_directories: [
    config_inc,
    include_directories ('.'),
  ],
  install: true,
  install_dir: libexecdir,
)
