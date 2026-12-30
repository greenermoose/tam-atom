#!/bin/sh
# atom-demo on a real compositor, without touching the desktop: tam-pane
# runs on wlroots' headless backend with a private XDG_RUNTIME_DIR, starts
# atom-demo (which closes itself after a moment), and logs the window it
# maps. Modelled on tam-last's tests/headless.sh.
#
#   tests/headless.sh ATOM_DEMO TAM_PANE SIGNAL_DECODER TEST_UI LAYER_SMOKE DOCUMENT
#
# Skipped (not failed) when the tam-pane build is missing.
set -u
demo=$1
pane=$2
signal=$3
ui=$4
layer=$5
document=$6

if [ ! -x "$pane" ]; then
	echo "headless: skipped (no tam-pane build at $pane)"
	exit 0
fi
case $demo in /*) ;; *) demo="$(pwd)/$demo" ;; esac

case $signal in /*) ;; *) signal="$(pwd)/$signal" ;; esac
case $ui in /*) ;; *) ui="$(pwd)/$ui" ;; esac
case $layer in /*) ;; *) layer="$(pwd)/$layer" ;; esac
case $document in /*) ;; *) document="$(pwd)/$document" ;; esac
dir=$(mktemp -d "${TMPDIR:-/tmp}/tam-atom-headless.XXXXXX") || exit 1
chmod 700 "$dir"
cleanup() { rm -rf "$dir"; }
trap cleanup EXIT

cat >"$dir/run.sh" <<EOF
#!/bin/sh
"$layer" --exit-after 800 2>"$dir/layer.err" &
layer=\$!
"$demo" --exit-after 1000 2>"$dir/demo.err" &&
"$signal" --smoke 2>>"$dir/demo.err" &&
"$document" --smoke 2>>"$dir/demo.err" &&
"$ui" --headless-popups >"$dir/popups.out" 2>>"$dir/demo.err"
status=\$?
wait "\$layer" || status=\$?
echo "\$status" >"$dir/status"
EOF
chmod +x "$dir/run.sh"
mkfifo "$dir/status" || exit 1
mkdir -p "$dir/config"
: >"$dir/empty.lua"

env -u WAYLAND_DISPLAY -u WAYLAND_SOCKET -u DISPLAY \
	-u TAM_PANE_SOCKET -u TAM_PANE_BIN -u XDG_SESSION_ID \
	XDG_RUNTIME_DIR="$dir" \
	XDG_CONFIG_HOME="$dir/config" \
	DBUS_SESSION_BUS_ADDRESS="unix:path=$dir/no-bus" \
	WLR_BACKENDS=headless WLR_RENDERER=pixman WLR_HEADLESS_OUTPUTS=1 \
	"$pane" -d -c "$dir/empty.lua" -s "$dir/run.sh" \
	>"$dir/log" 2>&1 &
pid=$!
# The programs report through the pipe when they are done. If the compositor
# ends first, this does. make-timer.lua stops a run in which nothing happens.
{ while kill -0 "$pid" 2>/dev/null; do sleep 0.1; done; echo "compositor ended" >"$dir/status"; } 2>/dev/null &
watcher=$!
read -r status <"$dir/status"
kill "$watcher" 2>/dev/null
kill -TERM "$pid" 2>/dev/null
wait "$pid"

fail=0
if grep -q 'window mapped:.*atom-demo' "$dir/log" 2>/dev/null; then
	echo "headless: atom-demo window mapped: ok"
else
	echo "headless: atom-demo window mapped: FAILED"
	fail=1
fi
if grep -q 'window mapped:.*signal-decoder' "$dir/log" 2>/dev/null; then
	echo "headless: Signal Decoder window mapped: ok"
else
	echo "headless: Signal Decoder window mapped: FAILED"
	fail=1
fi
if grep -q 'window mapped:.*Document' "$dir/log" 2>/dev/null; then
	echo "headless: document window mapped: ok"
else
	echo "headless: document window mapped: FAILED"
	fail=1
fi
if grep -q 'layer surface mapped: org.tamlinux.layer-smoke (layer 2, excl 32, kb 0)' "$dir/log" 2>/dev/null; then
	echo "headless: layer-smoke surface mapped: ok"
else
	echo "headless: layer-smoke surface mapped: FAILED"
	fail=1
fi
if [ "$status" = 0 ]; then
	cat "$dir/popups.out"
	echo "headless: gallery, Signal Decoder, popup and layer smoke status: ok"
else
	echo "headless: gallery, Signal Decoder, popup and layer smoke status: FAILED (got '${status:-none}', want 0)"
	fail=1
fi
if [ "$fail" -ne 0 ]; then
	cat "$dir/demo.err" "$dir/layer.err" 2>/dev/null | sed 's/^/  | demo: /' | head -10
	grep -E 'atom|mapped|ERROR|error' "$dir/log" | head -20 | sed 's/^/  | /'
fi
exit "$fail"
