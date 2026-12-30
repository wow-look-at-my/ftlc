#!/usr/bin/env bash
# Builds the compiler from src/ into build/, as docs/build.md describes.
set -euo pipefail
cd "$(dirname "$0")/.."

seed= fetch= fast= targets= check= update=
seed_version=0.4.28
seed_sha256=aa745a5c199ed656c109e4dc41fb6d251168a2a8b29cbc4eab0aae382271665c
while [ $# -gt 0 ]; do
	case "$1" in
		--seed) seed=$2; shift ;;
		--fetch-seed) fetch=1 ;;
		--fast) fast=1 ;;
		--targets) targets=1 ;;
		--check-checksums) targets=1 check=1 ;;
		--update-checksums) targets=1 update=1 ;;
		--help)
			echo "usage: tools/bootstrap.sh [--seed <ftlc>] [--fast] [--targets] [--check-checksums] [--update-checksums]"
			echo "  (no option)          build/stage2; stage 3 must be the same bytes"
			echo "  --seed <ftlc>        build stage 1 with an installed ftlc (default: g++-14, or \$CXX)"
			echo "  --fetch-seed         download the upstream $seed_version x64-linux release, check its SHA-256, use it as the seed"
			echo "  --fast               stop at build/stage1: no runtime memo, no stage 3"
			echo "  --targets            also build dist/ for every target in checksums.txt"
			echo "  --check-checksums    --targets, then fail if dist/ differs from checksums.txt"
			echo "  --update-checksums   --targets, then rewrite checksums.txt from dist/"
			exit 0 ;;
		*) echo "bootstrap: unknown option $1" >&2; exit 2 ;;
	esac
	shift
done

flags="-std=c++23 -O3 -Wall -Wextra -Wno-unused-parameter"
gxx=${CXX:-g++-14}
mkdir -p build/gen

if [ -n "$fetch" ]; then
	seed=$PWD/build/seed-$seed_version
	if ! echo "$seed_sha256  $seed" | sha256sum -c --status 2> /dev/null; then
		curl -fsSL --proto =https --max-time 300 -o "$seed" \
			"https://github.com/rysana-os/ftlc/releases/download/$seed_version/ftlc-x64-linux"
		echo "$seed_sha256  $seed" | sha256sum -c --status || {
			echo "bootstrap: the downloaded seed does not have SHA-256 $seed_sha256" >&2
			exit 1
		}
	fi
	chmod +x "$seed"
fi

if [ -n "$seed" ]; then
	"$seed" -std=c++23 -O3 src/tools/mkembed.cpp -o build/mkembed
	build/mkembed src build/gen
	"$seed" -std=c++23 -O3 -Isrc -Ibuild/gen src/tools/mkimage.cpp -o build/mkimage
	build/mkimage build/gen/libimage.bin build/gen/libimage_embed.cpp
	"$seed" $flags -Isrc -Ibuild/gen src/unity.cpp -static -o build/stage1
else
	"$gxx" -std=c++23 -O2 src/tools/mkembed.cpp -o build/mkembed
	build/mkembed src build/gen
	"$gxx" -std=c++23 -O1 -Isrc -Ibuild/gen src/tools/mkimage.cpp -o build/mkimage
	build/mkimage build/gen/libimage.bin build/gen/libimage_embed.cpp
	"$gxx" -std=c++23 -O0 -w -Isrc -Ibuild/gen src/unity.cpp -static -o build/stage0
	build/stage0 $flags -Isrc -Ibuild/gen src/unity.cpp -static -o build/stage1
fi
if [ -n "$fast" ]; then
	echo "bootstrap: build/stage1 is ready"
	exit 0
fi

top=$PWD
rm -rf build/rtmemo
mkdir -p build/rtmemo
n=0
for f in src/tools/train/*.c src/tools/train/*.cpp; do
	for o in -O0 -O3; do
		n=$((n + 1))
		mkdir -p "build/rtmemo/$n"
		(cd build/rtmemo && FTLC_RTMEMO_RECORD="$PWD/$n" FTLC_NOCACHE=1 "$top/build/stage1" $o "$top/$f" -o /dev/null)
	done
done
build/mkembed --rtmemo build/rtmemo build/gen
memo=-DFTLC_RTMEMO_IMAGE=$(sha256sum build/gen/rtmemo.inc | cut -c1-64)
build/stage1 $flags $memo -Isrc -Ibuild/gen src/unity.cpp -static -o build/stage2
build/stage2 $flags $memo -Isrc -Ibuild/gen src/unity.cpp -static -o build/stage3
cmp build/stage2 build/stage3
echo "bootstrap: build/stage2 is ready (stage 3 is the same bytes)"
[ -n "$targets" ] || exit 0

rm -rf dist
mkdir -p dist
while read -r sum name; do
	name=${name#\*} target=${name#ftlc-} target=${target%.exe}
	if [ "$target" = x64-linux ]; then cp build/stage2 "dist/$name"; continue; fi
	arch=${target%%-*} os=${target#*-} gen=build/gen/$target
	defines="-DFTL_ARCH_${arch^^} -DFTL_OS_${os^^}"
	build/mkembed src "$gen" "$target"
	build/stage2 $flags $defines -Isrc -I"$gen" src/tools/mkimage.cpp -o "build/mkimage-$target"
	"build/mkimage-$target" "$gen/libimage.bin" "$gen/libimage_embed.cpp"
	build/stage2 $flags $defines -Isrc -I"$gen" src/unity.cpp -static -o "build/cross-$target"
	mkdir -p "build/$target"
	case "$target" in
		a64-linux) hosted=-fsigned-char ;;
		*) hosted= ;;
	esac
	"build/cross-$target" $flags $hosted $defines -Isrc -I"$gen" src/unity.cpp -o "build/$target/ftlc"
	cp "build/$target/ftlc" "dist/$name"
done < checksums.txt

sums=$(cd dist && sha256sum $(sed 's/^[0-9a-f]* \*\{0,1\} *//' ../checksums.txt))
if [ -n "$update" ]; then
	printf '%s\n' "$sums" | tee checksums.txt
	echo "bootstrap: checksums.txt rewritten"
elif [ -n "$check" ]; then
	if [ "$sums" != "$(cat checksums.txt)" ]; then
		echo "bootstrap: dist/ does not match checksums.txt; run tools/bootstrap.sh --update-checksums" >&2
		diff <(printf '%s\n' "$sums") checksums.txt >&2 || true
		exit 1
	fi
	echo "bootstrap: dist/ matches checksums.txt"
fi
