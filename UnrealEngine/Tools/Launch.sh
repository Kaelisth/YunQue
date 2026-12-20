#!/usr/bin/env bash
set -euo pipefail

mode="${1:-}"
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
module="$here/Binaries/Linux/libUnrealEditor-YunQue.so"
report="$here/Saved/YunQue_Runtime.txt"

die() { printf '\n%s\n' "$*" >&2; exit 1; }
case "$mode" in
    Play|Build|Verify) ;;
    *) die "Unknown mode $mode" ;;
esac
[[ -n "$root" && -x "$editor" && -f "$build" ]] || die 'Set UE_ROOT to the UE 5.9 folder containing Engine, or pass the folder as the first argument.'
for file in "$project" "$here/Tools/Build.py" "$here/SourceArt/Meshes/SK_Xuanyi.fbx" "$here/Content/YunQueMotion/Chizun.yqm"; do
    [[ -r "$file" && -s "$file" ]] || die "Please extract the entire archive. Missing $file."
done
play_yunque() {
    echo '[3/3] Starting YunQue. WASD / Mouse / Shift / V / Mouse wheel / Esc'
    exec "$editor" "$project" "$map" -game -NoSplash
}
have_files() {
    [[ -f "$module" && -s "$module" && -s "$marker" && -s "$level" && -s "$inventory" ]] || return 1
    local file n=0 key
    local -A seen=()
    IFS= read -r key < "$marker" || return 1
    [[ "${key%$'\r'}" == 'YunQue-Explore-2.0.1-Ready' ]] || return 1
    while IFS= read -r file || [[ -n "$file" ]]; do
        file="${file%$'\r'}"
        [[ "$file" =~ ^YunQue/(Actors|Textures|Meshes|Materials|Sound)/[[:alnum:]_]+\.uasset$ ||
           "$file" == YunQue/Maps/L_Promenade.umap ]] || return 1
        [[ ! -v "seen[$file]" && -f "$here/Content/$file" && -s "$here/Content/$file" ]] || return 1
        seen[$file]=1
        n=$((n+1))
    done < "$inventory"
    [[ $n == 171 && -v 'seen[YunQue/Maps/L_Promenade.umap]' ]]
}
if [[ "$mode" == Play ]] && have_files; then
    play_yunque
fi

# A failed compile must invalidate the previous editor import too.
rm -f -- "$marker"
if [[ "$mode" == Verify ]]; then rm -f -- "$report"; fi
echo '[1/3] Building YunQueEditor. Close other copies of this project first.'
bash "$build" YunQueEditor Linux Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE ||
    die 'C++ build stopped. Check the UE 5.9 toolchain and UnrealBuildTool output.'
echo '[2/3] Importing art and checking the level. The first shader build takes time.'
import_flags=()
if [[ "$mode" == Verify ]]; then import_flags+=(-YunQueVerifyMaterials); fi
"$editor" "$project" /Engine/Maps/Entry "-ExecutePythonScript=$here/Tools/Build.py" "${import_flags[@]}" -NoSplash -Unattended -NoSound -NoP4 ||
    { rm -f -- "$marker"; die 'Import stopped. See Saved/YunQue_Build.json and Saved/Logs/YunQue.log.'; }
have_files || { rm -f -- "$marker"; die 'Missing editor module, generated content or completion marker. Check Saved/YunQue_Build.json and Saved/Logs/YunQue.log.'; }
case "$mode" in
    Play) play_yunque ;;
    Build)
        echo '[3/3] Opening the editable level. Press Play, then click the viewport.'
        exec "$editor" "$project" "$map" -NoSplash ;;
    Verify)
        echo '[3/3] Running the 830-frame in-engine test.'
        trap 'rm -f -- "$marker"' EXIT
        "$editor" "$project" "$map" -game -YunQueSelfTest -NoSplash -Unattended -NoSound -NoP4 ||
            die 'Native test stopped. Check Saved/YunQue_Runtime.txt and Saved/Logs/YunQue.log.'
        status=''
        if [[ -s "$report" ]]; then status="$(< "$report")"; fi
        [[ "$status" != *$'\n'* ]] || die 'Conflicting results in Saved/YunQue_Runtime.txt.'
        [[ "${status%$'\r'}" == 'PASS | frames 830 | failures 0 | bind '*' cm | steps '*' | path '*' cm | queries 2985' ]] ||
            die 'Native test did not pass. Check Saved/YunQue_Runtime.txt and Saved/Logs/YunQue.log.'
        trap - EXIT
        cat -- "$report"
        printf '\n' ;;
    *) die "Unknown mode $mode" ;;
esac
