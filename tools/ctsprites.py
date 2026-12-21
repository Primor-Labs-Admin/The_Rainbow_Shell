#!/usr/bin/env python3
"""The Rainbow Shell, D2: os sprites do jogo em PNG editável, extraídos do ct_assets.dat do PRÓPRIO usuário.

    python3 -I tools/ctsprites.py extrair  --dat DADOS/ct_assets.dat [--saida DADOS/sprites] [--refazer]
    python3 -I tools/ctsprites.py conferir --dat DADOS/ct_assets.dat [--pasta DADOS/sprites]
    python3 -I tools/ctsprites.py novo     --png ARTE.png --nome NOME --mod PASTA_DO_MOD
    python3 -I tools/ctsprites.py mod      --dados DADOS --folha crono --editado MEU.png --mod PASTA [--id ID --nome "Nome"]
    python3 -I tools/ctsprites.py recolorir --dados DADOS --folha crono --de 5 --para 9 --saida MEU.png
    python3 -I tools/ctsprites.py ampliar  --png FOLHA.png --fator 2|4 --saida GRANDE.png [--metodo scale2x|vizinho]

extrair: grava SAIDA/folhas/<nome>.png (PNG indexado de 8 bits, 16 cores, 16 blocos de 8x8 por linha), SAIDA/indice.txt
(o que o motor lê) e SAIDA/manifesto.json (nome estável, tamanho, paleta, quadros de animação, sha256 de cada PNG).
Se a pasta já tem tudo conferido com o mesmo ct_assets.dat, não refaz nada (código 0, "já presentes").
conferir: os PNG da pasta batem com o manifesto e, decodificados, dão os MESMOS bytes do contêiner (ida e volta).
mod: compara a folha que você editou (PNG do mesmo tamanho, cores da mesma paleta) com a extraída e grava no mod SÓ os
pixels que mudaram (o resto = índice 16, "não muda"); cria o mod.json (opções Original e Ligado) se faltar. Docs:
docs/SPRITES_MOD.md. recolorir: troca um índice de cor por outro numa folha (para testar sem editor de imagem).
ampliar: amplia uma folha 2x ou 4x por blocos 8x8 (Scale2x/EPX, sem cores novas) para estudo de arte em alta definição;
o jogo AINDA NÃO exibe folhas maiores (docs/SPRITES_HD.md).
novo: prepara um sprite NOVO (arte original, sem nada do jogo) num mod: PASTA/sprites/novos/<NOME>.png + novos.txt.

Nunca grava nada dentro do repositório: os PNG extraídos são do jogo e vão só para a pasta de dados do usuário.
Desenho e regras: docs/D2_SPRITES.md. Códigos de saída: 0 ok; 1 contêiner ausente/inválido; 2 pasta proibida;
3 conferência falhou; 5 uso errado.
"""
import argparse
import bisect
import hashlib
import json
import os
import struct
import sys
import zlib

AQUI = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VERSAO = 1
T_SPRITEANIM, T_SPRITE, T_LZ, T_TABLE = 13, 15, 36, 37
PTR_TABLE = 0x24FFE0                     # a meta de 7 ponteiros dos sprites ($E4:FFE0), servida pelas tabelas tipo 37
PAL_BASE = 0x240000                      # o registro de paleta: $E4:0000 + paleta*24 (12 cores BGR555, cores 1..12)
NOMES_PC = ['crono', 'marle', 'lucca', 'robo', 'frog', 'ayla', 'magus']   # folhas e sprites 0..6
MANTER = 16                              # num PNG de diferença (mod), o índice 16 = "este pixel não muda"


def diga(msg):
    print('sprites: ' + msg, flush=True)


# ---- o contêiner CTAS ---------------------------------------------------------------------------------------------

