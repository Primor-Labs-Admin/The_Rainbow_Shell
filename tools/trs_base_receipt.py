#!/usr/bin/env python3
"""Local integrity receipt for the clean source, original assets and matching oracle.
Not a signature or a proof of gameplay; never distribute the receipt's inputs.
"""
import hashlib
import json
import os
from pathlib import Path
import re
import sys
import tempfile
import shutil
import subprocess
import tarfile
from pathlib import PurePosixPath


def digest(path):
    h = hashlib.sha256()
    with path.open("rb") as f:
        for block in iter(lambda: f.read(1024 * 1024), b""):
            h.update(block)
    return h.hexdigest()


def emitir(base, rev):
    base = Path(base).resolve()
    if not re.fullmatch(r"[0-9a-f]{40}", rev):
        raise ValueError("invalid source revision")
    paths = {"fonte_sha256": base / "motor-fonte.tar",
             "base_sha256": base / "ct_assets.dat",
             "oraculo_sha256": base / "arvore/build/ct"}
    if not os.access(paths["oraculo_sha256"], os.X_OK):
        raise ValueError("oracle is missing or not executable")
    info = {"formato": "trsbase/1", "commit": rev}
    info.update({key: digest(path) for key, path in paths.items()})
    fd, tmp = tempfile.mkstemp(prefix=".motor-base-", dir=base)
    try:
        with os.fdopen(fd, "w", encoding="utf-8") as f:
            json.dump(info, f, sort_keys=True)
            f.write("\n")
        os.replace(tmp, base / "motor-base.json")
    finally:
        if os.path.exists(tmp):
            os.unlink(tmp)
    return info


def caminhos(base):
    base = Path(base).resolve()
    return {"fonte_sha256": base / "motor-fonte.tar",
            "base_sha256": base / "ct_assets.dat",
            "oraculo_sha256": base / "arvore/build/ct"}


def conferir(base):
    base = Path(base).resolve()
    try:
        receipt = base / "motor-base.json"
        if receipt.resolve() != receipt:
            return False
        info = json.loads(receipt.read_text(encoding="utf-8"))
        return (info.get("formato") == "trsbase/1"
                and bool(re.fullmatch(r"[0-9a-f]{40}", info.get("commit", "")))
                and all(p.resolve() == p and digest(p) == info.get(k)
                        for k, p in caminhos(base).items())
                and os.access(caminhos(base)["oraculo_sha256"], os.X_OK))
    except (OSError, ValueError, TypeError, AttributeError):
        return False


def extrair_snapshot(archive, dest):
    """Validate all paths before extracting; never copy generated files from the live tree."""
    with tarfile.open(archive, "r:") as tf:
        members = tf.getmembers()
        seen = set()
        for m in members:
            p = PurePosixPath(m.name)
            if (p.is_absolute() or not p.parts or ".." in p.parts or p in seen
                    or not (m.isfile() or m.isdir())
                    or p.parts[0] in ("build", "third_party", "saves", ".git")
                    or p.parts[:2] in (("src", "data"), ("src", "xlat"))
                    or p.suffix.lower() in (".sfc", ".smc", ".srm", ".state", ".wram")
                    or p.name in ("ct_assets.dat", "ct_tables.dat", "ct_mapedits.dat")):
                raise ValueError("invalid motor source member: " + m.name)
            seen.add(p)
        if PurePosixPath("tools/setup.py") not in seen:
            raise ValueError("motor source has no setup")
        dest.mkdir()
        tf.extractall(dest, members=members)


def fonte_disponivel(root, motor, oracle):
    """Only Linux and a source revision with a locally built oracle are supported."""
    root = Path(root).resolve()
    return (sys.platform.startswith("linux") and not oracle
            and Path(motor).resolve() == root / "motor"
            and ((root / ".git").exists()
                 or ((root / "motor-fonte.tar").is_file()
                     and (root / "motor-fonte.json").is_file())))


def preparar_fonte(root, work, dest):
    root, work, dest = map(Path, (root, work, dest))
    archive = work / "motor-fonte.tar"
    if (root / ".git").exists():
        rev = subprocess.check_output(["git", "-C", str(root), "rev-parse", "HEAD"], text=True).strip()
        with archive.open("wb") as f:
            subprocess.run(["git", "-C", str(root), "archive", "--format=tar", rev + ":motor"],
                           stdout=f, check=True)
    else:
        info = json.loads((root / "motor-fonte.json").read_text(encoding="utf-8"))
        rev = info["commit"]
        shutil.copyfile(root / "motor-fonte.tar", archive)
        if info.get("formato") != "trsfonte/1" or digest(archive) != info.get("sha256"):
            raise ValueError("motor source archive hash mismatch")
    if not re.fullmatch(r"[0-9a-f]{40}", rev):
        raise ValueError("invalid motor revision")
    extrair_snapshot(archive, dest)
    return rev


def invalidar(base):
    receipt = Path(base) / "motor-base.json"
    receipt.unlink(missing_ok=True)


def instalar_preparo(base, work, motor, rev, expected_sha):
    """Copy only the source snapshot and local oracle; receipt is published last."""
    base, work, motor = map(lambda p: Path(p).resolve(), (base, work, motor))
    paths = caminhos(base)
    if digest(paths["base_sha256"]) != expected_sha:
        raise ValueError("original assets changed before receipt")
    for p in paths.values():
        if p.resolve() != p:
            raise ValueError("symlink in base preparation paths")
    oracle = motor / "build/ct"
    if not oracle.is_file() or not os.access(oracle, os.X_OK):
        raise ValueError("locally built oracle missing")
    invalidar(base)
    for src, dst in ((work / "motor-fonte.tar", paths["fonte_sha256"]),
                     (oracle, paths["oraculo_sha256"])):
        dst.parent.mkdir(parents=True, exist_ok=True)
        fd, tmp = tempfile.mkstemp(prefix=".preparo-", dir=dst.parent)
        os.close(fd)
        try:
            shutil.copy2(src, tmp)
            if digest(Path(tmp)) != digest(src):
                raise ValueError("copy verification failed")
            os.replace(tmp, dst)
        finally:
            if os.path.exists(tmp):
                os.unlink(tmp)
    if digest(paths["base_sha256"]) != expected_sha:
        raise ValueError("original assets changed during receipt")
    return emitir(base, rev)


if __name__ == "__main__":
    emitir(sys.argv[1], sys.argv[2])
