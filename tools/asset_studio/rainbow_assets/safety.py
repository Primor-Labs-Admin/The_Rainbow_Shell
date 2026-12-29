import hashlib
import os
import re
from pathlib import Path

from PIL import Image

MAX_SIDE = 16384
MAX_PIXELS = 64 * 1024 * 1024
Image.MAX_IMAGE_PIXELS = MAX_PIXELS


def sha256_bytes(data):
    return hashlib.sha256(data).hexdigest()


def sha256_file(path):
    return sha256_bytes(Path(path).read_bytes())


def slug(text, fallback="item"):
    s = re.sub(r"[^A-Za-z0-9_-]+", "_", str(text)).strip("_")[:64]
    return s or fallback


def inside(path, base):
    p, b = os.path.realpath(path), os.path.realpath(base)
    return p == b or p.startswith(b + os.sep)


def source_file(base, rel):
    """Um arquivo citado por um manifesto: tem de ficar dentro da pasta da fonte."""
    p = Path(base) / rel
    if not inside(p, base) or not p.is_file():
        raise ValueError(f"arquivo fora da fonte ou ausente: {rel}")
    return p


def git_root(path):
    p = Path(os.path.realpath(path))
    for d in (p, *p.parents):
        if (d / ".git").exists():
            return d
    return None


def new_output(path):
    """Saída de exportação: pasta nova ou vazia. Nunca sobrescreve."""
    p = Path(path)
    if p.exists() and (not p.is_dir() or any(p.iterdir())):
        raise FileExistsError(f"a saída já existe e não está vazia: {p}")
    p.mkdir(parents=True, exist_ok=True)
    return p


def new_file(path):
    p = Path(path)
    if p.exists():
        raise FileExistsError(f"o arquivo já existe: {p}")
    p.parent.mkdir(parents=True, exist_ok=True)
    return p
