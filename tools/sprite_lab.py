#!/usr/bin/env python3
"""The Rainbow Shell, Laboratório de sprites: troque um sprite oficial do banco do jogo por um sprite seu.

    python3 -I tools/sprite_lab.py servir  --dados DADOS [--mods DADOS/mods] [--porta 8765]
    python3 -I tools/sprite_lab.py folhas  --dados DADOS
    python3 -I tools/sprite_lab.py usar    --dados DADOS --folha crono --png MEU.png [--regiao X Y L A] [--modo caber|esticar|exato]
    python3 -I tools/sprite_lab.py trocas  --dados DADOS
    python3 -I tools/sprite_lab.py desfazer --dados DADOS --id ID

Fluxo da tela (servir abre http://127.0.0.1:PORTA/ no seu computador, nada sai dele):
  1. escolha uma imagem oficial do banco (as folhas que o importador extraiu da SUA ROM para a pasta de dados);
  2. arraste sobre a folha a região que será trocada (blocos de 8x8; sem arrastar = a folha toda);
  3. envie o seu sprite (PNG com ou sem transparência): a prévia mostra antes/depois já com as cores ajustadas;
  4. clique em "Usar novo sprite": a troca é registrada (DADOS/sprites_lab/trocas.json) e o mod "meus_sprites" é
     regravado em DADOS/mods/meus_sprites. Ligue o mod (opção "Ligado") na aba Mods; desligado, o jogo fica como estava.

O sprite enviado é convertido para a paleta da folha (16 cores, a cor 0 é transparente): pixels com menos de 50% de
opacidade viram transparentes e os demais vão para a cor mais próxima da paleta oficial. A arte enviada fica só na
pasta de dados do jogador; nada do jogo vai para o repositório. Usa o mesmo formato de mod de tools/ctsprites.py.
Só biblioteca padrão do Python (sem Pillow). Códigos de saída: 0 ok; 1 erro; 5 uso errado ou recusado.
"""
import argparse
import base64
import hashlib
import importlib.util
import io
import json
import os
import re
import secrets
import struct
import sys
import threading
import time
import zlib
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlparse

AQUI = os.path.dirname(os.path.abspath(__file__))
_spec = importlib.util.spec_from_file_location('ctsprites_lab_base', os.path.join(AQUI, 'ctsprites.py'))
cs = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(cs)

MOD_ID = 'meus_sprites'
MAX_BYTES = 8 * 1024 * 1024
MAX_PIXELS = 4096 * 4096
MODOS = ('caber', 'esticar', 'exato')


class Recusa(ValueError):
    """Erro de uso: a mensagem é mostrada ao jogador como está."""


# ---- pastas e registro --------------------------------------------------------------------------------------------

def pasta_lab(dados):
    return os.path.join(dados, 'sprites_lab')


def pasta_mod(dados, mods=None):
    return os.path.join(mods or os.path.join(dados, 'mods'), MOD_ID)


def nomes_folhas(dados):
    d = os.path.join(dados, 'sprites', 'folhas')
    if not os.path.isdir(d):
        raise Recusa('faltam os sprites extraídos (%s): importe a ROM antes.' % d)
    return sorted(f[:-4] for f in os.listdir(d) if f.endswith('.png'))


def carrega_folha(dados, nome):
    if nome not in nomes_folhas(dados):
        raise Recusa('a folha "%s" não existe no banco do jogo.' % nome)
    return cs.png_le(os.path.join(dados, 'sprites', 'folhas', nome + '.png'))


def le_registro(dados):
    p = os.path.join(pasta_lab(dados), 'trocas.json')
    if not os.path.isfile(p):
        return {'versao': 1, 'trocas': []}
    with open(p, encoding='utf-8') as fh:
        r = json.load(fh)
    if r.get('versao') != 1 or not isinstance(r.get('trocas'), list):
        raise Recusa('trocas.json inválido: %s' % p)
    return r


def grava_registro(dados, reg):
    os.makedirs(pasta_lab(dados), exist_ok=True)
    p = os.path.join(pasta_lab(dados), 'trocas.json')
    with open(p + '.novo', 'w', encoding='utf-8', newline='\n') as fh:
        json.dump(reg, fh, ensure_ascii=False, indent=1)
        fh.write('\n')
    os.replace(p + '.novo', p)


# ---- conversão ----------------------------------------------------------------------------------------------------

def _paeth(a, b, c):
    pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
    return a if pa <= pb and pa <= pc else b if pb <= pc else c


def decodifica_png(d):
    """PNG qualquer sem entrelaçamento (cinza, RGB, paleta, com alfa; 1 a 16 bits) -> (l, a, RGBA bytes)."""
    if d[:8] != b'\x89PNG\r\n\x1a\n':
        raise Recusa('envie um arquivo PNG.')
    p, idat, pal, trns, ihdr = 8, [], [], b'', None
    while p + 8 <= len(d):
        ln, = struct.unpack_from('>I', d, p)
        tipo, corpo = d[p + 4:p + 8], d[p + 8:p + 8 + ln]
        p += 12 + ln
        if tipo == b'IHDR':
            ihdr = struct.unpack('>IIBBBBB', corpo)
        elif tipo == b'PLTE':
            pal = [tuple(corpo[i:i + 3]) for i in range(0, len(corpo) - 2, 3)]
        elif tipo == b'tRNS':
            trns = corpo
        elif tipo == b'IDAT':
            idat.append(corpo)
        elif tipo == b'IEND':
            break
    if ihdr is None or not idat:
        raise Recusa('não consegui ler a imagem: PNG incompleto.')
    w, h, prof, cor, _, _, entrel = ihdr
    if w < 1 or h < 1 or w * h > MAX_PIXELS:
        raise Recusa('imagem grande demais (máximo 4096x4096).')
    if entrel:
        raise Recusa('PNG entrelaçado: salve de novo sem entrelaçamento.')
    canais = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}.get(cor)
    if canais is None or prof not in (1, 2, 4, 8, 16) or (cor == 3 and (prof == 16 or not pal)):
        raise Recusa('tipo de PNG não suportado.')
    try:
        raw = zlib.decompress(b''.join(idat))
    except zlib.error:
        raise Recusa('não consegui ler a imagem: dados corrompidos.')
    bits = canais * prof
    bpl, bpp = (w * bits + 7) // 8, max(1, bits // 8)
    if len(raw) < (bpl + 1) * h:
        raise Recusa('não consegui ler a imagem: dados incompletos.')
    linhas, ant, q = [], bytearray(bpl), 0
    for _ in range(h):
        f, lin = raw[q], bytearray(raw[q + 1:q + 1 + bpl])
        q += 1 + bpl
        if f > 4:
            raise Recusa('não consegui ler a imagem: filtro inválido.')
        for i in range(bpl):
            a = lin[i - bpp] if i >= bpp else 0
            b = ant[i]
            c = ant[i - bpp] if i >= bpp else 0
            if f == 1: lin[i] = (lin[i] + a) & 255
            elif f == 2: lin[i] = (lin[i] + b) & 255
            elif f == 3: lin[i] = (lin[i] + ((a + b) >> 1)) & 255
            elif f == 4: lin[i] = (lin[i] + _paeth(a, b, c)) & 255
        linhas.append(lin)
        ant = lin
    out = bytearray()
    chave = None
    if cor == 0 and len(trns) >= 2:
        chave = (struct.unpack('>H', trns[:2])[0],)
    elif cor == 2 and len(trns) >= 6:
        chave = struct.unpack('>HHH', trns[:6])
    mx = (1 << prof) - 1
    for lin in linhas:
        for x in range(w):
            if prof == 8:
                v = tuple(lin[x * canais:(x + 1) * canais])
            elif prof == 16:
                v = tuple((lin[(x * canais + k) * 2] << 8) | lin[(x * canais + k) * 2 + 1] for k in range(canais))
            else:
                bit = x * prof
                v = ((lin[bit >> 3] >> (8 - prof - (bit & 7))) & mx,)
            if cor == 3:
                r, g, b = pal[v[0]] if v[0] < len(pal) else (0, 0, 0)
                al = trns[v[0]] if v[0] < len(trns) else 255
            else:
                esc = 255 // mx if prof < 8 else 1
                n8 = [(c * esc if prof < 8 else (c >> 8 if prof == 16 else c)) for c in v]
                if cor in (0, 4):
                    r = g = b = n8[0]
                    al = n8[1] if cor == 4 else 255
                else:
                    r, g, b = n8[:3]
                    al = n8[3] if cor == 6 else 255
                if chave is not None and tuple(v[:len(chave)]) == chave:
                    al = 0
            out += bytes((r, g, b, al))
    return w, h, bytes(out)


