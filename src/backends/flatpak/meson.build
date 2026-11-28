# src/backends/flatpak/meson.build

flatpak_backend_sources = files (
  'gs-plugin-flatpak.c',
)

flatpak_backend_lib = static_library ('groceries-flatpak',
  flatpak_backend_sources,
  dependencies: [
    glib_dep,
    gio_dep,
    flatpak_dep,
    core_dep,
  ],
  include_directories: [
    config_inc,
    include_directories ('.'),
  ],
)

flatpak_backend_dep = declare_dependency (
  link_with: flatpak_backend_lib,
  include_directories: [
    include_directories ('.'),
  ],
  dependencies: [
    glib_dep,
    gio_dep,
    flatpak_dep,
    core_dep,
  ],
)
