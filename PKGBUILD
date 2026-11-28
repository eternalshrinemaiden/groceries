# Maintainer: Svyata
pkgname=groceries
pkgver=0.1.0
pkgrel=1
pkgdesc="Application center for Arch Linux (libalpm + Flatpak)"
arch=('x86_64')
url="https://example.org/groceries"
license=('GPL-3.0-or-later')
depends=(
  'glib2'
  'gtk4'
  'libadwaita'
  'pacman'
  'flatpak'
  'appstream'
  'libxmlb'
  'polkit'
  'systemd'
  'desktop-file-utils'
  'hicolor-icon-theme'
)
makedepends=(
  'meson'
  'ninja'
  'gcc'
  'gettext'
  'pkgconf'
)
source=("$pkgname-$pkgver.tar.gz")
sha256sums=('SKIP')

build() {
  cd "$srcdir/$pkgname-$pkgver"
  meson setup build \
    --prefix=/usr \
    --buildtype=release \
    -Dalpm=enabled \
    -Dflatpak=enabled \
    -Dappstream=enabled
  meson compile -C build
}

check() {
  cd "$srcdir/$pkgname-$pkgver"
  meson test -C build --print-errorlogs
}

package() {
  cd "$srcdir/$pkgname-$pkgver"
  meson install -C build --destdir "$pkgdir"
}