class Conteiner:
    def __init__(self, caminho, validar=None):
        with open(caminho, 'rb') as arquivo:
            d = arquivo.read()
        if validar is not None:
            validar(d)
        if d[:4] != b'CTAS':
            raise ValueError('não é um contêiner CTAS: %s' % caminho)
        self.d = d
        self.sha256 = hashlib.sha256(d).hexdigest()
        _, n = struct.unpack_from('<II', d, 4)
        self.e = {}
        for i in range(n):
            t, i_, o, ln = struct.unpack_from('<IIII', d, 12 + 16 * i)
            self.e[(t, i_)] = (o, ln)
        self.tab = sorted((i_, o, ln) for (t, i_), (o, ln) in self.e.items() if t == T_TABLE)
        self.tab_ini = [a for a, _, _ in self.tab]

    def blob(self, t, i_):
        o, ln = self.e[(t, i_)]
        return self.d[o:o + ln]

    def tabela_de(self, off):
        """(id da tabela tipo 37 que cobre o byte `off` da ROM, posição dentro dela) ou None."""
        k = bisect.bisect_right(self.tab_ini, off) - 1
        if k < 0:
            return None
        a, _, ln = self.tab[k]
        return (a, off - a) if off - a < ln else None

    def rb(self, off):
        t = self.tabela_de(off)
        if t is None:
            raise KeyError('byte 0x%X da ROM fora das tabelas do contêiner' % off)
        o, _ = self.e[(T_TABLE, t[0])]
        return self.d[o + t[1]]

    def u16(self, off):
        return self.rb(off) | self.rb(off + 1) << 8


def bgr_rgb(w):
    r, g, b = w & 31, (w >> 5) & 31, (w >> 10) & 31
    return ((r << 3) | (r >> 2), (g << 3) | (g >> 2), (b << 3) | (b >> 2))


def rgb_bgr(c):
    return (c[0] >> 3) | (c[1] >> 3) << 5 | (c[2] >> 3) << 10


