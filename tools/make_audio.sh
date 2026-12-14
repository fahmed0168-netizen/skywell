#!/bin/sh
# Converts the sourced recordings to the format the mixer wants: 44.1 kHz mono 16-bit PCM.
set -e
cd /tmp/audio
mkdir -p out
F=/opt/instinct/media/bin/ffmpeg
run() { "$F" -hide_banner -loglevel error -y "$@"; }

run -i ui/click5.wav -ac 1 -ar 44100 -af silenceremove=start_periods=1:start_threshold=-50dB,atrim=0:0.32,afade=t=out:st=0.26:d=0.06 -c:a pcm_s16le out/ui-click.wav
run -i break/bfh1_rock_hit_01.ogg -ac 1 -ar 44100 -af atrim=0:0.22,afade=t=out:st=0.16:d=0.06 -c:a pcm_s16le out/kick.wav
run -i whoosh2_0.wav -ac 1 -ar 44100 -af silenceremove=start_periods=1:start_threshold=-45dB,atrim=0:0.55,afade=t=out:st=0.45:d=0.10 -c:a pcm_s16le out/flip.wav
run -i break/bfh1_hit_02.ogg -ac 1 -ar 44100 -af atrim=0:0.55,afade=t=out:st=0.45:d=0.10 -c:a pcm_s16le out/land.wav
run -i break/bfh1_rock_breaking_01.ogg -ac 1 -ar 44100 -af atrim=0:1.10,afade=t=out:st=0.95:d=0.15 -c:a pcm_s16le out/die.wav
run -i bell_ding1.wav -ac 1 -ar 44100 -af atrim=0:1.30,afade=t=out:st=1.10:d=0.20 -c:a pcm_s16le out/best.wav
run -i wind.wav -i wind.wav -filter_complex acrossfade=d=0.6 -ac 1 -ar 44100 -c:a pcm_s16le out/ambience.wav

ls -la out
P=/opt/instinct/media/bin/ffprobe
for f in out/*.wav; do
  printf '%-22s %8s s  ' "$f" "$("$P" -v error -show_entries format=duration -of csv=p=0 "$f")"
  "$P" -v error -show_entries stream=channels,sample_rate -of csv=p=0 "$f"
done
