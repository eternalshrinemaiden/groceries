# tests/meson.build

test_daemon_interface = executable ('test-daemon-interface',
  'test-daemon-interface.c',
  dependencies: [
    glib_dep,
    gio_dep,
  ],
  include_directories: [
    include_directories ('../src/daemon'),
  ],
)

test ('daemon-interface', test_daemon_interface)

test_daemon_run = executable ('test-daemon-run',
  'test-daemon-run.c',
  dependencies: [
    glib_dep,
    gio_dep,
  ],
  include_directories: [
    include_directories ('../src/daemon'),
  ],
)

test ('daemon-run',
  test_daemon_run,
  env: ['GROCERIES_DAEMON=' + groceries_daemon.full_path ()],
  depends: groceries_daemon,
  timeout: 30,
)

test_app = executable ('test-app',
  'test-app.c',
  dependencies: [core_dep],
  include_directories: [include_directories ('../src/core')],
)
test ('app', test_app)

test_app_list = executable ('test-app-list',
  'test-app-list.c',
  dependencies: [core_dep],
  include_directories: [include_directories ('../src/core')],
)
test ('app-list', test_app_list)

test_plugin_loader = executable ('test-plugin-loader',
  'test-plugin-loader.c',
  dependencies: [core_dep],
  include_directories: [include_directories ('../src/core')],
)
test ('plugin-loader', test_plugin_loader, timeout: 30)

if flatpak_dep.found ()
  test_flatpak = executable ('test-flatpak',
    'test-flatpak.c',
    dependencies: [core_dep, flatpak_backend_dep],
    include_directories: [
      include_directories ('../src/core'),
      include_directories ('../src/backends/flatpak'),
    ],
  )
  test ('flatpak', test_flatpak, timeout: 60)
endif

if alpm_dep.found ()
  test_alpm = executable ('test-alpm',
    'test-alpm.c',
    dependencies: [core_dep, alpm_backend_dep],
    include_directories: [
      include_directories ('../src/core'),
      include_directories ('../src/backends/alpm'),
    ],
  )
  test ('alpm', test_alpm, timeout: 60)
endif

if appstream_dep.found ()
  test_appstream = executable ('test-appstream',
    'test-appstream.c',
    dependencies: [core_dep, metadata_dep],
    include_directories: [
      include_directories ('../src/core'),
      include_directories ('../src/metadata'),
    ],
  )
  test ('appstream', test_appstream,
    env: ['GROCERIES_TEST_APPCATALOG_DIR=' + meson.current_source_dir () / 'fixtures' / 'appstream'],
    timeout: 30,
  )
endif
