#!/usr/bin/env python3
"""Compacta a arte e os sons dos mods que vão no pacote (docs/PACOTE_COMPACTO.md). Só lê as entradas; grava em pastas novas.

    python3 tools/compacta_pacote.py arte ENTRADA SAIDA      (ENTRADA = pasta com dobra_viva/ e sprites_hd/, a TRS_PRONTOS)
    python3 tools/compacta_pacote.py sons Vozes.trsmod SAIDA (SAIDA = pasta com os módulos, para tools/trsmod.py empacotar)

Arte: cada X.png vira X.webp (os textos continuam citando X.png; motor e launcher acham o .webp).
  - atlas das salas 3D (relevo_*) e folhas do portal e da viagem: WebP qualidade 95; o resto: WebP sem perdas.
  - imagem que daria um WebP de até 64 bytes (uma cor só) continua em PNG: o launcher recusa arquivo tão pequeno.
  - atlas com DENSIDADE texels ou mais por pixel do jogo: metade da largura e da altura, e as peças (.txt) apontam para
    o atlas menor. Metade de 9,6 são 4,8, o que uma tela 1080p mostra (1080 / 224 linhas).
Sons: golpes_novos/audio/*.wav vira .mp3 de 192 kbps, amostra por amostra; os que repetem (laço) ficam em WAV, sem emenda nova.
Precisa de Pillow e, para os sons, ffmpeg com libmp3lame.
"""
import io
import math
import os
import shutil
import subprocess
import sys
import wave
import zipfile
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor

QUALIDADE = 95
DENSIDADE = 9.6
MINIMO = 64            # o launcher recusa imagem de até 64 bytes (mods.gd): a que ficar assim vai em PNG


def pecas(linha):
    """Os 4 cantos (x d h u v) de uma linha `quadro`, e o que sobra (a luz)."""
    t = linha.split()[1:]
    return [[float(n) for n in t[i * 5:i * 5 + 5]] for i in range(4)], t[20:]


def densidade(txt):
    """Mediana, pelo comprimento, de texels por pixel do jogo nas bordas das peças."""
    r = []
    with open(txt, encoding="utf-8") as f:
        for l in f:
            if l.startswith("quadro "):
                c, _ = pecas(l)
                for a, b in ((0, 1), (1, 2)):
                    d = math.dist(c[a][:3], c[b][:3])
                    if d > .3:
                        r.append((math.dist(c[a][3:], c[b][3:]) / d, d))
    r.sort()
    meio, soma = sum(d for _, d in r) / 2, 0
    for v, d in r:
        soma += d
        if soma >= meio:
            return v
    return 0


def metade_txt(txt, saida):
    with open(txt, encoding="utf-8") as f, open(saida, "w", encoding="utf-8", newline="\n") as o:
        for l in f:
            if l.startswith("quadro "):
                t = l.split()
                for i in range(4):
                    for j in (4, 5):
                        t[i * 5 + j] = ("%.2f" % (float(t[i * 5 + j]) / 2)).rstrip("0").rstrip(".")
                l = " ".join(t) + "\n"
            o.write(l)


def plano(pasta, nome):
    """É a arte plana de uma sala (`area` no cenario.txt)? O motor só olha os pontos opacos dela (CtCenHdRowPixel).
    Nas outras imagens (o mapa-múndi guarda a altura no alfa) tudo fica igual, até as cores dos pontos transparentes."""
    c = os.path.join(pasta, "cenario.txt")
    if not os.path.isfile(c):
        return False
    with open(c, encoding="utf-8") as f:
        return any(l.startswith("area ") and nome in l.split() for l in f)


