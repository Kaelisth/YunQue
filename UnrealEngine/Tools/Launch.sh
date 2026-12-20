#!/usr/bin/env bash
set -euo pipefail

mode="$1"
here="$(cd -- "$(dirname -- "$0")/.." && pwd -P)"
root="${2:-${UE_ROOT:-}}"
if [[ -z "$root" && -n "${UE_EDITOR:-}" && -x "${UE_EDITOR:-}" ]]; then
    root="$(cd -- "$(dirname -- "$UE_EDITOR")/../../.." && pwd -P)"
fi
if [[ -z "$root" ]]; then
    for folder in /opt/UnrealEngine-5.9 /opt/UE_5.9 /opt/UnrealEngine; do
        if [[ -x "$folder/Engine/Binaries/Linux/UnrealEditor" ]]; then
            root="$folder"
            break
        fi
    done
fi

editor="$root/Engine/Binaries/Linux/UnrealEditor"
build="$root/Engine/Build/BatchFiles/Linux/Build.sh"
project="$here/YunQue.uproject"
map=/Game/YunQue/Maps/L_Promenade
level="$here/Content/YunQue/Maps/L_Promenade.umap"
inventory="$here/Saved/YunQue_Packages.txt"
marker="$here/Saved/YunQue_Ready.txt"
report="$here/Saved/YunQue_Runtime.txt"

die() { printf '\n%s\n' "$*" >&2; exit 1; }
[[ -n "$root" && -x "$editor" && -f "$build" ]] || die 'Set UE_ROOT to the UE 5.9 folder containing Engine, or pass the folder as the first argument.'
for file in "$project" "$here/Tools/Build.py" "$here/SourceArt/Meshes/SK_Xuanyi.fbx" "$here/Content/YunQueMotion/Chizun.yqm"; do
    [[ -r "$file" ]] || die "Please extract the entire archive. Missing $file."
done
play_yunque() {
    echo '[3/3] Starting YunQue. WASD / Mouse / Shift / V / Mouse wheel / Esc'
    exec "$editor" "$project" "$map" -game -NoSplash
}
have_files() {
    [[ -s "$marker" && -s "$level" && -s "$inventory" ]] || return 1
    local file n=0
    while IFS= read -r file; do
        file="${file%$'\r'}"
        [[ -s "$here/Content/$file" ]] || return 1
        n=$((n+1))
    done < "$inventory"
    [[ $n == 171 ]]
}
if [[ "$mode" == Play && -f "$here/Binaries/Linux/libUnrealEditor-YunQue.so" ]] && have_files; then
    play_yunque
fi
echo '[1/3] Building YunQueEditor. Close other copies of this project first.'
bash "$build" YunQueEditor Linux Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE ||
    die 'C++ build stopped. Check the UE 5.9 toolchain and UnrealBuildTool output.'
echo '[2/3] Importing art and checking the level. The first shader build takes time.'
rm -f -- "$marker"
"$editor" "$project" /Engine/Maps/Entry "-ExecutePythonScript=$here/Tools/Build.py" -NoSplash -Unattended -NoSound -NoP4 ||
    die 'Import stopped. See Saved/YunQue_Build.json and Saved/Logs/YunQue.log.'
have_files || die 'Missing generated content or completion marker. Check Saved/YunQue_Build.json and Saved/Logs/YunQue.log.'
case "$mode" in
    Play) play_yunque ;;
    Build)
        echo '[3/3] Opening the editable level. Press Play, then click the viewport.'
        exec "$editor" "$project" "$map" -NoSplash ;;
    Verify)
        echo '[3/3] Running the 830-frame in-engine test.'
        rm -f -- "$report"
        "$editor" "$project" "$map" -game -YunQueSelfTest -NoSplash -Unattended -NoSound -NoP4 ||
            die 'Native test stopped. Check Saved/YunQue_Runtime.txt and Saved/Logs/YunQue.log.'
        [[ -s "$report" ]] && grep -q '^PASS ' "$report" || die 'Native test did not pass. Check Saved/YunQue_Runtime.txt and Saved/Logs/YunQue.log.'
        cat -- "$report"
        printf '\n' ;;
    *) die "Unknown mode $mode" ;;
esac

