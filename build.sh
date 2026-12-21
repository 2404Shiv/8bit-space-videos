#!/bin/bash
# usage: ./build.sh episodes/NNN_name   -> episodes/NNN_name/out.mp4
set -e
R=$(cd "$(dirname "$0")" && pwd); cd "$1"
gcc -O3 -march=native -ffast-math -fopenmp -I"$R/engine" video.c -o /tmp/ep -lm
python3 music.py
/tmp/ep | ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s 270x480 -r 30 -i - -i m_full.wav -vf "scale=1080:1920:flags=neighbor,format=yuv420p" -c:v libx264 -crf 19 -preset veryfast -c:a aac -b:a 112k -ar 44100 -movflags +faststart tmp.mp4
mv tmp.mp4 out.mp4
