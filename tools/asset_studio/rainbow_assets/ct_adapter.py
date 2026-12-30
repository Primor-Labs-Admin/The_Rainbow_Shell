"""Adaptador opcional: sprites de campo de uma ROM do PRÓPRIO usuário, via motor/assets/sprites.py do ctport.

Nada do jogo é distribuído com a ferramenta. A saída fica só no computador do usuário e nunca dentro de um
repositório git. A montagem (blocos, espelhamento, ordem) é a que o ctport já usa.
"""
import sys
from pathlib import Path

from PIL import Image

from . import taxonomy as tx
from .compose import compose
from .safety import git_root, sha256_bytes

PC_NAMES = ["Crono", "Marle", "Lucca", "Robo", "Frog", "Ayla", "Magus"]
FACING = ["costas", "frente", "esquerda", "direita"]          # U, D, L, R
ACTIONS = {0: ("repouso", "Exploracao/Repouso"), 1: ("caminhada", "Exploracao/Caminhada"),
           6: ("corrida", "Exploracao/Corrida")}
GAPS = [
    "Sprites e animações de batalha (inclui chefes grandes e suas partes): não extraídos por este adaptador.",
    "Magias, projéteis, partículas, clima e efeitos de cenário: não extraídos.",
    "Tilesets, cenários, mapa-múndi, retratos, ícones, fontes, interface e cinemáticas: não extraídos.",
    "Chefes não são separados dos inimigos comuns (a tabela lida não diz).",
    "Só as ações 0 (repouso), 1 (caminhada) e 6 (corrida) têm nome documentado; o resto fica sem classificação.",
    "Duração convertida de passos de 60 Hz; não conferida contra o jogo rodando.",
]


def load_engine(motor_dir):
    motor = Path(motor_dir).resolve()
    for p in (motor / "assets", motor / "tools"):
        if not p.is_dir():
            raise ValueError(f"não é a pasta motor/ do ctport: {motor}")
        sys.path.insert(0, str(p))
    import sprites
    from ctlib import rom as romlib
    return sprites, romlib


def chip_image(tile, palette):
    im = Image.frombytes("P", (8, 8), bytes(tile))
    im.putpalette([v for c in palette for v in c])
    im.info["transparency"] = 0
    return im


def import_ct(archive, rom_path, motor_dir, ids=None, authorized=False, progress=None):
    if not authorized:
        raise PermissionError("confirme que você tem autorização para usar esta ROM")
    if git_root(archive.root):
        raise ValueError("o catálogo de uma ROM comercial não pode ficar dentro de um repositório git")
    sp, romlib = load_engine(motor_dir)
    rom = romlib.load(str(rom_path))
    rom_sha = sha256_bytes(bytes(rom))
    _, gfx_ptrs, pal_ptrs, asm_ptrs = sp.parse_tables(rom)
    ids = list(ids) if ids is not None else list(range(0, 256 + 248))
    failed, cache, done = [], {}, 0
    for n, si in enumerate(ids):
        try:
            h = sp.read_header(rom, si)
            if h["bitmap"] >= len(gfx_ptrs) or h["assembly"] >= len(asm_ptrs) or h["palette"] >= len(pal_ptrs):
                raise ValueError("cabeçalho fora das tabelas")
            if h["bitmap"] not in cache:
                cache[h["bitmap"]] = list(sp.decode_tiles(sp.read_sprite_graphics(rom, gfx_ptrs, h["bitmap"]), 4))
            done += _import_one(archive, sp, rom, rom_sha, si, h, cache[h["bitmap"]], pal_ptrs, asm_ptrs)
        except (IndexError, KeyError, ValueError) as exc:
            failed.append({"sprite": si, "erro": str(exc)[:80]})
        if progress and n % 25 == 0:
            progress(n + 1, len(ids))
    archive.sources["ct-snes-usa"] = {
        "kind": "rom-local", "rom_sha256": rom_sha, "frames": done, "failed": failed,
        "gaps": GAPS + ([f"{len(failed)} registros de sprite não puderam ser lidos."] if failed else [])}
    return done


