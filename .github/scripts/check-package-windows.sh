#!/usr/bin/env bash
# Fails if the flattened Windows package is missing files the app needs.
#   1. A fixed list of files that must be present.
#   2. Every DLL/EXE in the package: each DLL it imports must be in the
#      package root or in System32 (or be an API set). Needs dumpbin on PATH.
# Usage: check-package-windows.sh <package dir>
set -euo pipefail

dest="${1:?usage: $0 <package dir>}"
sysroot="${SYSTEMROOT:-C:/Windows}"
system32="${sysroot//\\//}/System32"
fail=0

required=(
    AdvancedSettings.exe
    openvr_api.dll
    Qt6Core.dll Qt6Gui.dll Qt6Qml.dll Qt6Quick.dll Qt6QuickControls2.dll
    Qt6Multimedia.dll Qt6WebSockets.dll Qt6Svg.dll Qt6Widgets.dll
    msvcp140.dll vcruntime140.dll vcruntime140_1.dll
    platforms/qwindows.dll
    imageformats/qsvg.dll
    qml/QtQuick/qmldir
    qml/QtQuick/Controls/Basic/qmldir
    qml/QtQuick/Layouts/qmldir
    manifest.vrmanifest
    action_manifest.json
    default_action_manifests
    fonts
    restartvrserver.bat
    LICENSE
    LICENSE-VALVE
)
for f in "${required[@]}"; do
    if [[ ! -e "$dest/$f" ]]; then
        echo "::error::Package is missing $f"
        fail=1
    fi
done

# Symbols belong in the separate symbols artifact, not the user download.
if compgen -G "$dest/*.pdb" > /dev/null; then
    echo "::error::Package contains .pdb files"
    fail=1
fi

checked=0
declare -A missing=()
while IFS= read -r -d '' bin; do
    checked=$((checked + 1))
    # Only the static imports; delay-loaded DLLs are listed in a later
    # section and are allowed to be missing.
    # Dash options: Git Bash rewrites /options into paths.
    deps=$(dumpbin -nologo -dependents "$bin" | tr -d '\r' | awk '
        /Image has the following dependencies:/ { on = 1; next }
        /Image has the following delay load dependencies:/ { on = 0 }
        /Summary/ { on = 0 }
        on && NF == 1 { print $1 }')
    for dll in $deps; do
        lower="${dll,,}"
        [[ "$lower" == api-ms-win-* || "$lower" == ext-ms-* ]] && continue
        [[ -e "$dest/$dll" ]] && continue
        # The MSVC runtime is in System32 only where the VC++ redistributable
        # was installed, so it must ship in the package.
        if [[ "$lower" != msvcp* && "$lower" != vcruntime* && "$lower" != concrt* ]]; then
            [[ -e "$system32/$dll" ]] && continue
        fi
        missing["$lower"]="${missing["$lower"]:-} ${bin#"$dest"/}"
    done
done < <(find "$dest" -type f \( -iname '*.dll' -o -iname '*.exe' \) -print0)

# One error per missing DLL, naming a few of the files that need it.
for dll in "${!missing[@]}"; do
    read -r -a users <<< "${missing[$dll]}"
    more=""
    if (( ${#users[@]} > 3 )); then
        more=" and $(( ${#users[@]} - 3 )) more"
    fi
    echo "::error::$dll is missing from the package, needed by ${users[*]:0:3}$more"
    fail=1
done

echo "Checked imports of $checked binaries in $dest"
if [[ $fail -ne 0 ]]; then
    exit 1
fi
echo "Package OK"
