#!/bin/sh
set -eu
gcc -O2 -Wall -Wextra -fsanitize=undefined,bounds test.c assets.S -lm -o test
./test
gcc -O2 -fshort-wchar -ffunction-sections -fdata-sections -Wl,--gc-sections -fsanitize=undefined,bounds integration.c assets.S -lm -o integration
./integration
gcc -O3 display_test.c assets.S -lm -o display_test
./display_test