def _import_one(archive, sp, rom, rom_sha, si, h, tiles, pal_ptrs, asm_ptrs):
    palette = sp.read_sprite_palette(rom, pal_ptrs, h["palette"])
    steps_by_action = {a: sp.build_anim(rom, si, a) for a in range(8)}
    # build_anim cai no repouso quando a ação não existe: não duplicar o repouso com outro nome
    idle = steps_by_action[0]
    anims = {a: s for a, s in steps_by_action.items() if s and (a == 0 or s != idle)}
    used = sorted({f for s in anims.values() for row, _ in s for f in row})
    units = sp.SIZE_TABLE[h["size"] & 3]
    size = units[0] * units[1] * 10
    later = [p for p in asm_ptrs if p > asm_ptrs[h["assembly"]]]
    total = min((min(later) - asm_ptrs[h["assembly"]]) // size if later else 0, 256)
    numbers = sorted(set(used) | set(range(total)))
    if not numbers:
        raise ValueError("sem quadros")

    if si < 7:
        name, category, conf = PC_NAMES[si], "01_Personagens", "confirmada"
    elif si >= 256:
        name, category, conf = f"inimigo_{si - 256:03d}", "03_Inimigos", "provavel"
    else:
        name, category, conf = f"sprite_{si:03d}", tx.UNKNOWN_CATEGORY, "desconhecida"
    eid = f"ct-snes-usa:sprite_{si:03d}"
    archive.add_entity(eid, name, category, conf, {"namespace": "ct-snes-usa", "rom_sha256": rom_sha})

    made = {}
    for num in numbers:
        chips, offs, n_units = sp.assembly_frame(rom, asm_ptrs, h, num)
        layers = []
        for k in range(n_units * 4):
            v = chips[k]
            src = v & 0x7FF
            if src >= len(tiles) or not any(tiles[src]):
                continue
            lx, ly = sp.CHIP_LOCAL[k % 4]
            ox, oy = offs[k // 4]
            layers.append({"image": archive.add_image(chip_image(tiles[src], palette)), "x": ox + lx,
                           "y": oy + ly, "z": n_units * 4 - k, "name": f"chip_{k:02d}_tile_{src:04d}",
                           "flip_h": bool(v & 0x4000), "flip_v": bool(v & 0x8000)})
        if not layers:
            continue
        rgba, origin = compose(archive, layers)
        fid = f"{eid}:q{num:03d}"
        archive.add_frame(fid, eid, num, archive.add_image(_indexed(rgba, palette)), (-origin[0], -origin[1]),
                          (0, 0), layers, {"namespace": "ct-snes-usa", "rom_sha256": rom_sha,
                                           "sprite": si, "assembly": h["assembly"], "frame": num,
                                           "palette": h["palette"]})
        archive.frames[fid]["origin"] = list(origin)
        made[num] = fid

    for action, steps in anims.items():
        label, activity = ACTIONS.get(action, (f"acao_{action}", tx.UNKNOWN_ACTIVITY))
        for facing, orient in enumerate(FACING):
            seq = [{"frame": made[row[facing]], "duration_ms": round(delay * 1000 / 60)}
                   for row, delay in steps if row[facing] in made]
            if seq:
                archive.add_animation(f"{eid}:{label}_{orient}", eid, f"{label}_{orient}", seq, activity,
                                      "confirmada" if action in ACTIONS else "desconhecida", orient)
    return len(made)


def _indexed(rgba, palette):
    """Volta o quadro composto a PNG indexado com a paleta original (0 = transparente)."""
    lookup = {}
    for i, c in enumerate(palette[1:], 1):
        lookup.setdefault(tuple(c), i)
    raw = rgba.tobytes()
    idx = bytes(lookup.get(tuple(raw[i:i + 3]), 0) if raw[i + 3] else 0 for i in range(0, len(raw), 4))
    im = Image.frombytes("P", rgba.size, idx)
    im.putpalette([v for c in palette for v in c])
    im.info["transparency"] = 0
    return im
