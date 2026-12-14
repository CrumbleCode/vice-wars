#!/usr/bin/env bash
# Dev tool: one screenshot a second (1280 px wide) of the primary monitor into D:\Videos\turfwar-test\<session>\.
# Usage: capture.sh [session-name]. Stop it by killing the ffmpeg process it prints.
set -e
name=${1:-$(date +%Y%m%d-%H%M%S)}
out="/d/Videos/turfwar-test/$name"
mkdir -p "$out"
echo "session $out"
exec "/c/Program Files/Virtual Desktop Streamer/ffmpeg.exe" -hide_banner -loglevel error \
  -filter_complex "ddagrab=output_idx=0:framerate=1,hwdownload,format=bgra,scale=1280:-2" \
  -q:v 5 "D:/Videos/turfwar-test/$name/shot_%05d.jpg"
