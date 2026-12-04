#!/bin/bash
# Builds Installer/Output/SIFT-<version>-Mac.pkg from a Release build (run on macOS).
set -euo pipefail
trap 'echo "make_pkg.sh failed at line $LINENO: $BASH_COMMAND"' ERR
cd "$(dirname "$0")/../.."
VER=$(sed -n 's/^project(SIFT VERSION \([0-9.]*\)).*/\1/p' CMakeLists.txt)
R=build/SIFT_artefacts/Release
W=$(mktemp -d)
mkdir -p "$W/vst3" "$W/au" "$W/app" "$W/pkgs" Installer/Output
ditto "$R/VST3/SIFT.vst3"      "$W/vst3/SIFT.vst3"
ditto "$R/AU/SIFT.component"   "$W/au/SIFT.component"
ditto "$R/Standalone/SIFT.app" "$W/app/SIFT.app"
# ad-hoc sign so Apple Silicon will load them (replace "-" with a Developer ID when you have one)
for b in "$W/vst3/SIFT.vst3" "$W/au/SIFT.component" "$W/app/SIFT.app"; do codesign --force --deep -s - "$b"; done

build_component () { # name root install-location [scripts]
  pkgbuild --analyze --root "$W/$2" "$W/$1.plist" >/dev/null
  # stop macOS "relocating" the install to an older copy elsewhere on disk
  python3 -c 'import plistlib,sys
p=sys.argv[1]; d=plistlib.load(open(p,"rb"))
for x in d: x["BundleIsRelocatable"]=False
plistlib.dump(d,open(p,"wb"))' "$W/$1.plist"
  args=(--root "$W/$2" --component-plist "$W/$1.plist" --install-location "$3"
        --identifier "com.switchkicker.sift.$1" --version "$VER")
  [ -n "${4:-}" ] && args+=(--scripts "$4")
  pkgbuild "${args[@]}" "$W/pkgs/sift-$1.pkg"
}
build_component vst3 vst3 "/Library/Audio/Plug-Ins/VST3"
build_component au   au   "/Library/Audio/Plug-Ins/Components" "Installer/mac/scripts-au"
build_component app  app  "/Applications"

productbuild --distribution Installer/mac/distribution.xml --package-path "$W/pkgs" \
             --resources Installer/mac/resources "Installer/Output/SIFT-$VER-Mac.pkg"
echo "Built Installer/Output/SIFT-$VER-Mac.pkg"
