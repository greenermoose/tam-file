#!/bin/sh
# Command-line checks for tam-file. The first argument is the binary,
# the second the expected VERSION. A caller can set TAM_FILE_SANITIZE=1
# when the binary carries sanitizer runtimes.
set -eu

bin=$1
expected=$2
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
export XDG_CONFIG_HOME="$tmp/xdg"
mkdir -p "$XDG_CONFIG_HOME"

fail() {
	echo "cli.sh: $*" >&2
	exit 1
}

[ "$("$bin" --version)" = "$expected" ] ||
	fail "--version does not print VERSION"
"$bin" --help >"$tmp/help"
grep -q '^usage: tam-file ' "$tmp/help" || fail "--help has no usage line"

mkdir -p "$tmp/config"
cat >"$tmp/config/tam-file.ini" <<'EOF'
[general]
startup_dir=/tmp
show_hidden=false
[layout]
ratios=20 50 30
EOF
cat >"$tmp/config/keymap.ini" <<'EOF'
[bindings]
quit=Ctrl+Q
EOF
cat >"$tmp/config/theme.ini" <<'EOF'
[theme]
borders=ascii
highlight=reverse
EOF

printf '\021' | "$bin" --config-dir "$tmp/config" \
	>"$tmp/out" 2>"$tmp/err" ||
	fail "piped Ctrl+Q did not quit cleanly"
[ ! -s "$tmp/err" ] || fail "clean run wrote to stderr"

mkdir -p "$tmp/tree/visible-dir"
printf 'hello\n' >"$tmp/tree/visible-file"
printf '\021' | "$bin" --config-dir "$tmp/config" "$tmp/tree" \
	>"$tmp/tree.out" 2>"$tmp/tree.err" ||
	fail "directory startup did not quit cleanly"
[ ! -s "$tmp/tree.err" ] || fail "directory startup wrote to stderr"
grep -q 'visible-dir' "$tmp/tree.out" ||
	fail "directory startup did not render a real directory"

# Without a display, a window that was asked for is an error here, since there
# is no terminal to use instead.
if env -u WAYLAND_SOCKET WAYLAND_DISPLAY=none XDG_RUNTIME_DIR="$tmp" \
	"$bin" --gui "$tmp/tree" </dev/null >"$tmp/gui.out" 2>"$tmp/gui.err"; then
	fail "--gui without a display succeeded"
fi
grep -q 'cannot open a window' "$tmp/gui.err" || fail "no reason for no window"
printf '\021' | "$bin" --tui --config-dir "$tmp/config" "$tmp/tree" \
	>"$tmp/tui.out" 2>"$tmp/tui.err" || fail "--tui did not run"
cmp -s "$tmp/tui.out" "$tmp/tree.out" || fail "--tui is not the same text"

mkdir -p "$tmp/bad"
cat >"$tmp/bad/tam-file.ini" <<'EOF'
[general]
bogus=1
EOF
if "$bin" --config-dir "$tmp/bad" </dev/null \
	>"$tmp/bad.out" 2>"$tmp/bad.err"; then
	fail "a strict config error was accepted"
fi
grep -q 'unknown key' "$tmp/bad.err" || fail "config error is not named"

if [ "${TAM_FILE_SANITIZE:-}" != 1 ] &&
	command -v readelf >/dev/null 2>&1; then
	rc=0
	LC_ALL=C readelf -d "$bin" >"$tmp/dynamic" || rc=$?
	[ "$rc" -eq 0 ] || fail "readelf -d exited $rc"
	needed=$(sed -n 's/.*(NEEDED)[^[]*\[\([^]]*\)\].*/\1/p' "$tmp/dynamic")
	[ -n "$needed" ] || fail "readelf found no dynamic dependencies"
	# The window needs the mathematics that glibc keeps beside its libc.
	if printf '%s\n' "$needed" |
		LC_ALL=C grep -Evq '^(lib[cm]\.so|lib[cm]\.so\.[0-9]+|libc\.musl-[A-Za-z0-9_-]+\.so\.[0-9]+)$'; then
		fail "binary links a library other than libc and libm: $needed"
	fi
fi

echo "cli.sh: ok"
