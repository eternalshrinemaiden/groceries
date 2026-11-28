# src/backends/alpm/meson.build

alpm_backend_sources = files (
  'gs-plugin-alpm.c',
)

alpm_backend_lib = static_library ('groceries-alpm',
  alpm_backend_sources,
  dependencies: [
    glib_dep,
    gio_dep,
    alpm_dep,
    core_dep,
  ],
  include_directories: [
    config_inc,
    include_directories ('.'),
    include_directories ('../../daemon'),
  ],
)

alpm_backend_dep = declare_dependency (
  link_with: alpm_backend_lib,
  include_directories: [
    include_directories ('.'),
    include_directories ('../../daemon'),
  ],
  dependencies: [
    glib_dep,
    gio_dep,
    alpm_dep,
    core_dep,
  ],
)