def codifica_png_rgba(w, h, rgba):
    linhas = b''.join(b'\0' + rgba[y * w * 4:(y + 1) * w * 4] for y in range(h))
    return (b'\x89PNG\r\n\x1a\n' + cs._chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0))
            + cs._chunk(b'IDAT', zlib.compress(linhas, 6)) + cs._chunk(b'IEND', b''))


def abre_envio(dados_png):
    if len(dados_png) > MAX_BYTES:
        raise Recusa('o arquivo passa de 8 MiB.')
    return decodifica_png(dados_png)


def regiao_valida(regiao, w, h):
    if regiao is None:
        return (0, 0, w, h)
    x, y, rw, rh = [int(v) for v in regiao]
    if x % 8 or y % 8 or rw % 8 or rh % 8:
        raise Recusa('a região deve estar alinhada a blocos de 8x8 pixels.')
    if rw < 8 or rh < 8 or x < 0 or y < 0 or x + rw > w or y + rh > h:
        raise Recusa('a região sai da folha (%dx%d).' % (w, h))
    return (x, y, rw, rh)


def _redimensiona(im, nw, nh, suave):
    """Vizinho mais próximo; ao reduzir (suave), média da caixa com alfa ponderado."""
    w, h, px = im
    out = bytearray()
    for y in range(nh):
        y0, y1 = y * h // nh, max(y * h // nh + 1, (y + 1) * h // nh)
        for x in range(nw):
            x0, x1 = x * w // nw, max(x * w // nw + 1, (x + 1) * w // nw)
            if not suave:
                i = ((y0 + y1 - 1) // 2 * w + (x0 + x1 - 1) // 2) * 4
                out += px[i:i + 4]
                continue
            sr = sg = sb = sa = n = 0
            for yy in range(y0, y1):
                for xx in range(x0, x1):
                    i = (yy * w + xx) * 4
                    a = px[i + 3]
                    sr += px[i] * a; sg += px[i + 1] * a; sb += px[i + 2] * a; sa += a; n += 1
            out += bytes((sr // sa, sg // sa, sb // sa, sa // n)) if sa else b'\0\0\0\0'
    return (nw, nh, bytes(out))


def ajusta(im, rw, rh, modo):
    """A imagem do jogador no tamanho exato da região: (rw, rh, RGBA)."""
    if modo not in MODOS:
        raise Recusa('modo inválido: use %s.' % ', '.join(MODOS))
    w, h, _ = im
    if (w, h) == (rw, rh):
        return im
    if modo == 'exato':
        raise Recusa('a imagem tem %dx%d e a região %dx%d (modo exato não redimensiona).' % (w, h, rw, rh))
    if modo == 'esticar':
        return _redimensiona(im, rw, rh, rw < w or rh < h)
    k = min(rw / w, rh / h)
    nw, nh = max(1, round(w * k)), max(1, round(h * k))
    _, _, pq = _redimensiona(im, nw, nh, k < 1)
    ox, oy = (rw - nw) // 2, (rh - nh) // 2
    tela = bytearray(rw * rh * 4)
    for y in range(nh):
        tela[((oy + y) * rw + ox) * 4:((oy + y) * rw + ox + nw) * 4] = pq[y * nw * 4:(y + 1) * nw * 4]
    return (rw, rh, bytes(tela))


def quantiza(im, pal):
    """(índices, cores aproximadas, erro médio) com a paleta da folha: 0 = transparente, 1..12 = cores do jogo."""
    cores = [(i, tuple(pal[i])) for i in range(1, 13) if i < len(pal)]
    cache, out, aprox, soma, n = {}, bytearray(), set(), 0, 0
    px = im[2]
    for o in range(0, len(px), 4):
        r, g, b, a = px[o:o + 4]
        if a < 128:
            out.append(0)
            continue
        k = (r, g, b)
        if k not in cache:
            melhor = min(cores, key=lambda ic: (ic[1][0] - r) ** 2 + (ic[1][1] - g) ** 2 + (ic[1][2] - b) ** 2)
            cache[k] = (melhor[0], ((melhor[1][0] - r) ** 2 + (melhor[1][1] - g) ** 2 + (melhor[1][2] - b) ** 2) ** 0.5)
        i, e = cache[k]
        out.append(i)
        n += 1
        soma += e
        if e > 0:
            aprox.add(k)
    return bytes(out), len(aprox), (soma / n if n else 0.0)


def aplica(px, w, regiao, idx):
    x, y, rw, rh = regiao
    for j in range(rh):
        px[(y + j) * w + x:(y + j) * w + x + rw] = idx[j * rw:(j + 1) * rw]


def refaz_folha(dados, nome, trocas, w, h, px0, pal):
    """A folha depois de todas as trocas registradas dela, em ordem (índices)."""
    px = bytearray(px0)
    for t in trocas:
        if t['folha'] != nome:
            continue
        with open(os.path.join(pasta_lab(dados), 'enviados', t['sha256'] + '.png'), 'rb') as fh:
            im = abre_envio(fh.read())
        reg = tuple(t['regiao'])
        idx, _, _ = quantiza(ajusta(im, reg[2], reg[3], t['modo']), pal)
        aplica(px, w, reg, idx)
    return bytes(px)


def previa(dados, nome, dados_png, regiao=None, modo='caber'):
    """Calcula a prévia SEM gravar nada: (png antes, png depois, relatório)."""
    w, h, px0, pal = carrega_folha(dados, nome)
    reg = regiao_valida(regiao, w, h)
    im = ajusta(abre_envio(dados_png), reg[2], reg[3], modo)
    idx, n_aprox, erro = quantiza(im, pal)
    if not any(idx):
        raise Recusa('o sprite enviado ficou todo transparente.')
    atual = refaz_folha(dados, nome, le_registro(dados)['trocas'], w, h, px0, pal)
    depois = bytearray(atual)
    aplica(depois, w, reg, idx)
    rel = {'folha': nome, 'regiao': list(reg), 'modo': modo, 'tamanho_folha': [w, h],
           'pixels_novos': sum(1 for a, b in zip(atual, depois) if a != b),
           'cores_aproximadas': n_aprox, 'erro_medio_cor': round(erro, 1)}
    return rgba_png(w, h, atual, pal), rgba_png(w, h, bytes(depois), pal), rel


def rgba_png(w, h, px, pal):
    tab = [(0, 0, 0, 0)] + [tuple(pal[i]) + (255,) if i < len(pal) else (0, 0, 0, 255) for i in range(1, 16)]
    return codifica_png_rgba(w, h, b''.join(bytes(tab[v]) for v in px))


# ---- sprites do banco e animação ----------------------------------------------------------------------------------

_CACHE = {}


def _manifesto(dados):
    p = os.path.join(dados, 'sprites', 'manifesto.json')
    try:
        with open(p, encoding='utf-8') as fh:
            return json.load(fh)
    except (OSError, ValueError):
        raise Recusa('faltam os sprites extraídos (%s): importe a ROM antes.' % p)


def _conteiner(dados):
    k = ('ct', os.path.abspath(dados))
    if k not in _CACHE:
        dat = os.path.join(dados, 'ct_assets.dat')
        if not os.path.isfile(dat):
            raise Recusa('falta %s: importe a ROM antes.' % dat)
        _CACHE[k] = cs.Conteiner(dat)
    return _CACHE[k]


def lista_sprites(dados):
    """Os sprites do banco (um por personagem/figurante), com a folha, as animações e se a folha tem troca sua."""
    m = _manifesto(dados)
    trocadas = {t['folha'] for t in le_registro(dados)['trocas']}
    return [{'id': s['id'], 'nome': s['nome'], 'folha': s['folha'], 'quadros': s['quadros'],
             'animacoes': [len(a) for a in s['animacoes']], 'alterado': s['folha'] in trocadas}
            for s in m['sprites']]


NOMES_ANIM = {0: 'parado', 1: 'andando', 6: 'correndo'}
NOMES_ANIM_EN = {0: 'standing', 1: 'walking', 6: 'running'}
DIRS_EN = {'U': 'back (up)', 'D': 'front (down)', 'L': 'left', 'R': 'right'}
DIRS = {'U': 'costas (cima)', 'D': 'frente (baixo)', 'L': 'esquerda', 'R': 'direita'}


def compoe_quadro(blob, quadro, tiles):
    """Um quadro de montagem (CtComposeSprite do motor): (indices por pixel num dict, caixa) ou None.
    `tiles(k)` devolve os 64 índices do bloco k (da folha original ou da folha com as trocas)."""
    tam, nq = blob[0] & 3, blob[1]
    nt = blob[2] | (blob[3] << 8)
    units = (4, 8, 12, 24)[tam]
    if quadro >= nq:
        return None
    fsz = units * 10
    base = 4 + 48 + nt * 64 + quadro * fsz
    if len(blob) < base + fsz:
        return None
    fr = blob[base:base + fsz]
    offs = fr[units * 8:]
    out = {}
    for k in range(units * 4):
        chip = fr[k * 2] | (fr[k * 2 + 1] << 8)
        src = chip & 0x7FF
        if src >= nt:
            continue
        fx, fy = chip & 0x4000, chip & 0x8000
        lx, ly = (8 if k & 1 else 0), (8 if k & 2 else 0)
        u = k // 4
        ox = offs[u * 2] - 256 if offs[u * 2] > 127 else offs[u * 2]
        oy = offs[u * 2 + 1] - 256 if offs[u * 2 + 1] > 127 else offs[u * 2 + 1]
        t = tiles(src)
        for y in range(8):
            for x in range(8):
                v = t[(7 - y if fy else y) * 8 + (7 - x if fx else x)]
                if v:
                    out.setdefault((ox + lx + x, oy + ly + y), v)        # o primeiro bloco fica na frente
    return out


def animacao(dados, sid, anim, direcao, estado='atual'):
    """Os quadros de uma animação do sprite `sid`, cada um em PNG RGBA do mesmo tamanho, com a espera do jogo.
    estado: 'original' (folha como o jogo) ou 'atual' (com as suas trocas)."""
    if direcao not in DIRS or estado not in ('original', 'atual'):
        raise Recusa('pedido inválido.')
    m = _manifesto(dados)
    spr = next((s for s in m['sprites'] if s['id'] == sid), None)
    if spr is None:
        raise Recusa('sprite %s não existe.' % sid)
    if not 0 <= anim < len(spr['animacoes']) or not spr['animacoes'][anim]:
        raise Recusa('esse sprite não tem a animação %d.' % anim)
    blob = _conteiner(dados).blob(cs.T_SPRITE, sid)
    w, h, px0, pal = carrega_folha(dados, spr['folha'])
    px = px0 if estado == 'original' else refaz_folha(dados, spr['folha'], le_registro(dados)['trocas'], w, h, px0, pal)
    nt = blob[2] | (blob[3] << 8)
    blob_pal = [tuple(blob[4 + 3 * i:7 + 3 * i]) for i in range(16)]

    def tiles(k):
        bx, by = (k % 16) * 8, (k // 16) * 8
        if by + 8 > h:                                   # fora da folha: usa o bloco do próprio jogo
            return blob[52 + k * 64:52 + k * 64 + 64]
        return bytes(px[(by + y) * w + bx + x] for y in range(8) for x in range(8))
    passos = spr['animacoes'][anim]
    quadros, ids = [], {}
    for p in passos:
        q = p[direcao]
        if q not in ids:
            ids[q] = compoe_quadro(blob, q, tiles) or {}
        quadros.append((q, max(1, int(p['espera']))))
    xs = [x for f in ids.values() for (x, y) in f]
    ys = [y for f in ids.values() for (x, y) in f]
    if not xs:
        raise Recusa('essa animação não desenha nada.')
    x0, y0, x1, y1 = min(xs), min(ys), max(xs), max(ys)
    lw, lh = x1 - x0 + 1, y1 - y0 + 1
    cor = [(0, 0, 0, 0)] + [tuple(blob_pal[i]) + (255,) for i in range(1, 16)]
    imagens = {}
    for q, f in ids.items():
        rgba = bytearray(lw * lh * 4)
        for (x, y), v in f.items():
            o = ((y - y0) * lw + (x - x0)) * 4
            rgba[o:o + 4] = bytes(cor[v])
        imagens[q] = base64.b64encode(codifica_png_rgba(lw, lh, bytes(rgba))).decode()
    return {'sprite': sid, 'nome': spr['nome'], 'animacao': anim, 'direcao': direcao, 'estado': estado,
            'largura': lw, 'altura': lh, 'ancora': [-x0, -y0],
            'quadros': [{'quadro': q, 'espera': e, 'png': imagens[q]} for q, e in quadros],
            'ticks_por_segundo': 60}


def info_animacoes(dados, sid, idioma='pt'):
    m = _manifesto(dados)
    spr = next((s for s in m['sprites'] if s['id'] == sid), None)
    if spr is None:
        raise Recusa('sprite %s não existe.' % sid)
    return [{'indice': i, 'nome': (NOMES_ANIM_EN if idioma == 'en' else NOMES_ANIM).get(i, ('movement %d' if idioma == 'en' else 'movimento %d') % i), 'passos': len(a)}
            for i, a in enumerate(spr['animacoes']) if a]


# ---- registrar e regravar o mod -----------------------------------------------------------------------------------

def regrava_mod(dados, mods=None):
    """Regrava o mod meus_sprites a partir do registro (idempotente). Devolve {folha: pixels trocados}."""
    reg = le_registro(dados)
    pasta = pasta_mod(dados, mods)
    dst = os.path.join(pasta, 'sprites', 'folhas')
    folhas = sorted({t['folha'] for t in reg['trocas']})
    antigos = set(os.listdir(dst)) if os.path.isdir(dst) else set()
    resumo = {}
    cinza = [(0, 0, 0)] + [(17 * i, 17 * i, 17 * i) for i in range(1, 16)] + [(255, 0, 255)]
    for nome in folhas:
        w, h, px0, pal = carrega_folha(dados, nome)
        px = refaz_folha(dados, nome, reg['trocas'], w, h, px0, pal)
        novo = bytes(b if b != a else cs.MANTER for a, b in zip(px0, px))
        os.makedirs(dst, exist_ok=True)
        cs.png_escreve(os.path.join(dst, nome + '.png'), w, h, novo, cinza, transparentes=(0, cs.MANTER))
        antigos.discard(nome + '.png')
        resumo[nome] = sum(1 for v in novo if v != cs.MANTER)
    for velho in antigos:                                   # uma troca desfeita some do mod
        if velho.endswith('.png'):
            os.remove(os.path.join(dst, velho))
    if not folhas:
        if os.path.isdir(pasta):
            for raiz, _, arqs in os.walk(pasta, topdown=False):
                for a in arqs:
                    os.remove(os.path.join(raiz, a))
                os.rmdir(raiz)
        return resumo
    with open(os.path.join(pasta, 'mod.json'), 'w', encoding='utf-8', newline='\n') as fh:
        json.dump({'id': MOD_ID, 'name': 'Meus sprites',
                   'description': 'Sprites trocados no Laboratório de sprites (%d troca(s)).' % len(reg['trocas']),
                   'options': [{'id': 'original', 'name': 'Original', 'patches': []},
                               {'id': 'ligado', 'name': 'Ligado', 'patches': [], 'sprites': 'sprites'}]},
                  fh, ensure_ascii=False, indent=1)
        fh.write('\n')
    return resumo


def usar(dados, nome, dados_png, regiao=None, modo='caber', mods=None):
    """Clique em "Usar novo sprite": registra a troca e regrava o mod. Devolve o registro da troca."""
    antes, depois, rel = previa(dados, nome, dados_png, regiao, modo)
    if rel['pixels_novos'] == 0:
        raise Recusa('nada mudaria: o sprite enviado já é igual ao que está na região.')
    sha = hashlib.sha256(dados_png).hexdigest()
    os.makedirs(os.path.join(pasta_lab(dados), 'enviados'), exist_ok=True)
    arq = os.path.join(pasta_lab(dados), 'enviados', sha + '.png')
    if not os.path.isfile(arq):
        with open(arq, 'wb') as fh:
            fh.write(dados_png)
    reg = le_registro(dados)
    troca = {'id': secrets.token_hex(4), 'folha': nome, 'regiao': rel['regiao'], 'modo': modo, 'sha256': sha,
             'criado': time.strftime('%Y-%m-%dT%H:%M:%S'), 'pixels_novos': rel['pixels_novos']}
    reg['trocas'].append(troca)
    grava_registro(dados, reg)
    try:
        regrava_mod(dados, mods)
    except Exception:
        reg['trocas'].pop()                                  # não deixa registro sem mod
        grava_registro(dados, reg)
        raise
    return troca


def desfazer(dados, tid, mods=None):
    reg = le_registro(dados)
    restantes = [t for t in reg['trocas'] if t['id'] != tid]
    if len(restantes) == len(reg['trocas']):
        raise Recusa('não existe a troca %s.' % tid)
    reg['trocas'] = restantes
    grava_registro(dados, reg)
    regrava_mod(dados, mods)


# ---- a tela (servidor local) --------------------------------------------------------------------------------------

PAGINA = r'''<!doctype html><html lang="pt-BR"><meta charset="utf-8"><title>Laboratório de sprites</title>
<style>body{font:15px system-ui;background:#17202e;color:#e8eef7;margin:0;padding:16px}
h1{font-size:20px;margin:0 0 12px}.linha{display:flex;gap:16px;flex-wrap:wrap}
.painel{background:#222f43;border-radius:8px;padding:12px}select,input,button{font:inherit;margin:2px}
button{background:#3f7bd0;color:#fff;border:0;border-radius:6px;padding:6px 12px;cursor:pointer}
button:disabled{background:#566}canvas,img{image-rendering:pixelated;background:repeating-conic-gradient(#2c3a52 0 25%,#34445f 0 50%) 0 0/16px 16px}
#msg{margin:8px 0;min-height:22px}.erro{color:#ff9a9a}.ok{color:#9affb0}td{padding:2px 8px}</style>
<h1>Laboratório de sprites</h1>
<div class="linha"><div class="painel"><b>1. Imagem oficial do banco</b><br>
<select id="folha"></select> <span id="dim"></span><br>
<div style="position:relative;display:block;margin-top:6px;max-height:480px;overflow:auto"><canvas id="tela"></canvas></div><br>
<small>Arraste sobre a folha para escolher a região (blocos de 8x8). Sem arrastar = folha toda.</small><br>
Região: <span id="regiao">folha toda</span> <button id="limpar">Folha toda</button></div>
<div class="painel"><b>2. Seu sprite</b><br><input type="file" id="arq" accept="image/png"><br>
Ajuste: <select id="modo"><option value="caber">caber (mantém proporção)</option><option value="esticar">esticar</option>
<option value="exato">exato (só o mesmo tamanho)</option></select><br>
<b>3. Prévia</b><br><small>antes</small><br><img id="antes"><br><small>depois</small><br><img id="depois"><div id="rel"></div>
<button id="usar" disabled>Usar novo sprite</button></div>
<div class="painel"><b>Trocas registradas</b> (valem quando o mod "Meus sprites" estiver ligado)<table id="lista"></table></div></div>
<div class="painel" style="margin-top:16px"><b>Ver a animação</b> — marque vários sprites do banco; cada um mostra
<i>original</i> e <i>com suas trocas</i> lado a lado, com a ordem dos quadros e as esperas do jogo (60 por segundo).<br>
<input id="filtro" placeholder="filtrar por nome (crono, marle, spr_020...)"> <label><input type="checkbox" id="soalt"> só os alterados</label>
<label>velocidade <input type="range" id="vel" min="25" max="200" value="100"></label> <button id="pausa">Pausar</button>
<div id="banco" style="max-height:150px;overflow:auto;margin:6px 0"></div>
<div id="cartoes" class="linha"></div></div>
<div id="msg"></div><button id="fechar">Fechar laboratório</button>
<script>
const TOKEN="__TOKEN__",$=id=>document.getElementById(id);let reg=null,dim=[0,0],env=null,ES=4,ini=null;
async function api(u,o={}){o.headers=Object.assign({"X-Token":TOKEN},o.headers||{});const r=await fetch(u,o);return r}
function msg(t,c){$("msg").textContent=t;$("msg").className=c||""}
async function folhas(){const j=await (await api("/api/folhas")).json();const s=$("folha");s.innerHTML="";
 j.folhas.forEach(f=>{const o=document.createElement("option");o.value=f.nome;o.textContent=f.nome+(f.trocas?" ("+f.trocas+" troca"+(f.trocas>1?"s":"")+")":"");s.appendChild(o)});
 if(j.folhas.length)carrega()}
async function carrega(){const n=$("folha").value;const b=await (await api("/folha/"+n+".png")).blob();const im=await createImageBitmap(b);
 dim=[im.width,im.height];$("dim").textContent=im.width+"x"+im.height;const c=$("tela");c.width=im.width*ES;c.height=im.height*ES;desenha(im);window._im=im;reg=null;texto();prev()}
function desenha(im){const c=$("tela"),x=c.getContext("2d");x.imageSmoothingEnabled=false;x.clearRect(0,0,c.width,c.height);x.drawImage(im,0,0,c.width,c.height);
 x.strokeStyle="rgba(255,255,255,.12)";for(let i=0;i<=dim[0];i+=8){x.beginPath();x.moveTo(i*ES,0);x.lineTo(i*ES,c.height);x.stroke()}
 for(let j=0;j<=dim[1];j+=8){x.beginPath();x.moveTo(0,j*ES);x.lineTo(c.width,j*ES);x.stroke()}
 if(reg){x.strokeStyle="#ffcf70";x.lineWidth=2;x.strokeRect(reg[0]*ES,reg[1]*ES,reg[2]*ES,reg[3]*ES);x.lineWidth=1}}
function texto(){$("regiao").textContent=reg?reg.join(", ")+" (x, y, larg., alt.)":"folha toda"}
function pos(e){const r=$("tela").getBoundingClientRect();return[Math.floor((e.clientX-r.left)/ES/8)*8,Math.floor((e.clientY-r.top)/ES/8)*8]}
$("tela").onmousedown=e=>{ini=pos(e)};
$("tela").onmousemove=e=>{if(!ini)return;const p=pos(e);const x=Math.min(ini[0],p[0]),y=Math.min(ini[1],p[1]);
 reg=[x,y,Math.abs(p[0]-ini[0])+8,Math.abs(p[1]-ini[1])+8];desenha(window._im);texto()};
window.onmouseup=()=>{if(ini){ini=null;prev()}};
$("limpar").onclick=()=>{reg=null;desenha(window._im);texto();prev()};
$("folha").onchange=carrega;$("modo").onchange=prev;$("arq").onchange=async()=>{env=$("arq").files[0]?await $("arq").files[0].arrayBuffer():null;prev()};
function q(){return "?folha="+encodeURIComponent($("folha").value)+"&modo="+$("modo").value+(reg?"&regiao="+reg.join(","):"")}
async function prev(){$("usar").disabled=true;$("antes").src="";$("depois").src="";$("rel").textContent="";if(!env){return}
 const r=await api("/api/previa"+q(),{method:"POST",body:env});const j=await r.json();
 if(!r.ok){msg(j.erro,"erro");return}msg("");$("antes").src="data:image/png;base64,"+j.antes;$("depois").src="data:image/png;base64,"+j.depois;
 $("antes").style.width=$("depois").style.width=dim[0]*3+"px";
 $("rel").textContent=j.relatorio.pixels_novos+" pixels mudam; "+j.relatorio.cores_aproximadas+" cor(es) ajustada(s) à paleta (erro médio "+j.relatorio.erro_medio_cor+").";$("usar").disabled=false}
$("usar").onclick=async()=>{$("usar").disabled=true;const r=await api("/api/usar"+q(),{method:"POST",body:env});const j=await r.json();
 if(!r.ok){msg(j.erro,"erro");$("usar").disabled=false;return}SEL.forEach(st=>st.sa.onchange());banco();msg("Troca registrada. Ligue o mod \"Meus sprites\" (opção Ligado) na aba Mods para ver no jogo.","ok");lista();carrega()};
async function lista(){const j=await (await api("/api/trocas")).json();const t=$("lista");t.innerHTML="";
 j.trocas.forEach(x=>{const tr=document.createElement("tr");tr.innerHTML="<td>"+x.folha+"</td><td>"+x.regiao.join(",")+"</td><td>"+x.pixels_novos+" px</td><td>"+x.criado.replace("T"," ")+"</td>";
 const td=document.createElement("td"),b=document.createElement("button");b.textContent="Desfazer";b.onclick=async()=>{await api("/api/desfazer?id="+x.id,{method:"POST"});lista();folhas();SEL.forEach(st=>st.sa.onchange());banco()};td.appendChild(b);tr.appendChild(td);t.appendChild(tr)})}
$("fechar").onclick=async()=>{await api("/api/fechar",{method:"POST",body:""});document.body.innerHTML="<p>Laboratório fechado. Pode fechar esta aba.</p>"};

let SPR=[],SEL=new Map(),PAUSA=false,VEL=1;
async function banco(){const j=await (await api("/api/sprites")).json();SPR=j.sprites;DIRN=j.direcoes;pintaBanco()}
let DIRN={};
function pintaBanco(){const f=$("filtro").value.toLowerCase(),so=$("soalt").checked,b=$("banco");b.innerHTML="";
 SPR.filter(s=>(!f||s.nome.includes(f)||s.folha.includes(f))&&(!so||s.alterado)).slice(0,300).forEach(s=>{
  const l=document.createElement("label");l.style.cssText="display:inline-block;width:170px";const c=document.createElement("input");c.type="checkbox";c.checked=SEL.has(s.id);
  c.onchange=()=>{c.checked?abreCartao(s):fechaCartao(s.id)};l.appendChild(c);l.append(" "+s.nome+(s.alterado?" ✎":""));b.appendChild(l)})}
$("filtro").oninput=pintaBanco;$("soalt").onchange=pintaBanco;$("vel").oninput=()=>{VEL=$("vel").value/100};
$("pausa").onclick=()=>{PAUSA=!PAUSA;$("pausa").textContent=PAUSA?"Continuar":"Pausar"};
async function abreCartao(s){const j=await (await api("/api/animacoes?sprite="+s.id)).json();
 const el=document.createElement("div");el.className="painel";el.style.minWidth="260px";
 el.innerHTML="<b>"+s.nome+"</b> <small>("+s.folha+")</small><br>";
 const sa=document.createElement("select");j.animacoes.forEach(a=>{const o=document.createElement("option");o.value=a.indice;o.textContent=a.nome+" ("+a.passos+" quadros)";sa.appendChild(o)});
 if(j.animacoes.some(a=>a.indice==1))sa.value=1;
 const sd=document.createElement("select");Object.entries(DIRN).forEach(([k,v])=>{const o=document.createElement("option");o.value=k;o.textContent=v;sd.appendChild(o)});sd.value="D";
 const cv=document.createElement("div");cv.style.cssText="display:flex;gap:8px;margin-top:6px";
 const mk=t=>{const w=document.createElement("div");w.innerHTML="<small>"+t+"</small><br>";const c=document.createElement("canvas");w.appendChild(c);cv.appendChild(w);return c};
 const co=mk("original"),ca=mk("com suas trocas");const info=document.createElement("div");info.style.fontSize="12px";
 el.append(sa,sd,cv,info);$("cartoes").appendChild(el);
 const st={id:s.id,el,co,ca,info,sa,sd,o:null,a:null,t:0,i:0};SEL.set(s.id,st);
 const carrega=async()=>{const q="/api/animacao?sprite="+s.id+"&anim="+sa.value+"&dir="+sd.value;
  const [o,a]=await Promise.all(["original","atual"].map(async e=>{const r=await api(q+"&estado="+e);const j=await r.json();if(!r.ok){info.textContent=j.erro;return null}
   j.imgs=await Promise.all(j.quadros.map(async f=>{const im=new Image();im.src="data:image/png;base64,"+f.png;await im.decode();return im}));return j}));
  st.o=o;st.a=a;st.t=0;st.i=0;info.textContent=o?"quadros "+o.quadros.map(f=>f.quadro+"×"+f.espera).join(" → "):""};
 sa.onchange=sd.onchange=carrega;await carrega()}
function fechaCartao(id){const s=SEL.get(id);if(s){s.el.remove();SEL.delete(id)}}
let ult=performance.now();
function tick(agora){const dt=(agora-ult)/1000;ult=agora;if(!PAUSA)SEL.forEach(st=>{
 [["o",st.co],["a",st.ca]].forEach(([k,c])=>{const j=st[k];if(!j)return;const Z=4;if(c.width!=j.largura*Z){c.width=j.largura*Z;c.height=j.altura*Z}
  const x=c.getContext("2d");x.imageSmoothingEnabled=false;x.clearRect(0,0,c.width,c.height);x.drawImage(j.imgs[st.i%j.imgs.length],0,0,c.width,c.height)});
 const j=st.a||st.o;if(j){st.t+=dt*60*VEL;let e=j.quadros[st.i%j.quadros.length].espera;while(st.t>=e){st.t-=e;st.i=(st.i+1)%j.quadros.length;e=j.quadros[st.i].espera}}});
 requestAnimationFrame(tick)}
requestAnimationFrame(tick);
folhas();lista();banco();
</script></html>'''


# ---- English page (servir --idioma en): the launcher passes its interface language -------------------------------
PAGINA_EN = [
    ('lang="pt-BR"',
     'lang="en"'),
    ('Laboratório de sprites',
     'Sprite lab'),
    ('1. Imagem oficial do banco',
     '1. Official image from the bank'),
    ('Arraste sobre a folha para escolher a região (blocos de 8x8). Sem arrastar = folha toda.',
     'Drag over the sheet to choose the region (8x8 blocks). No drag = whole sheet.'),
    ('Região: ',
     'Region: '),
    ('>folha toda<',
     '>whole sheet<'),
    (':"folha toda"',
     ':"whole sheet"'),
    ('>Folha toda<',
     '>Whole sheet<'),
    ('2. Seu sprite',
     '2. Your sprite'),
    ('Ajuste: ',
     'Fit: '),
    ('caber (mantém proporção)',
     'fit (keeps proportions)'),
    ('>esticar<',
     '>stretch<'),
    ('exato (só o mesmo tamanho)',
     'exact (same size only)'),
    ('3. Prévia',
     '3. Preview'),
    ('>antes<',
     '>before<'),
    ('>depois<',
     '>after<'),
    ('Usar novo sprite',
     'Use new sprite'),
    ('Trocas registradas</b> (valem quando o mod "Meus sprites" estiver ligado)',
     'Saved replacements</b> (they apply while the "My sprites" mod is on)'),
    ('Ver a animação</b> — marque vários sprites do banco; cada um mostra',
     'See the animation</b> — tick several sprites from the bank; each one shows'),
    ('<i>original</i> e <i>com suas trocas</i> lado a lado, com a ordem dos quadros e as esperas do jogo (60 por segundo).',
     "<i>original</i> and <i>with your replacements</i> side by side, with the game's frame order and waits (60 per second)."),
    ('filtrar por nome (',
     'filter by name ('),
    ('só os alterados',
     'changed only'),
    ('<label>velocidade ',
     '<label>speed '),
    ('>Pausar<',
     '>Pause<'),
    ('PAUSA?"Continuar":"Pausar"',
     'PAUSA?"Resume":"Pause"'),
    ('Fechar laboratório',
     'Close lab'),
    ('" troca"+(f.trocas>1?"s":"")',
     '" replacement"+(f.trocas>1?"s":"")'),
    ('" (x, y, larg., alt.)"',
     '" (x, y, width, height)"'),
    (' pixels mudam; ',
     ' pixels change; '),
    (' cor(es) ajustada(s) à paleta (erro médio ',
     ' color(s) matched to the palette (average error '),
    ('Troca registrada. Ligue o mod \\"Meus sprites\\" (opção Ligado) na aba Mods para ver no jogo.',
     'Replacement saved. Turn on the \\"My sprites\\" mod in the Mods tab to see it in the game.'),
    ('"Desfazer"',
     '"Undo"'),
    ('Laboratório fechado. Pode fechar esta aba.',
     'Lab closed. You can close this tab.'),
    ('" quadros)"',
     '" frames)"'),
    ('mk("com suas trocas")',
     'mk("with your replacements")'),
    ('"quadros "+',
     '"frames "+'),
]
ERROS_EN = [
    ('faltam os sprites extraídos (%s): importe a ROM antes.',
     'the extracted sprites are missing (%s): import the ROM first.'),
    ('a folha "%s" não existe no banco do jogo.',
     'sheet "%s" is not in the game\'s bank.'),
    ('trocas.json inválido: %s',
     'invalid trocas.json: %s'),
    ('envie um arquivo PNG.',
     'send a PNG file.'),
    ('não consegui ler a imagem: PNG incompleto.',
     'could not read the image: incomplete PNG.'),
    ('imagem grande demais (máximo 4096x4096).',
     'image too large (maximum 4096x4096).'),
    ('PNG entrelaçado: salve de novo sem entrelaçamento.',
     'interlaced PNG: save it again without interlacing.'),
    ('tipo de PNG não suportado.',
     'unsupported PNG type.'),
    ('não consegui ler a imagem: dados corrompidos.',
     'could not read the image: corrupted data.'),
    ('não consegui ler a imagem: dados incompletos.',
     'could not read the image: incomplete data.'),
    ('não consegui ler a imagem: filtro inválido.',
     'could not read the image: invalid filter.'),
    ('o arquivo passa de 8 MiB.',
     'the file is over 8 MiB.'),
    ('a região deve estar alinhada a blocos de 8x8 pixels.',
     'the region must be aligned to 8x8 pixel blocks.'),
    ('a região sai da folha (%s).',
     'the region goes outside the sheet (%s).'),
    ('modo inválido: use %s.',
     'invalid mode: use %s.'),
    ('a imagem tem %s e a região %s (modo exato não redimensiona).',
     'the image is %s and the region %s (exact mode does not resize).'),
    ('o sprite enviado ficou todo transparente.',
     'the sprite you sent came out fully transparent.'),
    ('falta %s: importe a ROM antes.',
     '%s is missing: import the ROM first.'),
    ('sprite %s não existe.',
     'sprite %s does not exist.'),
    ('esse sprite não tem a animação %s.',
     'this sprite has no animation %s.'),
    ('essa animação não desenha nada.',
     'this animation draws nothing.'),
    ('nada mudaria: o sprite enviado já é igual ao que está na região.',
     'nothing would change: the sprite you sent already matches the region.'),
    ('não existe a troca %s.',
     'replacement %s does not exist.'),
    ('região inválida.',
     'invalid region.'),
    ('pedido inválido.',
     'invalid request.'),
    ('pedido inválido: %s',
     'invalid request: %s'),
    ('erro interno: %s',
     'internal error: %s'),
    ('não encontrado',
     'not found'),
    ('host não permitido',
     'host not allowed'),
    ('sessão inválida: abra a página de novo',
     'invalid session: open the page again'),
]


def pagina(idioma):
    p = PAGINA
    if idioma == 'en':
        for pt, en in PAGINA_EN:
            p = p.replace(pt, en)
    return p


def erro_en(texto):
    for pt, en in ERROS_EN:
        m = re.fullmatch(re.escape(pt).replace('%s', '(.*?)'), texto, re.S)
        if m:
            return en % m.groups() if m.groups() else en
    return texto



def faz_handler(dados, mods, token, porta, srv=None, idioma='pt'):
    hosts = {'127.0.0.1:%d' % porta, 'localhost:%d' % porta}

    class H(BaseHTTPRequestHandler):
        def log_message(self, *a):
            pass

        def _json(self, cod, obj):
            if idioma == 'en' and 'erro' in obj:
                obj = dict(obj, erro=erro_en(obj['erro']))
            b = json.dumps(obj, ensure_ascii=False).encode('utf-8')
            self.send_response(cod)
            self.send_header('Content-Type', 'application/json; charset=utf-8')
            self.send_header('Content-Length', str(len(b)))
            self.end_headers()
            self.wfile.write(b)

        def _ok(self):
            if self.headers.get('Host') not in hosts:
                self._json(403, {'erro': 'host não permitido'})
                return False
            return True

        def _auth(self):
            if self.headers.get('X-Token') != token:
                self._json(403, {'erro': 'sessão inválida: abra a página de novo'})
                return False
            return True

        def do_GET(self):
            if not self._ok():
                return
            u = urlparse(self.path)
            try:
                if u.path == '/':
                    b = pagina(idioma).replace('__TOKEN__', token).encode('utf-8')
                    self.send_response(200)
                    self.send_header('Content-Type', 'text/html; charset=utf-8')
                    self.send_header('Content-Length', str(len(b)))
                    self.end_headers()
                    self.wfile.write(b)
                    return
                if not self._auth():
                    return
                if u.path == '/api/folhas':
                    cont = {}
                    for t in le_registro(dados)['trocas']:
                        cont[t['folha']] = cont.get(t['folha'], 0) + 1
                    self._json(200, {'folhas': [{'nome': n, 'trocas': cont.get(n, 0)} for n in nomes_folhas(dados)]})
                elif u.path == '/api/trocas':
                    self._json(200, {'trocas': le_registro(dados)['trocas']})
                elif u.path == '/api/sprites':
                    self._json(200, {'sprites': lista_sprites(dados), 'direcoes': DIRS_EN if idioma == 'en' else DIRS})
                elif u.path == '/api/animacoes':
                    q = {k: v[0] for k, v in parse_qs(u.query).items()}
                    self._json(200, {'animacoes': info_animacoes(dados, int(q.get('sprite', '-1')), idioma)})
                elif u.path == '/api/animacao':
                    q = {k: v[0] for k, v in parse_qs(u.query).items()}
                    self._json(200, animacao(dados, int(q.get('sprite', '-1')), int(q.get('anim', '0')),
                                             q.get('dir', 'D'), q.get('estado', 'atual')))
                elif u.path.startswith('/folha/') and u.path.endswith('.png'):
                    n = u.path[7:-4]
                    w, h, px0, pal = carrega_folha(dados, n)
                    px = refaz_folha(dados, n, le_registro(dados)['trocas'], w, h, px0, pal)
                    b = rgba_png(w, h, px, pal)
                    self.send_response(200)
                    self.send_header('Content-Type', 'image/png')
                    self.send_header('Content-Length', str(len(b)))
                    self.end_headers()
                    self.wfile.write(b)
                else:
                    self._json(404, {'erro': 'não encontrado'})
            except Recusa as x:
                self._json(400, {'erro': str(x)})
            except Exception as x:
                self._json(500, {'erro': 'erro interno: %s' % x})

        def do_POST(self):
            if not self._ok() or not self._auth():
                return
            u = urlparse(self.path)
            q = {k: v[0] for k, v in parse_qs(u.query).items()}
            try:
                n = int(self.headers.get('Content-Length') or 0)
                if n > MAX_BYTES:
                    raise Recusa('o arquivo passa de 8 MiB.')
                corpo = self.rfile.read(n) if n else b''
                reg = [int(v) for v in q['regiao'].split(',')] if q.get('regiao') else None
                if reg is not None and len(reg) != 4:
                    raise Recusa('região inválida.')
                modo = q.get('modo', 'caber')
                if u.path == '/api/previa':
                    a, d, rel = previa(dados, q.get('folha', ''), corpo, reg, modo)
                    self._json(200, {'antes': base64.b64encode(a).decode(), 'depois': base64.b64encode(d).decode(), 'relatorio': rel})
                elif u.path == '/api/usar':
                    self._json(200, {'troca': usar(dados, q.get('folha', ''), corpo, reg, modo, mods)})
                elif u.path == '/api/fechar':
                    self._json(200, {'ok': True})
                    if srv is not None:
                        threading.Thread(target=srv.shutdown, daemon=True).start()
                elif u.path == '/api/desfazer':
                    desfazer(dados, q.get('id', ''), mods)
                    self._json(200, {'ok': True})
                else:
                    self._json(404, {'erro': 'não encontrado'})
            except Recusa as x:
                self._json(400, {'erro': str(x)})
            except ValueError as x:
                self._json(400, {'erro': 'pedido inválido: %s' % x})
            except Exception as x:
                self._json(500, {'erro': 'erro interno: %s' % x})
    return H


def servir(dados, mods, porta, abrir=False, idioma='pt'):
    nomes_folhas(dados)
    token = secrets.token_urlsafe(16)
    srv = None
    for p in range(porta, porta + 11):                     # a porta pedida; se ocupada, as 10 seguintes
        try:
            srv = ThreadingHTTPServer(('127.0.0.1', p), faz_handler(dados, mods, token, p, None, idioma))
            porta = p
            break
        except OSError:
            continue
    if srv is None:
        raise OSError('nenhuma porta livre entre %d e %d' % (porta, porta + 10))
    srv.RequestHandlerClass = faz_handler(dados, mods, token, porta, srv, idioma)
    url = 'http://127.0.0.1:%d/' % porta
    print('Laboratório de sprites em %s (Ctrl+C ou o botão Fechar para encerrar)' % url, flush=True)
    if abrir:
        import webbrowser
        threading.Timer(0.5, lambda: webbrowser.open(url)).start()
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        pass
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    sub = ap.add_subparsers(dest='cmd', required=True)
    for nome in ('servir', 'folhas', 'usar', 'trocas', 'desfazer'):
        s = sub.add_parser(nome)
        s.add_argument('--dados', required=True)
        s.add_argument('--mods')
        if nome == 'servir':
            s.add_argument('--porta', type=int, default=8765)
            s.add_argument('--abrir', action='store_true', help='abre o navegador na página')
            s.add_argument('--idioma', default='pt', choices=('pt', 'en'), help='idioma da página')
        if nome == 'usar':
            s.add_argument('--folha', required=True)
            s.add_argument('--png', required=True)
            s.add_argument('--regiao', type=int, nargs=4, metavar=('X', 'Y', 'L', 'A'))
            s.add_argument('--modo', default='caber', choices=MODOS)
        if nome == 'desfazer':
            s.add_argument('--id', required=True)
    a = ap.parse_args()
    try:
        if a.cmd == 'servir':
            return servir(a.dados, a.mods, a.porta, a.abrir, a.idioma)
        if a.cmd == 'folhas':
            print('\n'.join(nomes_folhas(a.dados)))
        elif a.cmd == 'usar':
            with open(a.png, 'rb') as fh:
                t = usar(a.dados, a.folha, fh.read(), a.regiao, a.modo, a.mods)
            print('troca %s registrada: %s %s, %d pixels novos. Ligue o mod "Meus sprites" na aba Mods.'
                  % (t['id'], t['folha'], t['regiao'], t['pixels_novos']))
        elif a.cmd == 'trocas':
            for t in le_registro(a.dados)['trocas']:
                print(t['id'], t['folha'], t['regiao'], t['modo'], t['pixels_novos'], t['criado'])
        else:
            desfazer(a.dados, a.id, a.mods)
            print('troca desfeita')
        return 0
    except Recusa as x:
        print('sprite-lab: RECUSADO: %s' % x, file=sys.stderr)
        return 5
    except (OSError, KeyError, ValueError) as x:
        print('sprite-lab: ERRO: %s' % x, file=sys.stderr)
        return 1


if __name__ == '__main__':
    sys.exit(main())
