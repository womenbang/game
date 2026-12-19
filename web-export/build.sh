#!/usr/bin/env bash
set -eo pipefail

release=https://github.com/godotengine/godot-builds/releases/download/4.8-stable
tools_dir="$(mktemp -d)"
trap 'rm -rf -- "$tools_dir"' EXIT
build_dir="$PWD/build"
output="$build_dir/web"
mkdir -p "$output" "$build_dir/test-wasm" bin
touch build/.gdignore

curl --fail --location --silent --show-error --retry 3 \
  "$release/Godot_v4.8-stable_linux.x86_64.zip" -o "$tools_dir/godot.zip" &
godot_download=$!
curl --fail --location --silent --show-error --retry 3 \
  "$release/Godot_v4.8-stable_export_templates.tpz" -o "$tools_dir/templates.tpz" &
template_download=$!
git clone --quiet --depth 1 --branch 6.0.12 https://github.com/emscripten-core/emsdk.git "$tools_dir/emsdk"
test "$(git -C "$tools_dir/emsdk" rev-parse HEAD)" = 35ff8a6d150541276abbc6bae512ca90bcfbe220
"$tools_dir/emsdk/emsdk" install 6.0.12
"$tools_dir/emsdk/emsdk" activate 6.0.12
source "$tools_dir/emsdk/emsdk_env.sh"
wait "$godot_download"
wait "$template_download"

printf '%s  %s\n' \
  df6cc1aa1dab73ae61bfe9607a4cbcd8e9d8312f1c2792bc7234c2c3bb3b8893 "$tools_dir/godot.zip" \
  b8469c093e25fab3b78c8e3e12474cd962550116ba363eac7bb83adc9c730c78 "$tools_dir/templates.tpz" \
  | sha256sum --check
unzip -q "$tools_dir/godot.zip" -d "$tools_dir"
godot="$tools_dir/Godot_v4.8-stable_linux.x86_64"
template="$tools_dir/web_dlink_nothreads_release.zip"
unzip -p "$tools_dir/templates.tpz" templates/web_dlink_nothreads_release.zip > "$template"
test -s "$template"

fonts=https://raw.githubusercontent.com/google/fonts/6d17dab13b85129360f9748f057c7f67c5f484d4/ofl/notoseriftc
curl --fail --location --silent --show-error --retry 3 \
  "$fonts/NotoSerifTC%5Bwght%5D.ttf" -o assets/web-serif-tc.ttf
curl --fail --location --silent --show-error --retry 3 \
  "$fonts/OFL.txt" -o "$output/NotoSerifTC-OFL.txt"
for font in station_type lettering; do
  cat > "assets/$font.tres" <<'FONT'
[gd_resource type="FontVariation" load_steps=2 format=3]

[ext_resource type="FontFile" path="res://assets/web-serif-tc.ttf" id="1"]

[resource]
base_font = ExtResource("1")
FONT
done
python3 - <<'PY'
from pathlib import Path
c = Path('src/godot.c')
source = c.read_text()
old = '__declspec(dllexport) GDExtensionBool midnight_init'
assert source.count(old) == 1
c.write_text(source.replace(old, '#if defined(_WIN32)\n__declspec(dllexport)\n#else\n__attribute__((visibility("default")))\n#endif\nGDExtensionBool midnight_init'))

smoke = Path('tests/smoke.inc')
source = smoke.read_text()
old = '    const char *arg=getenv("MIDNIGHT_TEST_ROUTE");\n    route=arg ? atoi(arg) : 0;'
assert source.count(old) == 1
smoke.write_text(source.replace(old, '#ifdef WEB_SMOKE_ROUTE\n    route=WEB_SMOKE_ROUTE;\n#else\n' + old + '\n#endif'))
PY

cat >> midnight.gdextension <<'EXTENSION'
linux.x86_64 = "res://bin/midnight.so"
web.wasm32 = "res://bin/midnight.wasm"
EXTENSION

cat >> export_presets.cfg <<PRESET

[preset.1]
name="Web"
platform="Web"
runnable=true
dedicated_server=false
custom_features=""
export_filter="all_resources"
include_filter=""
exclude_filter="*.zip, *.md"
export_path="build/web/index.html"
encrypt_pck=false
encrypt_directory=false

[preset.1.options]
custom_template/release="$template"
variant/extensions_support=true
variant/thread_support=false
html/export_icon=false
html/canvas_resize_policy=2
html/focus_canvas_on_start=true
vram_texture_compression/for_desktop=true
vram_texture_compression/for_mobile=false
progressive_web_app/enabled=false
PRESET

(cd build && "$godot" --headless --dump-gdextension-interface)
flags=(-std=gnu17 -Wall -Wextra -Werror -O2 -Ibuild -Isrc)
sources=(src/game.c src/godot.c src/ui.c src/audio.c)
cc "${flags[@]}" -fPIC -shared "${sources[@]}" -lm -o bin/midnight.so
cc "${flags[@]}" src/game.c tests/test_game.c -o build/test-game
build/test-game
web_flags=(-fPIC -sSIDE_MODULE=2 "-sEXPORTED_FUNCTIONS=['_midnight_init']")
emcc "${flags[@]}" "${web_flags[@]}" "${sources[@]}" -o bin/midnight.wasm
for route in 0 1 2 3; do
  emcc "${flags[@]}" "${web_flags[@]}" -DSMOKE_TEST "-DWEB_SMOKE_ROUTE=$route" "${sources[@]}" -o "$build_dir/test-wasm/$route.wasm"
done

"$godot" --headless --editor --import > "$build_dir/godot-import.log" 2>&1 || {
  cat "$build_dir/godot-import.log"
  exit 1
}
if grep -E 'ERROR:|SCRIPT ERROR:' "$build_dir/godot-import.log"; then exit 1; fi
test -s assets/web-serif-tc.ttf.import
cat >> project.godot <<'SETTINGS'

[gui]
theme/custom_font="res://assets/web-serif-tc.ttf"
SETTINGS
"$godot" --headless --export-release Web "$output/index.html" 2>&1 | tee "$build_dir/godot-export.log"
if grep -E 'ERROR:|SCRIPT ERROR:' "$build_dir/godot-export.log"; then exit 1; fi
test -s "$output/index.html"
test -s "$output/index.pck"
test -s "$output/index.wasm"
find "$output" -type f -name 'midnight.wasm' | grep .
cp web-export/serve-web.mjs web-export/網頁版試玩.md "$output/"
(cd "$output" && zip -q -9 -r "$build_dir/MidnightLostAndFound-Web.zip" .)
