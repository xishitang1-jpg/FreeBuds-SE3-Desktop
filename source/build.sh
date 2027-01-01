#!/bin/sh
set -eu
# Linux x86-64 with GCC and GNU ld (i386pep). Windows x64 ABI, no custom runtime.
for i in card strip digits icon mark; do convert "$i.png" -depth 8 BGRA:"$i.raw"; done
gcc -O3 -fno-math-errno -DBAKING bake.c artwork.S -lm -o bake
./bake
printf 'IMPORTS\n' >imports.def
sed -nE 's/^API\(([^,]+),[^,]+,([^,]+),.*/\2=\1.\2/p' platform.h >>imports.def
gcc -Wall -Wextra -Wframe-larger-than=3000 -mabi=ms -maccumulate-outgoing-args -fshort-wchar -mno-red-zone -ffreestanding -fno-stack-protector -fno-asynchronous-unwind-tables -fno-ident -fno-jump-tables -O3 -fno-math-errno -fno-tree-loop-distribute-patterns -c main.c assets.S
ld -mi386pep --dynamicbase --nxcompat --no-insert-timestamp --subsystem windows -e Entry -s -o ../FreeBudsSE3.exe main.o assets.o imports.def
