# src/meson.build

subdir ('core')

backends_deps = []
if flatpak_dep.found ()
  subdir ('backends/flatpak')
  backends_deps += flatpak_backend_dep
endif
if alpm_dep.found ()
  subdir ('backends/alpm')
  backends_deps += alpm_backend_dep
endif

metadata_deps = []
if appstream_dep.found ()
  subdir ('metadata')
  metadata_deps += metadata_dep
endif

groceries_sources = [
  'main.c',
  'gs-application.c',
  'ui/gs-window.c',
  'ui/gs-app-tile.c',
]

groceries_deps = [
  glib_dep,
  gio_dep,
  gtk_dep,
  adwaita_dep,
  core_dep,
] + backends_deps + metadata_deps

groceries_bin = executable ('groceries',
  groceries_sources,
  dependencies: groceries_deps,
  include_directories: [
    config_inc,
    include_directories ('.', 'ui'),
  ],
  install: true,
)

subdir ('daemon')
