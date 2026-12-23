#!/usr/bin/env python3
"""Build a DEV source-only first-run kit from an exact Git revision, no game data."""
import argparse
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import tarfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
import trs_base_receipt as receipts

TOOLS = ("primeira_execucao.py", "primeira_execucao_esperado.json",
         "trs_base_receipt.py", "ctsprites.py", "sprite_lab.py")
SUFFIXES = {".c", ".h", ".cpp", ".m", ".py", ".md", ".txt", ".plist",
            ".bat", ".json", ".ps1", ".btn", ".inc", ".sh",
            ".rc", ".manifest", ".cmake"}  # platform/windows: recursos e compilação cruzada do Windows
BASENAMES = {"LICENSE", "CMakeLists.txt", ".gitignore"}


def kit(repo, dest):
    repo, dest = Path(repo).resolve(), Path(dest).resolve()
    rev = subprocess.check_output(["git", "-C", str(repo), "rev-parse", "HEAD"], text=True).strip()
    if dest.exists():
        raise ValueError("destination already exists")
    dest.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=dest.parent) as temp:
        work = Path(temp)
        stage = work / "kit"
        stage.mkdir()
        archive = stage / "motor-fonte.tar"
        with archive.open("wb") as f:
            subprocess.run(["git", "-C", str(repo), "archive", "--format=tar", rev + ":motor"],
                           check=True, stdout=f)
        with tarfile.open(archive, "r:") as tf:
            files = [m for m in tf.getmembers() if m.isfile()]
            for m in files:
                p = Path(m.name)
                if p.name not in BASENAMES and p.suffix.lower() not in SUFFIXES:
                    raise ValueError("source extension not allowed: " + m.name)
            if not files:
                raise ValueError("empty source")
        receipts.extrair_snapshot(archive, work / "source-check")
        (stage / "motor-fonte.json").write_text(json.dumps({
            "formato": "trsfonte/1", "commit": rev, "sha256": receipts.digest(archive)
        }, indent=2) + "\n", encoding="utf-8")
        (stage / "tools").mkdir()
        for name in TOOLS:
            content = subprocess.check_output(["git", "-C", str(repo), "show", rev + ":tools/" + name])
            (stage / "tools" / name).write_bytes(content)
        shutil.copyfile(work / "source-check/LICENSE", stage / "LICENSE")
        shutil.copyfile(work / "source-check/snes/LICENSE.LakeSnes.txt", stage / "LICENSE.LakeSnes.txt")
        (stage / "BUILD.txt").write_text(
            f"Source: {rev}\nDEV only; source kit, no ROM or generated assets.\n"
            "Code separation and real-ROM setup NOT certified.\n", encoding="utf-8")
        paths = sorted(p for p in stage.rglob("*") if p.is_file())
        (stage / "SHA256SUMS").write_text("".join(
            f"{receipts.digest(p)}  {p.relative_to(stage).as_posix()}\n" for p in paths), encoding="utf-8")
        stage.rename(dest)
    print(f"source kit: {len(files)} tracked files; commit {rev}")


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", default=str(Path(__file__).resolve().parents[1]))
    ap.add_argument("--out", required=True)
    a = ap.parse_args()
    kit(a.repo, a.out)
