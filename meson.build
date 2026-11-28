project('groceries', 'c',
  version: '0.1.0',
  license: 'GPL-3.0-or-later',
  meson_version: '>= 0.63.0',
  default_options: [
    'c_std=c17',
    'warning_level=2',
    'buildtype=debugoptimized',
  ],
)

gnome = import('gnome')
i18n = import('i18n')
pkg = import('pkgconfig')

add_project_arguments('-D_GNU_SOURCE', language: 'c')

cc = meson.get_compiler('c')

# --- Dependencies -----------------------------------------------------------
glib_req = '>= 2.76'
gtk_req = '>= 4.10'
adwaita_req = '>= 1.4'

glib_dep = dependency('glib-2.0', version: glib_req)
gio_dep = dependency('gio-2.0', version: glib_req)
gio_unix_dep = dependency('gio-unix-2.0', version: glib_req)
gtk_dep = dependency('gtk4', version: gtk_req)
adwaita_dep = dependency('libadwaita-1', version: adwaita_req)

# Optional backends (enabled/disabled/auto). Present on target system.
alpm_dep = dependency('libalpm', required: get_option('alpm'))
flatpak_dep = dependency('flatpak', required: get_option('flatpak'))
appstream_dep = dependency('appstream', required: get_option('appstream'))
polkit_dep = dependency('polkit-gobject-1', required: false)

# --- Paths ------------------------------------------------------------------
prefix = get_option('prefix')
bindir = get_option('bindir')
libexecdir = get_option('libexecdir')
datadir = get_option('datadir')
libdir = get_option('libdir')
localedir = get_option('localedir')
pkgdatadir = datadir / meson.project_name()
pkglibdir = libdir / meson.project_name()

# systemd unit dir (best-effort)
systemd = dependency('systemd', required: false)
if systemd.found()
  systemd_system_unit_dir = systemd.get_variable(pkgconfig: 'systemdsystemunitdir')
else
  systemd_system_unit_dir = libdir / 'systemd' / 'system'
endif

conf = configuration_data()
conf.set_quoted('PACKAGE_NAME', meson.project_name())
conf.set_quoted('PACKAGE_VERSION', meson.project_version())
conf.set_quoted('PACKAGE_STRING', '@0@ @1@'.format(meson.project_name(), meson.project_version()))
conf.set_quoted('GETTEXT_PACKAGE', meson.project_name())
conf.set_quoted('LOCALEDIR', prefix / localedir)
conf.set_quoted('PKGDATADIR', prefix / pkgdatadir)
conf.set_quoted('PKGLIBDIR', prefix / pkglibdir)
conf.set_quoted('APPLICATION_ID', 'org.svyata.Groceries')
conf.set_quoted('DAEMON_NAME', 'org.svyata.Groceries.Daemon')
conf.set_quoted('DAEMON_PATH', '/org/svyata/Groceries/Daemon')
conf.set_quoted('DAEMON_BIN', prefix / libexecdir / 'groceries-daemon')
conf.set10('HAVE_ALPM', alpm_dep.found())
conf.set10('HAVE_FLATPAK', flatpak_dep.found())
conf.set10('HAVE_APPSTREAM', appstream_dep.found())
conf.set10('HAVE_POLKIT', polkit_dep.found())

configure_file(
  output: 'config.h',
  configuration: conf,
)

config_inc = include_directories('.')

subdir('data')
subdir('src')
subdir('po')
subdir('tests')

summary({
  'libalpm backend': alpm_dep.found(),
  'Flatpak backend': flatpak_dep.found(),
  'AppStream': appstream_dep.found(),
  'systemd unit dir': systemd_system_unit_dir,
}, section: 'Backends')
