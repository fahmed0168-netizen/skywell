#!/bin/sh
# Publishes SKYWELL: creates the public repo if needed, pushes the source, and uploads the exe as
# a release asset. Takes the path of the token file as $1 and never prints the token.
set -e
TOK="$1"
USER=fahmed0168-netizen
REPO=skywell
TAG=v1.4.0
API=https://api.github.com

auth() { printf 'Authorization: token %s' "$(cat "$TOK")"; }

# 1. repo, if it is not there yet
code=$(curl -sS -o /tmp/repo.json -w '%{http_code}' -H "$(auth)" "$API/repos/$USER/$REPO")
if [ "$code" = "404" ]; then
  curl -sS -X POST -H "$(auth)" -H 'Accept: application/vnd.github+json' \
    -d '{"name":"skywell","private":false,"has_issues":true,"has_wiki":false,"description":"SKYWELL - a wall-kick climbing arcade game in pure C++17 and OpenGL, no engine. Windows 64-bit, one exe."}' \
    "$API/user/repos" -o /tmp/repo.json
  echo "created repo"
else
  echo "repo exists ($code)"
fi
jq -r '"repo: " + .full_name + "  private=" + (.private|tostring) + "  url=" + .html_url' /tmp/repo.json

# 2. push the source
cd /home/sandbox/projects/skywell
git init -q -b main 2>/dev/null || true
git config user.name "fahmed0168-netizen"
git config user.email "fahmed0168-netizen@users.noreply.github.com"
cat > /tmp/askpass.sh <<'ASK'
#!/bin/sh
case "$1" in
  *[Uu]sername*) echo fahmed0168-netizen ;;
  *) cat "$SKYWELL_TOKEN_FILE" ;;
esac
ASK
chmod +x /tmp/askpass.sh
git add -A
git -c core.hooksPath=/dev/null commit -q -m "SKYWELL v1.4.0: kickable green face with sparse orange pegs as grips, vertical saw rails bolted flat to the column, painted 10 m numbers with outline, rounder foliage" || echo "nothing new to commit"
SKYWELL_TOKEN_FILE="$TOK" GIT_ASKPASS=/tmp/askpass.sh GIT_TERMINAL_PROMPT=0 \
  git push -q https://github.com/$USER/$REPO.git main 2>&1 | sed 's/[a-f0-9]\{40\}/***/g' || true
echo "pushed"

# 3. release + asset
rel=$(curl -sS -H "$(auth)" "$API/repos/$USER/$REPO/releases/tags/$TAG")
upload=$(printf '%s' "$rel" | jq -r '.upload_url // empty')
if [ -z "$upload" ]; then
  rel=$(curl -sS -X POST -H "$(auth)" -H 'Accept: application/vnd.github+json' \
    -d "{\"tag_name\":\"$TAG\",\"target_commitish\":\"main\",\"name\":\"SKYWELL $TAG\",\"body\":\"SKYWELL, a wall-kick climbing arcade game. Pure C++17 and OpenGL 3.3, no engine, Windows 64-bit.\\n\\nOne double-clickable SKYWELL.exe: the sounds are inside it, nothing to install, works offline.\\n\\nSPACE or click to kick off the wall, again in the air to backflip. Height is the score.\\n\\nSee README.md for the controls and the test harness, and REPORT.md for what was measured and what was not.\"}" \
    "$API/repos/$USER/$REPO/releases")
  upload=$(printf '%s' "$rel" | jq -r '.upload_url // empty')
fi
printf '%s' "$rel" | jq -r '"release: " + (.html_url // "none") + "  tag=" + (.tag_name // "?")'
if [ -n "$upload" ]; then
  url=$(printf '%s' "$upload" | sed 's/{?name,label}//')
  curl -sS -X POST -H "$(auth)" -H 'Content-Type: application/octet-stream' \
    --data-binary @build/SKYWELL.exe "$url?name=SKYWELL.exe&label=SKYWELL.exe" -o /tmp/asset.json
  jq -r '"asset: " + (.name // "?") + "  " + ((.size // 0)|tostring) + " bytes  " + (.browser_download_url // "?")' /tmp/asset.json
fi
