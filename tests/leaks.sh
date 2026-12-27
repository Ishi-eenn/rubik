#!/bin/bash
# メモリリークの確認 (make leaks から呼ばれる)
#   macOS: leaks --atExit
#   Linux: valgrind --leak-check=full
# usage: tests/leaks.sh <rubik> <test_cube>

BIN=${1:-./rubik}
TEST_BIN=${2:-./test_cube}
MIX="R2 D' B' D F2 R F2 R2 U L' F2 U' B' L2 R D B' R' B2 L2 F2 L2 R2 U2 D2"

pass=0
fail=0
tmp=$(mktemp)
trap 'rm -f "$tmp"' EXIT

if [[ "$(uname -s)" == Darwin ]]; then
	TOOL="leaks"
	# 出力の "N leaks for M total leaked bytes." を読む
	check() {
		leaks --atExit -- "$@" >"$tmp" 2>/dev/null
		summary=$(grep -E "leaks? for" "$tmp" | sed 's/^Process [0-9]*: //')
		[[ -n "$summary" && "$summary" == 0\ leaks* ]]
	}
else
	TOOL="valgrind"
	if ! command -v valgrind >/dev/null; then
		echo "valgrind not found" >&2
		exit 2
	fi
	check() {
		valgrind --leak-check=full --errors-for-leak-kinds=definite,indirect \
		         --error-exitcode=42 "$@" >/dev/null 2>"$tmp"
		local rc=$?
		summary=$(grep -E "definitely lost" "$tmp" | sed 's/^==[0-9]*== *//')
		[[ -z "$summary" ]] && summary="no leaks are possible"
		[[ $rc -ne 42 ]]
	}
fi

run() {
	local label=$1
	shift
	if check "$@"; then
		printf '  \033[32mok\033[0m    %-36s %s\n' "$label" "$summary"
		pass=$((pass + 1))
	else
		printf '  \033[31mLEAK\033[0m  %-36s %s\n' "$label" "$summary"
		fail=$((fail + 1))
	fi
}

echo "== leak check ($TOOL) =="
echo "-- normal"
run "subject example"            "$BIN" "F R U2 B' L' D'"
run "25-move scramble"           "$BIN" "$MIX"
run "empty scramble"             "$BIN" ""
echo "-- options"
run "-s (steps)"                 "$BIN" -s "$MIX"
run "-g 30 (generate)"           "$BIN" -g 30 --seed 1
run "-g 30 -n 3 (benchmark)"     "$BIN" -g 30 -n 3 -t 100
run "-a thistlethwaite -s"       "$BIN" -a thistlethwaite -s "$MIX"
run "-a best"                    "$BIN" -a best -t 100 "$MIX"
run "--2x2"                      "$BIN" --2x2 "$MIX"
run "--2x2 -g 20 -n 3"           "$BIN" --2x2 -g 20 -n 3
echo "-- errors"
run "invalid move (M)"           "$BIN" "R M U"
run "invalid modifier (U2')"     "$BIN" "R U2'"
run "no argument"                "$BIN"
run "unknown option (-x)"        "$BIN" -x "R"
run "invalid value (-g abc)"     "$BIN" -g abc
run "-n with -v"                 "$BIN" -g 20 -n 2 -v
run "unknown algorithm"          "$BIN" -a foo "R"
run "--2x2 with -s"              "$BIN" --2x2 -s "R"
echo "-- unit tests"
run "test_cube"                  "$TEST_BIN"

echo
echo "-v (3D viewer) is not checked here: it only exits via the GLUT window."
echo
if ((fail)); then
	printf '\033[31m%d / %d cases leaked\033[0m\n' "$fail" $((pass + fail))
	exit 1
fi
printf '\033[32mall %d cases: no leaks\033[0m\n' "$pass"
