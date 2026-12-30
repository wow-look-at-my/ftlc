#!/usr/bin/env bash
# Times a built compiler and prints one markdown table row per workload: median wall and CPU seconds.
set -euo pipefail
cd "$(dirname "$0")/.."

if [ "${1:-}" = --help ]; then
	echo "usage: tools/bench.sh [<ftlc>]   (default: build/stage2; needs build/gen from tools/bootstrap.sh)"
	echo "  BENCH_RUNS=<n>         runs per workload, the median is reported (default 5)"
	echo "  BENCH_CORPUS=<dir>     also time SQLite and Lua when <dir> holds their sources"
	exit 0
fi
ftlc=${1:-build/stage2}
runs=${BENCH_RUNS:-5}
out=build/bench
mkdir -p "$out"
export FTLC_NOCACHE=1
TIMEFORMAT='%R %U %S'

measure() {
	local label=$1 i t wall=() cpu=()
	shift
	for ((i = 0; i < runs; i++)); do
		t=$({ time "$@" > /dev/null 2>&1; } 2>&1)
		wall+=("$(awk '{print $1}' <<< "$t")")
		cpu+=("$(awk '{printf "%.3f", $2 + $3}' <<< "$t")")
	done
	local w c
	w=$(printf '%s\n' "${wall[@]}" | sort -n | sed -n "$(((runs + 1) / 2))p")
	c=$(printf '%s\n' "${cpu[@]}" | sort -n | sed -n "$(((runs + 1) / 2))p")
	printf '| %-34s | %8s | %8s |\n' "$label" "$w" "$c"
}

all_train() {
	local f
	for f in src/tools/train/*.c src/tools/train/*.cpp; do "$ftlc" "$f" -o "$out/train"; done
}

flags="-std=c++23 -O3 -w"
memo=
[ -f build/gen/rtmemo.inc ] && memo=-DFTLC_RTMEMO_IMAGE=$(sha256sum build/gen/rtmemo.inc | cut -c1-64)

echo "| workload                           | wall s   | cpu s    |"
echo "|------------------------------------|----------|----------|"
measure "self-compile, all cores" "$ftlc" $flags $memo -Isrc -Ibuild/gen src/unity.cpp -static -o "$out/self"
measure "self-compile, one thread" "$ftlc" -j 1 $flags $memo -Isrc -Ibuild/gen src/unity.cpp -static -o "$out/self1"
measure "self-compile -O0, all cores" "$ftlc" -std=c++23 -O0 -w $memo -Isrc -Ibuild/gen src/unity.cpp -static -o "$out/self0"
measure "46 training programs, -O3" all_train
measure "hello.c" "$ftlc" src/tools/train/hello.c -o "$out/hello"
measure "all_headers.cpp" "$ftlc" src/tools/train/all_headers.cpp -o "$out/headers"
measure "dats/cases/language.cpp" "$ftlc" -w dats/cases/language.cpp -o "$out/language"
measure "run: compiler built at -O3 (-j 1)" "$out/self" -j 1 $flags $memo -Isrc -Ibuild/gen src/unity.cpp -static -o "$out/self2"

corpus=${BENCH_CORPUS:-}
if [ -n "$corpus" ] && [ -f "$corpus/sqlite-amalgamation-3460100/sqlite3.c" ]; then
	sq=$corpus/sqlite-amalgamation-3460100
	sqflags="-w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION"
	measure "SQLite, all cores" "$ftlc" $sqflags "$sq/sqlite3.c" "$sq/shell.c" -o "$out/sqlite"
	measure "SQLite, one thread" "$ftlc" -j 1 $sqflags "$sq/sqlite3.c" "$sq/shell.c" -o "$out/sqlite1"
	measure "SQLite -O0" "$ftlc" -O0 $sqflags "$sq/sqlite3.c" "$sq/shell.c" -o "$out/sqlite0"
	if [ -f "$corpus/bench.sql" ]; then
		measure "run: SQLite bench.sql" "$out/sqlite" :memory: ".read $corpus/bench.sql"
	fi
fi
if [ -n "$corpus" ] && [ -d "$corpus/lua-5.4.7/src" ]; then
	lua=$(ls "$corpus"/lua-5.4.7/src/*.c | grep -v luac.c)
	measure "Lua, all cores" "$ftlc" -w -DLUA_USE_POSIX $lua -o "$out/lua"
	if [ -f "$corpus/bench.lua" ]; then
		measure "run: Lua bench.lua" "$out/lua" "$corpus/bench.lua"
	fi
fi