def arte1(a):
    ent, sai, rel = a
    from PIL import Image
    Image.MAX_IMAGE_PIXELS = None
    p, nome = os.path.join(ent, rel), os.path.basename(rel)
    im = Image.open(p).convert("RGBA")
    if im.getextrema()[3][0] == 255:
        im = im.convert("RGB")
    atlas, metade = nome.startswith("relevo_"), False
    if atlas and densidade(p[:-4] + ".txt") >= DENSIDADE:
        if im.width % 2 or im.height % 2:
            raise SystemExit("atlas de medida ímpar: " + rel)
        medida, metade = (im.width // 2, im.height // 2), True
        if im.mode == "RGB":
            im = im.resize(medida, Image.BOX)
        else:   # (o transparente não entra na média, e a borda continua dura: o motor só conhece 0 e 255)
            im = im.convert("RGBa").resize(medida, Image.BOX).convert("RGBA")
            im.putalpha(im.getchannel("A").point(lambda v: 255 if v >= 128 else 0))
        metade_txt(p[:-4] + ".txt", os.path.join(sai, rel)[:-4] + ".txt")
    plana = plano(os.path.dirname(p), nome)
    perde = atlas or nome.startswith(("portal_3d", "viagem_3d"))
    o = os.path.join(sai, rel)[:-4] + ".webp"
    if perde:
        im.save(o, "WEBP", quality=QUALIDADE, method=6, exact=True)
    else:
        im.save(o, "WEBP", lossless=True, quality=100, method=5, exact=not plana)
        a, b = Image.open(p).convert("RGBA"), Image.open(o).convert("RGBA")
        if plana:   # (as cores sob transparência total não contam)
            for x in (a, b):
                x.paste((0, 0, 0, 0), mask=x.getchannel("A").point(lambda v: 255 if v == 0 else 0))
        if a.tobytes() != b.tobytes():
            raise SystemExit("WebP sem perdas diferente do PNG: " + rel)
        if os.path.getsize(o) <= MINIMO:
            os.remove(o)
            o = os.path.join(sai, rel)
            shutil.copyfile(p, o)
    return rel, os.path.getsize(p), os.path.getsize(o), metade


def arte(ent, sai):
    if os.path.exists(sai):
        raise SystemExit("SAIDA já existe: " + sai)
    pngs = []
    for d, _, fs in os.walk(ent):
        rel = os.path.relpath(d, ent)
        os.makedirs(os.path.join(sai, rel), exist_ok=True)
        for f in fs:
            r = os.path.normpath(os.path.join(rel, f))
            if f.endswith(".png"):
                pngs.append(r)
            else:
                shutil.copyfile(os.path.join(ent, r), os.path.join(sai, r))
    pngs.sort(key=lambda r: -os.path.getsize(os.path.join(ent, r)))
    antes = depois = 0
    with ProcessPoolExecutor(min(4, os.cpu_count() or 1)) as ex:
        for rel, a, b, m in ex.map(arte1, [(ent, sai, r) for r in pngs]):
            antes, depois = antes + a, depois + b
            if os.path.basename(rel).startswith("relevo_"):
                print("%-52s %6.1f -> %5.1f MB%s" % (rel, a / 2**20, b / 2**20, "  (metade)" if m else ""))
    print("%d imagens: %.1f -> %.1f MB" % (len(pngs), antes / 2**20, depois / 2**20))


def sons(pacote, sai):
    if os.path.exists(sai):
        raise SystemExit("SAIDA já existe: " + sai)
    z = zipfile.ZipFile(pacote)
    base = "golpes_novos/audio/"
    lacos = set()
    for l in z.read(base + "mapa.txt").decode().splitlines()[1:]:
        t = l.split()
        if len(t) == 4:
            lacos.add(t[1] if t[0] == "M" else ("campo_" if t[0] == "F" else "batalha_") + t[1])
    fazer = []
    for n in z.namelist():
        if n.endswith("/") or n == "pacote.json":
            continue
        o = os.path.join(sai, n)
        os.makedirs(os.path.dirname(o), exist_ok=True)
        if n.startswith(base) and n.endswith(".wav") and n[len(base):-4] not in lacos:
            fazer.append((n, o[:-4] + ".mp3"))
        else:
            with open(o, "wb") as f:
                f.write(z.read(n))

    def um(a):
        n, o = a
        with wave.open(io.BytesIO(z.read(n))) as w:
            if (w.getframerate(), w.getsampwidth()) != (32040, 2):
                raise SystemExit("esperava 32040 Hz, 16 bits: " + n)
            ch, pcm = w.getnchannels(), w.readframes(w.getnframes())
        # (MP3 não tem 32040 Hz: as mesmas amostras levam a etiqueta 32000; o motor as toca a 32040)
        subprocess.run(["ffmpeg", "-v", "error", "-f", "s16le", "-ar", "32000", "-ac", str(ch), "-i", "pipe:0", "-map_metadata", "-1",
                        "-fflags", "+bitexact", "-c:a", "libmp3lame", "-b:a", "192k", "-write_xing", "1", o], input=pcm, check=True)
        return len(pcm), os.path.getsize(o)
    dados = z.namelist()
    with ThreadPoolExecutor(4) as ex:
        r = list(ex.map(um, fazer))
    print("%d sons em MP3: %.1f -> %.1f MB; %d com laço seguem em WAV" % (len(r), sum(a for a, _ in r) / 2**20, sum(b for _, b in r) / 2**20, sum(n.startswith(base) and n.endswith(".wav") for n in dados) - len(r)))


if __name__ == "__main__":
    if len(sys.argv) != 4 or sys.argv[1] not in ("arte", "sons"):
        raise SystemExit(__doc__)
    {"arte": arte, "sons": sons}[sys.argv[1]](sys.argv[2], sys.argv[3])
