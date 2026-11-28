# src/metadata/meson.build

metadata_sources = files (
  'gs-appstream.c',
)

metadata_lib = static_library ('groceries-metadata',
  metadata_sources,
  dependencies: [
    glib_dep,
    gio_dep,
    appstream_dep,
    core_dep,
  ],
  include_directories: [
    config_inc,
    include_directories ('.'),
  ],
)

metadata_dep = declare_dependency (
  link_with: metadata_lib,
  include_directories: [
    include_directories ('.'),
  ],
  dependencies: [
    glib_dep,
    gio_dep,
    appstream_dep,
    core_dep,
  ],
)
