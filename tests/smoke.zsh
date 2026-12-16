#!/bin/zsh
# Offline regression for the published example. Candidate strings are supplied.
set -eu
root=${0:A:h:h}
m="$root/scripts/match"
img="$root/assets/demo.jpg"
for box in '188 171 700 140' '717 380 172 75'; do
  grid=$("$m" probe "$img" ${=box})
  [[ "$grid" == 'BLOCK=16 GX=0 GY=0 '* ]] || { print -u2 "$grid"; exit 1; }
done
print '网格检查通过 / Grid checks passed'
if [[ ! -f "${CODEX_HOME:-$HOME/.codex}/cache/wechat-mosaic-cracker/fonts/digits.woff2" ]]; then
  print '未安装 MiSans，跳过候选复核 / MiSans unavailable, skipping candidate checks'
  exit 0
fi
unset FONT_PATH PROFILE STARTS STROKES
export PAPER=194 INK=20 TOP=1
row=$("$m" scan "$img" 200 221 45.145 15 '无敌了随便识别，我乱打几个字试')
[[ "$row" == *'within=126/126 '* ]] || { print -u2 "$row"; exit 1; }
last=$(STROKES='229,249;230,249;231,249;232,249' "$m" scan "$img" 200 288 46 1 试)
[[ "$last" == *'within=13/13 '* ]] || { print -u2 "$last"; exit 1; }
alts=$(STARTS=727,751,763,809,821,849,878 "$m" scan "$img" 727 431 25 6 'v 我 50' 'v 我 30')
print -r -- "$alts" | awk '/^\[v 我 / {if ($4 != "within=27/27" || (n && $6 != sum)) exit 1; sum=$6; n++} END {if (n!=2) exit 1}'
if "$m" scan "$img" 200 221 46 2 一 >/dev/null 2>&1; then
  print -u2 'Expected rejection of a candidate with the wrong length'
  exit 1
fi
print '候选复核通过，数字仍有歧义 / Candidate checks passed, digits remain ambiguous'
