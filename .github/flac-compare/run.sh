#!/bin/sh
# Compares FLAC reading between a base source tree and this one: the data read
# must be identical; the speed of both is reported but never fails the run.
#
# usage: run.sh BASE_SOURCE_DIR WORK_DIR
# CMAKE_ARGS is passed on to the three CMake configurations.
set -eu

here=$(cd "$(dirname "$0")" && pwd)
head=$(cd "$here/../.." && pwd)
base=$(cd "$1" && pwd)
mkdir -p "$2"
work=$(cd "$2" && pwd)
cc=${CC:-cc}
libs="$(pkg-config --libs flac ogg vorbis vorbisenc opus) -lm"
sanitize="-fsanitize=address,undefined -fno-sanitize-recover=all"

# build NAME SOURCE_DIR CFLAGS
build () {
	# shellcheck disable=SC2086
	cmake -S "$2" -B "$work/$1" -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS="$3" \
		-DBUILD_SHARED_LIBS=OFF -DBUILD_PROGRAMS=OFF -DBUILD_EXAMPLES=OFF \
		-DBUILD_TESTING=OFF -DENABLE_MPEG=OFF ${CMAKE_ARGS:-} > "$work/$1.log"
	cmake --build "$work/$1" --parallel 4 >> "$work/$1.log"
}

# link NAME PROGRAM CFLAGS
link () {
	# shellcheck disable=SC2086
	$cc -std=c99 -O2 $3 -I"$work/$1/include" -I"$head/include" \
		"$here/$2.c" "$work/$1/libsndfile.a" $libs -o "$work/$2-$1"
}

build base "$base" ""
build head "$head" ""
build sanitized "$head" "$sanitize"
link base compare ""
link sanitized compare "$sanitize"
link base bench ""
link head bench ""

mkdir -p "$work/data"
python3 -I "$here/gen.py" "$work/data"

echo "Comparing the data read"
count=0
for file in "$work"/data/*.flac; do
	want=$("$work/compare-base" "$file")
	got=$("$work/compare-sanitized" "$file")
	if [ "$want" != "$got" ]; then
		echo "DIFFERENT: $file (base $want, head $got)"
		exit 1
	fi
	count=$((count + 1))
done
echo "identical on $count files"

report () {
	echo "### FLAC read time, $(uname -sm), $(pkg-config --modversion flac) libFLAC, $($cc --version | head -n 1)"
	echo
	echo "Best of 15 reads, in ms. Shared runners are noisy: small differences mean nothing."
	echo
	echo "| file | read type | base | head | head / base |"
	echo "|---|---|---:|---:|---:|"
	for file in "$work"/data/bench_*.flac; do
		for type in s i f; do
			old="" new=""
			# Alternate, so that a slow spell of the machine hits both.
			for _ in 1 2 3; do
				old="$old $("$work/bench-base" "$file" $type)"
				new="$new $("$work/bench-head" "$file" $type)"
			done
			old=$(echo "$old" | tr ' ' '\n' | grep . | sort -n | head -n 1)
			new=$(echo "$new" | tr ' ' '\n' | grep . | sort -n | head -n 1)
			awk -v f="$(basename "$file" .flac)" -v t=$type -v o="$old" -v n="$new" \
				'BEGIN { printf "| %s | %s | %s | %s | %.3f |\n", f, t, o, n, n / o }'
		done
	done
}
report | tee "$work/report.md"
