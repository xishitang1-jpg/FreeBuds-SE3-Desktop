set -eu
gcc -O3 preview.c assets.S -lm -o preview
./preview | ffmpeg -loglevel error -f rawvideo -video_size 1164x490 -pixel_format bgra -framerate 60 -i - -an -c:v libx264 -preset fast -crf 15 -pix_fmt yuv420p -movflags +faststart -y "$1"
