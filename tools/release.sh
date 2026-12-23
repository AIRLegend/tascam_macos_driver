#!/bin/sh
# Builds dist/US1800-driver-<version>.pkg: a double-click installer for Macs without a compiler.
# Universal (Apple Silicon + Intel), macOS 12 or later. The version comes from plugin/Info.plist. Installs nothing.
set -e
cd "$(dirname "$0")/.."
V=$(plutil -extract CFBundleShortVersionString raw plugin/Info.plist)
export MACOSX_DEPLOYMENT_TARGET=12.0 ARCHS="-arch arm64 -arch x86_64"
W=build/release; ROOT=$W/root; APP="$ROOT/Library/Application Support/US1800"; HAL="$ROOT/Library/Audio/Plug-Ins/HAL"
rm -rf "$W"; mkdir -p "$APP" "$HAL" "$W/scripts" "$W/resources" dist

clang -O2 -Wall $ARCHS -o "$APP/us1800d" src/us1800d.c -framework IOKit -framework CoreFoundation -lpthread
codesign --force --sign - "$APP/us1800d"
sh plugin/build.sh
cp -R build/US1800.driver "$HAL/"
cp check.sh uninstall.sh LICENSE launchd/local.us1800d.plist "$APP/"
install -m 755 installer/preinstall installer/postinstall "$W/scripts/"
cp LICENSE "$W/resources/LICENSE.txt"
cp installer/welcome.txt installer/conclusion.txt "$W/resources/"

# Bundles are "relocatable" by default: the installer would update any other copy it finds (such as build/) instead.
pkgbuild --analyze --root "$ROOT" "$W/components.plist" >/dev/null
plutil -replace 0.BundleIsRelocatable -bool NO "$W/components.plist"
pkgbuild --root "$ROOT" --component-plist "$W/components.plist" --scripts "$W/scripts" --ownership recommended \
    --identifier local.us1800.pkg --version "$V" --install-location / "$W/component.pkg"
OUT="US1800-driver-$V.pkg"
productbuild --distribution installer/distribution.xml --resources "$W/resources" --package-path "$W" "dist/$OUT"
(cd dist && shasum -a 256 "$OUT" > "$OUT.sha256" && cat "$OUT.sha256")
