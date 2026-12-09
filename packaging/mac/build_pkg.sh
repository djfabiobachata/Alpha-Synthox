#!/usr/bin/env bash
# Builds a macOS installer package containing the VST3, AU and Standalone app.
# Usage: build_pkg.sh <artefacts dir> <version> <output dir>
set -euo pipefail

ART="$1"
VERSION="$2"
OUT="$3"
NAME="Alpha Synthox"
WORK="$(mktemp -d)"
mkdir -p "$OUT"

make_component () {
    local id="$1" src="$2" dest="$3" scripts="${4:-}"
    local root="$WORK/root_$id"
    mkdir -p "$root$dest"
    ditto "$src" "$root$dest/$(basename "$src")"

    # stop the installer from "relocating" bundles to other copies found on disk
    pkgbuild --analyze --root "$root" "$WORK/$id.plist"
    local count
    count=$(/usr/libexec/PlistBuddy -c "Print" "$WORK/$id.plist" | grep -c "RootRelativeBundlePath" || true)
    for ((i = 0; i < count; i++)); do
        /usr/libexec/PlistBuddy -c "Delete :$i:BundleIsRelocatable" "$WORK/$id.plist" >/dev/null 2>&1 || true
        /usr/libexec/PlistBuddy -c "Add :$i:BundleIsRelocatable bool false" "$WORK/$id.plist"
    done

    local args=(--root "$root" --component-plist "$WORK/$id.plist" --identifier "com.alphasynthox.pkg.$id"
                --version "$VERSION" --install-location "/")
    if [[ -n "$scripts" ]]; then args+=(--scripts "$scripts"); fi
    pkgbuild "${args[@]}" "$WORK/$id.pkg"
}

AU_SCRIPTS="$WORK/au_scripts"
mkdir -p "$AU_SCRIPTS"
cat > "$AU_SCRIPTS/postinstall" <<'EOF'
#!/bin/sh
# refresh the Audio Unit cache so hosts see the new version immediately
killall -9 AudioComponentRegistrar >/dev/null 2>&1 || true
exit 0
EOF
chmod +x "$AU_SCRIPTS/postinstall"

make_component vst3 "$ART/VST3/$NAME.vst3" "/Library/Audio/Plug-Ins/VST3"
make_component au "$ART/AU/$NAME.component" "/Library/Audio/Plug-Ins/Components" "$AU_SCRIPTS"
make_component app "$ART/Standalone/$NAME.app" "/Applications"

cat > "$WORK/distribution.xml" <<EOF
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
    <title>$NAME $VERSION</title>
    <options customize="allow" require-scripts="false" hostArchitectures="arm64,x86_64"/>
    <domains enable_localSystem="true"/>
    <choices-outline>
        <line choice="vst3"/>
        <line choice="au"/>
        <line choice="app"/>
    </choices-outline>
    <choice id="vst3" title="VST3 plug-in" description="For FL Studio, Ableton Live, Cubase, Studio One, Reaper and other VST3 hosts.">
        <pkg-ref id="com.alphasynthox.pkg.vst3"/>
    </choice>
    <choice id="au" title="Audio Unit plug-in" description="For Logic Pro, GarageBand and other AU hosts.">
        <pkg-ref id="com.alphasynthox.pkg.au"/>
    </choice>
    <choice id="app" title="Standalone application" description="Play Alpha Synthox without a DAW.">
        <pkg-ref id="com.alphasynthox.pkg.app"/>
    </choice>
    <pkg-ref id="com.alphasynthox.pkg.vst3" version="$VERSION">vst3.pkg</pkg-ref>
    <pkg-ref id="com.alphasynthox.pkg.au" version="$VERSION">au.pkg</pkg-ref>
    <pkg-ref id="com.alphasynthox.pkg.app" version="$VERSION">app.pkg</pkg-ref>
</installer-gui-script>
EOF

productbuild --distribution "$WORK/distribution.xml" --package-path "$WORK" \
    "$OUT/Alpha-Synthox-$VERSION-macOS.pkg"
echo "Created $OUT/Alpha-Synthox-$VERSION-macOS.pkg"