def dec4(b):
    """Blocos 4bpp do SNES (32 B cada) -> blocos de 64 índices (0..15)."""
    out = []
    for t in range(len(b) // 32):
        c = b[t * 32:t * 32 + 32]
        px = bytearray(64)
        for y in range(8):
            p0, p1, p2, p3 = c[2 * y], c[2 * y + 1], c[16 + 2 * y], c[17 + 2 * y]
            for x in range(8):
                s = 7 - x
                px[y * 8 + x] = ((p0 >> s) & 1) | ((p1 >> s) & 1) << 1 | ((p2 >> s) & 1) << 2 | ((p3 >> s) & 1) << 3
        out.append(bytes(px))
    return out


def enc4(tile):
    c = bytearray(32)
    for y in range(8):
        for x in range(8):
            v, s = tile[y * 8 + x], 7 - x
            c[2 * y] |= (v & 1) << s
            c[2 * y + 1] |= ((v >> 1) & 1) << s
            c[16 + 2 * y] |= ((v >> 2) & 1) << s
            c[17 + 2 * y] |= ((v >> 3) & 1) << s
    return bytes(c)


# ---- o mapa: sprite -> folha (gráfico) -> de onde o motor lê os bytes -------------------------------------------

def mapa(ct):
    """Lê das tabelas do contêiner (as mesmas que o motor sem ROM lê) o cabeçalho de cada sprite tipo 15 e diz:
    qual folha de gráfico ele usa, de onde vêm os bytes dela (bloco LZ tipo 36 ou tabela tipo 37) e qual paleta."""
    ptrs = [0x240000 + ct.u16(PTR_TABLE + 2 * k) for k in range(7)]
    gfx = {}
    for b in range(248):
        g = ptrs[0] + 3 * b
        try:
            bank = ct.rb(g + 2)
            gfx[b] = (bank - 0xC0) * 0x10000 + ct.u16(g)
        except KeyError:
            pass
    todos_gp = sorted(set(gfx.values()))
    folhas, sprites = {}, []
    for (t, si) in sorted(k for k in ct.e if k[0] == T_SPRITE):
        o = 0x24F000 + si * 5 if si < 256 else 0x24F600 + (si - 256) * 10
        bm, _asm, pal = ct.rb(o), ct.rb(o + 1), ct.rb(o + 2)
        blob = ct.blob(T_SPRITE, si)
        tam, nq, nt = blob[0] & 3, blob[1], struct.unpack_from('<H', blob, 2)[0]
        gp = gfx[bm]
        if bm not in folhas:
            if (T_LZ, gp) in ct.e:                       # NPC: o bloco LZ já descomprimido ([len][c0][c1] + bytes)
                ln = ct.e[(T_LZ, gp)][1] - 12
                folhas[bm] = {'fonte': 'L', 'fonte_id': gp, 'pos': 12, 'nblocos': ln // 32}
            else:                                        # personagem: gráfico cru na ROM, servido por uma tabela
                tb = ct.tabela_de(gp)
                if tb is None:
                    raise KeyError('folha %d: gráfico fora do contêiner' % bm)
                prox = min([p for p in todos_gp if p > gp] + [gp + 0x10000])
                fim_tab = tb[0] + ct.e[(T_TABLE, tb[0])][1]
                folhas[bm] = {'fonte': 'T', 'fonte_id': tb[0], 'pos': tb[1], 'nblocos': (min(prox, fim_tab) - gp) // 32}
            folhas[bm].update(nome=NOMES_PC[bm] if bm < 7 else 'folha_%03d' % bm, bitmap=bm, sprites=[],
                              paleta=PAL_BASE + 24 * pal)
        folhas[bm]['sprites'].append(si)
        anim = []
        if (T_SPRITEANIM, si) in ct.e:
            a = ct.blob(T_SPRITEANIM, si)
            p, na = 1, a[0] if a else 0
            for _ in range(na):
                if p >= len(a):
                    break
                n = a[p]; p += 1
                anim.append([{'U': a[p + 5 * k], 'D': a[p + 5 * k + 1], 'L': a[p + 5 * k + 2], 'R': a[p + 5 * k + 3],
                              'espera': a[p + 5 * k + 4]} for k in range(n) if p + 5 * k + 4 < len(a)])
                p += 5 * n
        sprites.append({'id': si, 'nome': NOMES_PC[si] if si < 7 else 'spr_%03d' % si, 'folha': folhas[bm]['nome'],
                        'paleta': 'pal_%03d' % pal, 'paleta_rom': PAL_BASE + 24 * pal, 'classe_tamanho': tam,
                        'unidades_16px': (4, 8, 12, 24)[tam], 'quadros': nq, 'blocos_usados': nt, 'animacoes': anim})
    # a dona de cada paleta: a primeira folha (por número) que a mostra; só a PLTE da dona muda a paleta
    donas = {}
    for bm in sorted(folhas):
        donas.setdefault(folhas[bm]['paleta'], folhas[bm]['nome'])
    for f in folhas.values():
        f['dona_da_paleta'] = donas[f['paleta']] == f['nome']
    return [folhas[b] for b in sorted(folhas)], sprites


def blocos_da_folha(ct, f):
    if f['fonte'] == 'L':
        raw = ct.blob(T_LZ, f['fonte_id'])[f['pos']:f['pos'] + f['nblocos'] * 32]
    else:
        raw = ct.blob(T_TABLE, f['fonte_id'])[f['pos']:f['pos'] + f['nblocos'] * 32]
    return dec4(raw)


def paleta_rgb(ct, off):
    """16 cores RGB: 0 transparente (preto), 1..12 do registro, 13..15 preto (como o tipo 15)."""
    return [(0, 0, 0)] + [bgr_rgb(ct.u16(off + 2 * k)) for k in range(12)] + [(0, 0, 0)] * 3


# ---- PNG indexado (escrever e ler, só zlib da biblioteca padrão) --------------------------------------------------

def _chunk(tipo, dados):
    return struct.pack('>I', len(dados)) + tipo + dados + struct.pack('>I', zlib.crc32(tipo + dados) & 0xFFFFFFFF)


def png_escreve(caminho, larg, alt, indices, paleta, transparentes=(0,)):
    linhas = b''.join(b'\0' + bytes(indices[y * larg:(y + 1) * larg]) for y in range(alt))
    plte = b''.join(bytes(c) for c in paleta)
    trns = bytes(0 if i in transparentes else 255 for i in range(len(paleta)))
    d = (b'\x89PNG\r\n\x1a\n' + _chunk(b'IHDR', struct.pack('>IIBBBBB', larg, alt, 8, 3, 0, 0, 0))
         + _chunk(b'PLTE', plte) + _chunk(b'tRNS', trns) + _chunk(b'IDAT', zlib.compress(linhas, 9)) + _chunk(b'IEND', b''))
    tmp = caminho + '.novo'
    with open(tmp, 'wb') as fh:
        fh.write(d)
    os.replace(tmp, caminho)


def png_le(caminho):
    """(largura, altura, índices, paleta[(r,g,b)]) de um PNG indexado (profundidade 1, 2, 4 ou 8)."""
    d = open(caminho, 'rb').read()
    if d[:8] != b'\x89PNG\r\n\x1a\n':
        raise ValueError('%s: não é PNG' % caminho)
    p, idat, pal, ihdr = 8, b'', [], None
    while p < len(d):
        ln, = struct.unpack_from('>I', d, p)
        tipo, corpo = d[p + 4:p + 8], d[p + 8:p + 8 + ln]
        p += 12 + ln
        if tipo == b'IHDR':
            ihdr = struct.unpack('>IIBBBBB', corpo)
        elif tipo == b'PLTE':
            pal = [tuple(corpo[i:i + 3]) for i in range(0, len(corpo), 3)]
        elif tipo == b'IDAT':
            idat += corpo
        elif tipo == b'IEND':
            break
    w, h, prof, cor, _, _, entrel = ihdr
    if cor != 3 or prof not in (1, 2, 4, 8) or entrel:
        raise ValueError('%s: precisa ser PNG INDEXADO (paleta), sem entrelaçamento' % caminho)
    raw = zlib.decompress(idat)
    bpl = (w * prof + 7) // 8
    out, ant, q = bytearray(), bytearray(bpl), 0
    for _ in range(h):
        f, lin = raw[q], bytearray(raw[q + 1:q + 1 + bpl]); q += 1 + bpl
        for i in range(bpl):
            a = lin[i - 1] if i >= 1 else 0
            b, c = ant[i], ant[i - 1] if i >= 1 else 0
            if f == 1: lin[i] = (lin[i] + a) & 255
            elif f == 2: lin[i] = (lin[i] + b) & 255
            elif f == 3: lin[i] = (lin[i] + ((a + b) >> 1)) & 255
            elif f == 4:
                pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
                lin[i] = (lin[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        for x in range(w):
            bit = x * prof
            out.append((lin[bit >> 3] >> (8 - prof - (bit & 7))) & ((1 << prof) - 1))
        ant = lin
    return w, h, bytes(out), pal


def folha_imagem(blocos):
    """Os blocos 8x8 lado a lado, 16 por linha: (largura, altura, índices)."""
    n = len(blocos)
    w, h = 128, ((n + 15) // 16) * 8
    px = bytearray(w * h)
    for k, t in enumerate(blocos):
        bx, by = (k % 16) * 8, (k // 16) * 8
        for y in range(8):
            px[(by + y) * w + bx:(by + y) * w + bx + 8] = t[y * 8:y * 8 + 8]
    return w, h, px


def imagem_blocos(w, h, px, n):
    out = []
    for k in range(n):
        bx, by = (k % 16) * 8, (k // 16) * 8
        out.append(bytes(px[(by + y) * w + bx + x] for y in range(8) for x in range(8)))
    return out


def sha256_arq(c):
    return hashlib.sha256(open(c, 'rb').read()).hexdigest()


# ---- comandos ----------------------------------------------------------------------------------------------------

def dentro(p, base):
    p, base = os.path.realpath(p), os.path.realpath(base)
    return p == base or p.startswith(base + os.sep)


def escreve_indice(caminho, ct, folhas, sprites):
    pal_de = {s['id']: s['paleta_rom'] for s in sprites}
    linhas = ['CTSPR %d %s %d %08x' % (VERSAO, ct.sha256, len(ct.d), zlib.crc32(ct.d) & 0xFFFFFFFF)]
    for f in folhas:
        ids = ' '.join('%d/%d' % (si, pal_de[si]) for si in f['sprites'])
        linhas.append('folha %s %s %d %d %d %d %d %d %s' % (f['nome'], f['fonte'], f['fonte_id'], f['pos'], f['nblocos'],
                                                          f['paleta'], 1 if f['dona_da_paleta'] else 0,
                                                          len(f['sprites']), ids))
    tmp = caminho + '.novo'
    with open(tmp, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('\n'.join(linhas) + '\n')
    os.replace(tmp, caminho)


def ja_presente(saida, ct):
    try:
        m = json.load(open(os.path.join(saida, 'manifesto.json'), encoding='utf-8'))
    except (OSError, ValueError):
        return False
    if m.get('versao') != VERSAO or m.get('ct_assets_sha256') != ct.sha256:
        return False
    if not os.path.isfile(os.path.join(saida, 'indice.txt')):
        return False
    for f in m['folhas']:
        c = os.path.join(saida, 'folhas', f['nome'] + '.png')
        if not os.path.isfile(c) or sha256_arq(c) != f['png_sha256']:
            return False
    return True


def extrair(dat, saida, refazer=False):
    ct = Conteiner(dat)
    if dentro(saida, AQUI):
        diga('ERRO: a pasta dos sprites não pode ficar dentro do repositório (%s)' % saida)
        return 2
    if not refazer and ja_presente(saida, ct):
        diga('já presentes e conferidos em %s: nada refeito' % saida)
        return 0
    folhas, sprites = mapa(ct)
    os.makedirs(os.path.join(saida, 'folhas'), exist_ok=True)
    for k, f in enumerate(folhas):
        bl = blocos_da_folha(ct, f)
        w, h, px = folha_imagem(bl)
        c = os.path.join(saida, 'folhas', f['nome'] + '.png')
        png_escreve(c, w, h, px, paleta_rgb(ct, f['paleta']))
        f['png_sha256'], f['largura'], f['altura'] = sha256_arq(c), w, h
        if k % 20 == 0 or k == len(folhas) - 1:
            print('progresso: %d/%d' % (k + 1, len(folhas)), flush=True)
    escreve_indice(os.path.join(saida, 'indice.txt'), ct, folhas, sprites)
    man = {'versao': VERSAO, 'ct_assets_sha256': ct.sha256,
           'leia': 'Sprites extraídos da SUA ROM. Não distribua. Edite cópias em ../sprites_editados/folhas/<nome>.png '
                   '(o motor dá prioridade a elas); esta pasta é refeita quando a ROM é importada de novo.',
           'folhas': [{k: f[k] for k in ('nome', 'bitmap', 'fonte', 'nblocos', 'largura', 'altura', 'png_sha256',
                                          'sprites', 'dona_da_paleta')} | {'paleta': 'pal_%03d' % ((f['paleta'] - PAL_BASE) // 24)}
                      for f in folhas],
           'sprites': [{k: v for k, v in s.items() if k != 'paleta_rom'} for s in sprites]}
    tmp = os.path.join(saida, 'manifesto.json.novo')
    with open(tmp, 'w', encoding='utf-8') as fh:
        json.dump(man, fh, ensure_ascii=False, indent=1)
        fh.write('\n')
    os.replace(tmp, os.path.join(saida, 'manifesto.json'))
    diga('extraídos: %d folhas (PNG), %d sprites no manifesto, em %s' % (len(folhas), len(sprites), saida))
    return 0


def conferir(dat, pasta):
    """Ida e volta: cada PNG, decodificado e recodificado em 4bpp, dá os bytes do contêiner; a paleta também."""
    ct = Conteiner(dat)
    folhas, sprites = mapa(ct)
    try:
        man = json.load(open(os.path.join(pasta, 'manifesto.json'), encoding='utf-8'))
    except (OSError, ValueError):
        diga('FALHOU: manifesto ausente em %s' % pasta)
        return 3
    por_nome = {f['nome']: f for f in man['folhas']}
    ruins, bytes_ok, blocos, sprs = [], 0, 0, 0
    for f in folhas:
        c = os.path.join(pasta, 'folhas', f['nome'] + '.png')
        if not os.path.isfile(c):
            ruins.append(f['nome'] + ' (falta)'); continue
        if sha256_arq(c) != por_nome.get(f['nome'], {}).get('png_sha256'):
            ruins.append(f['nome'] + ' (hash)'); continue
        w, h, px, pal = png_le(c)
        bl = imagem_blocos(w, h, px, f['nblocos'])
        raw = b''.join(enc4(t) for t in bl)
        fonte = ct.blob(T_LZ if f['fonte'] == 'L' else T_TABLE, f['fonte_id'])[f['pos']:f['pos'] + len(raw)]
        if raw != fonte:
            ruins.append(f['nome'] + ' (bytes)'); continue
        regs = b''.join(struct.pack('<H', rgb_bgr(pal[k])) for k in range(1, 13))
        if regs != bytes(ct.rb(f['paleta'] + k) for k in range(24)):
            ruins.append(f['nome'] + ' (paleta)'); continue
        for si in f['sprites']:                         # o tipo 15 (8 bits por pixel) também sai igual
            b = ct.blob(T_SPRITE, si)
            nt = struct.unpack_from('<H', b, 2)[0]
            if b[52:52 + nt * 64] != b''.join(bl[:nt]):
                ruins.append('%s/spr %d (tipo 15)' % (f['nome'], si)); break
            sprs += 1
        bytes_ok += len(raw); blocos += len(bl)
    if ruins:
        diga('FALHOU: %d folhas diferentes: %s' % (len(ruins), ', '.join(ruins[:10])))
        return 3
    diga('ida e volta OK: %d folhas, %d blocos 8x8, %d bytes de gráfico 4bpp e %d sprites tipo 15 iguais ao contêiner'
         % (len(folhas), blocos, bytes_ok, sprs))
    return 0


def novo(png, nome, mod):
    """Um sprite novo num mod: o PNG indexado (até 32x32, cores 1..15, 0 = transparente) vai como está."""
    if not nome.replace('_', '').isalnum() or not nome.islower():
        diga('nome inválido: use minúsculas, dígitos e _'); return 5
    w, h, px, pal = png_le(png)
    if w > 32 or h > 32:
        diga('o sprite novo cabe em 32x32 (classe 0, 4 unidades de 16x16); este tem %dx%d' % (w, h)); return 5
    if max(px) > 15:
        diga('use só as cores 0..15 (0 = transparente)'); return 5
    dst = os.path.join(mod, 'sprites', 'novos')
    os.makedirs(dst, exist_ok=True)
    png_escreve(os.path.join(dst, nome + '.png'), w, h, px, (pal + [(0, 0, 0)] * 16)[:16])
    lista = os.path.join(mod, 'sprites', 'novos.txt')
    nomes = [l.strip() for l in open(lista, encoding='utf-8')] if os.path.isfile(lista) else []
    if nome not in nomes:
        nomes.append(nome)
    with open(lista, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('\n'.join(n for n in nomes if n) + '\n')
    diga('sprite novo "%s" (%dx%d) no mod %s' % (nome, w, h, mod))
    return 0


def _pal_indice(pal_orig, pal_ed, px):
    """Os índices do PNG editado na paleta da folha original, pela COR (um editor pode reordenar a paleta).
    Devolve (índices, cores_que_não_existem)."""
    por_cor = {}
    for i, c in enumerate(pal_orig[:16]):
        por_cor.setdefault(tuple(c), i)
    mapa_i, faltam = {}, set()
    for i in set(px):
        if i == 0:
            mapa_i[0] = 0                               # 0 continua transparente
            continue
        c = tuple(pal_ed[i]) if i < len(pal_ed) else None
        if pal_ed[:16] == pal_orig[:16] and i < 16:
            mapa_i[i] = i
        elif c is not None and c in por_cor:
            mapa_i[i] = por_cor[c]
        else:
            faltam.add(c if c is not None else ('índice', i))
    return bytes(mapa_i.get(v, 0) for v in px), faltam


def mod(dados, folha, editado, pasta, mid=None, nome=None):
    orig = os.path.join(dados, 'sprites', 'folhas', folha + '.png')
    if not os.path.isfile(orig):
        diga('falta %s: importe a ROM (ou rode extrair) antes' % orig); return 1
    w, h, px0, pal0 = png_le(orig)
    try:
        w2, h2, px1, pal1 = png_le(editado)
    except ValueError as x:
        diga('RECUSADO: %s. No GIMP: Imagem > Modo > Indexado, "usar paleta" da folha original.' % x); return 5
    if (w2, h2) != (w, h):
        if w2 % w == 0 and w2 // w in (2, 3, 4) and h2 == h * (w2 // w):
            diga('RECUSADO: a folha editada tem %dx%d, %dx maior que a original (%dx%d). Arte em alta definição ainda '
                 'não entra no jogo: veja docs/SPRITES_HD.md.' % (w2, h2, w2 // w, w, h))
        else:
            diga('RECUSADO: a folha editada tem %dx%d; a original %s tem %dx%d (não mude o tamanho).' % (w2, h2, folha, w, h))
        return 5
    px1, faltam = _pal_indice(pal0, pal1, px1)
    if faltam:
        diga('RECUSADO: cores que não estão na paleta do sprite: %s. Use só as cores da folha original (a paleta '
             'ainda não muda por mod).' % ', '.join('#%02x%02x%02x' % c if len(c) == 3 and isinstance(c[0], int) else str(c) for c in sorted(faltam, key=str)[:8]))
        return 5
    novo_px = bytes(b if b != a else MANTER for a, b in zip(px0, px1))
    n = sum(1 for v in novo_px if v != MANTER)
    if n == 0:
        diga('nada mudou: a folha editada é igual à original (0 pixels)'); return 5
    mid = mid or os.path.basename(os.path.abspath(pasta))
    if not mid.replace('_', '').isalnum() or not mid.islower():
        diga('id do mod inválido (%s): use minúsculas, dígitos e _; o nome da pasta do mod vira o id' % mid); return 5
    dst = os.path.join(pasta, 'sprites', 'folhas')
    os.makedirs(dst, exist_ok=True)
    cinza = [(0, 0, 0)] + [(17 * i, 17 * i, 17 * i) for i in range(1, 16)] + [(255, 0, 255)]   # paleta neutra: nada do jogo
    png_escreve(os.path.join(dst, folha + '.png'), w, h, novo_px, cinza, transparentes=(0, MANTER))
    mj = os.path.join(pasta, 'mod.json')
    if not os.path.isfile(mj):
        with open(mj, 'w', encoding='utf-8', newline='\n') as fh:
            json.dump({'id': mid, 'name': nome or mid, 'description': 'Troca de sprite (%s)' % folha,
                       'options': [{'id': 'original', 'name': 'Original', 'patches': []},
                                   {'id': 'ligado', 'name': 'Ligado', 'patches': [], 'sprites': 'sprites'}]},
                      fh, ensure_ascii=False, indent=1)
            fh.write('\n')
    blocos = len({(i % w) // 8 + (i // w) // 8 * 16 for i, v in enumerate(novo_px) if v != MANTER})
    diga('mod %s: folha %s, %d pixels novos (contado) em %d blocos 8x8; o resto fica como o jogo do jogador' % (mid, folha, n, blocos))
    return 0


def recolorir(dados, folha, de, para, saida):
    w, h, px, pal = png_le(os.path.join(dados, 'sprites', 'folhas', folha + '.png'))
    if not (1 <= de <= 15 and 0 <= para <= 15):
        diga('use --de 1..15 e --para 0..15'); return 5
    n = px.count(de)
    png_escreve(saida, w, h, bytes(para if v == de else v for v in px), (pal + [(0, 0, 0)] * 16)[:16])
    diga('recolorir: %d pixels da cor %d viraram %d (contado) em %s' % (n, de, para, saida))
    return 0 if n else 5


def _scale2x_bloco(t, n):
    """Scale2x (EPX) num bloco n x n de índices, bordas repetidas: só copia cores vizinhas (nunca inventa cor)."""
    o = bytearray(4 * n * n)
    g = lambda x, y: t[min(max(y, 0), n - 1) * n + min(max(x, 0), n - 1)]
    for y in range(n):
        for x in range(n):
            p, a, b, c, d = g(x, y), g(x, y - 1), g(x + 1, y), g(x - 1, y), g(x, y + 1)
            e0 = e1 = e2 = e3 = p
            if c == a and c != d and a != b: e0 = a
            if a == b and a != c and b != d: e1 = b
            if d == c and d != b and c != a: e2 = c
            if b == d and b != a and d != c: e3 = d
            m = 2 * n
            o[(2 * y) * m + 2 * x], o[(2 * y) * m + 2 * x + 1] = e0, e1
            o[(2 * y + 1) * m + 2 * x], o[(2 * y + 1) * m + 2 * x + 1] = e2, e3
    return bytes(o)


def ampliar(png, fator, saida, metodo='scale2x'):
    """Amplia a folha por blocos 8x8 (cada bloco sozinho: a montagem dos quadros ainda não é lida). Imprime medições."""
    if fator not in (2, 4):
        diga('--fator 2 ou 4'); return 5
    w, h, px, pal = png_le(png)
    if w % 8 or h % 8:
        diga('a folha precisa ter lados múltiplos de 8 (%dx%d)' % (w, h)); return 5
    W, H = w * fator, h * fator
    out = bytearray(W * H)
    viz = bytearray(W * H)
    for by in range(0, h, 8):
        for bx in range(0, w, 8):
            t = bytes(px[(by + y) * w + bx + x] for y in range(8) for x in range(8))
            if metodo == 'scale2x':
                g, n = t, 8
                while n < 8 * fator:
                    g, n = _scale2x_bloco(g, n), n * 2
            else:
                g, n = bytes(t[(y // fator) * 8 + x // fator] for y in range(8 * fator) for x in range(8 * fator)), 8 * fator
            for y in range(n):
                out[(by * fator + y) * W + bx * fator:(by * fator + y) * W + bx * fator + n] = g[y * n:(y + 1) * n]
                viz[(by * fator + y) * W + bx * fator:(by * fator + y) * W + bx * fator + n] = bytes(
                    t[(y // fator) * 8 + x // fator] for x in range(n))
    png_escreve(saida, W, H, bytes(out), (pal + [(0, 0, 0)] * 16)[:16])
    cores_antes, cores_depois = set(px), set(out)
    opac0 = sum(1 for v in px if v)
    opac1 = sum(1 for v in out if v)
    dif = sum(1 for a, b in zip(out, viz) if a != b)
    transp_trocada = sum(1 for a, b in zip(out, viz) if (a == 0) != (b == 0))
    diga('ampliar %s %dx (%s): %dx%d -> %dx%d' % (os.path.basename(png), fator, metodo, w, h, W, H))
    diga('  cores usadas: %d antes, %d depois, %d novas (contado)' % (len(cores_antes), len(cores_depois), len(cores_depois - cores_antes)))
    diga('  pixels opacos: %d -> %d (x%.3f; %d seria exatamente x%d) (contado)' % (opac0, opac1, opac1 / max(opac0, 1), opac0 * fator * fator, fator * fator))
    diga('  pixels diferentes da ampliação simples (vizinho): %d de %d (%.2f%%), %d trocam transparente/opaco (contado)'
         % (dif, W * H, 100.0 * dif / (W * H), transp_trocada))
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    sub = ap.add_subparsers(dest='cmd', required=True)
    e = sub.add_parser('extrair'); e.add_argument('--dat', required=True); e.add_argument('--saida'); e.add_argument('--refazer', action='store_true')
    c = sub.add_parser('conferir'); c.add_argument('--dat', required=True); c.add_argument('--pasta')
    n = sub.add_parser('novo'); n.add_argument('--png', required=True); n.add_argument('--nome', required=True); n.add_argument('--mod', required=True)
    m = sub.add_parser('mod'); m.add_argument('--dados', required=True); m.add_argument('--folha', required=True)
    m.add_argument('--editado', required=True); m.add_argument('--mod', required=True); m.add_argument('--id'); m.add_argument('--nome')
    r = sub.add_parser('recolorir'); r.add_argument('--dados', required=True); r.add_argument('--folha', required=True)
    r.add_argument('--de', type=int, required=True); r.add_argument('--para', type=int, required=True); r.add_argument('--saida', required=True)
    z = sub.add_parser('ampliar'); z.add_argument('--png', required=True); z.add_argument('--fator', type=int, required=True)
    z.add_argument('--saida', required=True); z.add_argument('--metodo', default='scale2x', choices=['scale2x', 'vizinho'])
    a = ap.parse_args()
    try:
        if a.cmd == 'extrair':
            return extrair(a.dat, a.saida or os.path.join(os.path.dirname(os.path.abspath(a.dat)), 'sprites'), a.refazer)
        if a.cmd == 'conferir':
            return conferir(a.dat, a.pasta or os.path.join(os.path.dirname(os.path.abspath(a.dat)), 'sprites'))
        if a.cmd == 'mod':
            return mod(a.dados, a.folha, a.editado, a.mod, a.id, a.nome)
        if a.cmd == 'recolorir':
            return recolorir(a.dados, a.folha, a.de, a.para, a.saida)
        if a.cmd == 'ampliar':
            return ampliar(a.png, a.fator, a.saida, a.metodo)
        return novo(a.png, a.nome, a.mod)
    except (OSError, ValueError, KeyError) as x:
        diga('ERRO: %s' % x)
        return 1


if __name__ == '__main__':
    sys.exit(main())
