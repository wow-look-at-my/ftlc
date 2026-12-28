#!/bin/bash
# usage: tests/run.sh <ftlc> [case]...
# Each folder is a case. A line of `orders` names the units of one program in link order.
# `expect` holds the output of every program, and then its exit code.
# `flags` is optional: it holds more compile flags. `<unit>.flags` holds the flags of one unit.
# `env` is optional: it holds variables for the link.
set -u
[ $# -ge 1 ] || { echo "usage: $0 <ftlc> [case]..." >&2; exit 2; }
ftlc=$(realpath -e "$1") || exit 2
shift
cd "$(dirname "$0")" || exit 2
[ $# -gt 0 ] || set -- */
work=$(mktemp -d) || exit 2
trap 'rm -r "$work"' EXIT
bad=0 links=0
fail() { echo "FAIL $1"; head -5 "$work/log"; bad=$((bad + 1)); }
for t in "$@"; do
	t=${t%/}
	[ -s "$t/orders" ] && [ -f "$t/expect" ] || { echo "FAIL $t: no orders or no expect file"; bad=$((bad + 1)); continue; }
	out=$work/$t
	mkdir "$out"
	built=1
	flags=() vars=()
	[ ! -f "$t/flags" ] || read -ra flags < "$t/flags"
	[ ! -f "$t/env" ] || read -ra vars < "$t/env"
	for u in $(tr ' ' '\n' < "$t/orders" | sort -u); do
		own=()
		[ ! -f "$t/$u.flags" ] || read -ra own < "$t/$u.flags"
		"$ftlc" -std=c++20 -w "${flags[@]}" "${own[@]}" -c "$t/$u" -o "$out/$u.o" > "$work/log" 2>&1 || { fail "$t: compile $u"; built=0; }
	done
	[ $built = 1 ] || continue
	while read -r order; do
		links=$((links + 1))
		read -ra units <<< "$order"
		if ! env "${vars[@]}" "$ftlc" -w "${units[@]/#/$out/}" -o "$out/a.out" > "$work/log" 2>&1; then
			fail "$t: link $order"
			continue
		fi
		{ timeout 20 "$out/a.out" < /dev/null; echo "exit $?"; } > "$work/got" 2>&1
		diff "$t/expect" "$work/got" > "$work/log" || fail "$t: output of $order"
	done < <(sed 's/[^ ]\+/&.o/g' "$t/orders")
done
echo "$# cases, $links links, $bad failures"
[ $bad = 0 ]
