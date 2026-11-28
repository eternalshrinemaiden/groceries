# src/core/meson.build

core_sources = files (
  'gs-app.c',
  'gs-app-list.c',
  'gs-category.c',
  'gs-plugin.c',
  'gs-plugin-loader.c',
)

core_lib = static_library ('groceries-core',
  core_sources,
  dependencies: [
    glib_dep,
    gio_dep,
  ],
  include_directories: [
    config_inc,
    include_directories ('.'),
  ],
)

core_dep = declare_dependency (
  link_with: core_lib,
  include_directories: [
    include_directories ('.'),
  ],
  dependencies: [
    glib_dep,
    gio_dep,
  ],
)
