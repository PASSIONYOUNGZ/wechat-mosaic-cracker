"""Portable setup and offline launcher. Only setup may use the network."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys
from tempfile import NamedTemporaryFile
from urllib.request import urlopen
import venv

HERE = Path(__file__).resolve().parent
HOME = Path(os.environ.get("CODEX_HOME") or Path.home() / ".codex")
CACHE = HOME / "cache" / "wechat-mosaic-cracker"
ENV = CACHE / f"py{sys.version_info.major}{sys.version_info.minor}-{sys.platform}"
PYTHON = ENV / ("Scripts/python.exe" if os.name == "nt" else "bin/python")
FONTS = CACHE / "fonts"


def fetch_font(name, digest):
    path = FONTS / name
    if path.exists():
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise ValueError(f"SHA-256 mismatch, check cached file {path}")
        return
    if name in ("digits.woff2", "qm.woff2"):
        index = 0 if name == "digits.woff2" else 10
        remote = f"misans-webfont@4.3.1/misans/misans-regular/{index}.woff2"
    elif name.startswith("MiSans-Regular.") and Path(name).name == name:
        remote = f"misans@5.0.0/lib/Normal/{name}"
    else:
        raise ValueError("Unexpected font name")
    for attempt in range(3):
        try:
            with urlopen("https://cdn.jsdelivr.net/npm/" + remote, timeout=40) as response:
                data = response.read(4 * 1024 * 1024)
            break
        except OSError:
            if attempt == 2:
                raise
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f"SHA-256 mismatch for {name}")
    with NamedTemporaryFile(dir=FONTS, delete=False) as tmp:
        tmp.write(data)
    Path(tmp.name).replace(path)


def main(args):
    if not args:
        sys.exit("Usage: portable.py setup | probe IMAGE X Y W H | scan IMAGE X BASELINE PITCH COUNT [TEXT ...]")
    if args == ["setup"]:
        if sys.version_info < (3, 10):
            sys.exit("Use Python 3.10+ with venv and pip")
        if not PYTHON.is_file():
            venv.create(ENV, with_pip=True)
        subprocess.run([PYTHON, "-m", "pip", "install", "--disable-pip-version-check",
                        "--only-binary=:all:", "-r", HERE / "requirements.txt"], check=True)
        print("校验字体 / Verifying MiSans", flush=True)
        FONTS.mkdir(parents=True, exist_ok=True)
        for entry in (HERE / "fonts.sha256").read_text(encoding="utf-8").splitlines():
            digest, name = entry.split()
            fetch_font(name, digest)
        return subprocess.call([PYTHON, "-X", "utf8", HERE.parent / "tests" / "portable_smoke.py", FONTS])
    if not PYTHON.is_file():
        sys.exit("Run portable.py setup with this Python first")
    return subprocess.call([PYTHON, "-X", "utf8", HERE / "portable_match.py", FONTS, *args])


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv[1:]))
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        sys.exit(f"portable: {error}")
