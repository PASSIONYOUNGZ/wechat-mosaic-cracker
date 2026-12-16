"""Offline checks using the published screenshots and supplied candidates."""
from pathlib import Path
import shlex
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
IMAGE = ROOT / "assets" / "demo.jpg"
MATCH = [sys.executable, "-X", "utf8", ROOT / "scripts" / "portable_match.py", sys.argv[1]]


def check(mode, args, expected):
    result = subprocess.check_output([*MATCH, mode, IMAGE, *shlex.split(args)], encoding="utf-8")
    if expected not in result:
        sys.exit(f"Expected {expected}, got {result}")


for box in ("188 171 700 140", "717 380 172 75"):
    check("probe", box, "BLOCK=16 GX=0 GY=0")
check("scan", "200 221 45.145 15 无敌了随便识别，我乱打几个字试 --top 2 --paper 194 --ink 20",
      "within=126/126")
check("scan", '727 431 25 6 "v 我 50" --starts 727,751,763,809,821,849,878 --paper 194 --ink 20 --only',
      "within=27/27")
bad = subprocess.run([*MATCH, "scan", IMAGE, "200", "221", "46", "2", "一"],
                     capture_output=True, encoding="utf-8")
if bad.returncode == 0 or "check character count" not in bad.stderr:
    sys.exit("Expected rejection of a candidate with the wrong length")
print("网格与候选复核通过 / Grid and candidate checks passed")
