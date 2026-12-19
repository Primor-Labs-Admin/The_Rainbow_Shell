#!/usr/bin/env python3
"""te_ui_teste.py -- sessões falsas para testar a interface Abalone (TUI1) sem o motor (DEV09, frente G).

Escreve numa pasta de sessão falsa um quadro "frame" TAF2 sintético (desenho próprio, nada do jogo) e um "ui" TUI1
sintético com todos os tipos de registro (painéis dos 6 tipos, textos nas 7 cores, 3 alinhamentos e 3 tamanhos,
cursores, barras HP/MP/ATB, ícones 20-2F), para o teste do Abalone (abalone/project/test_ui_abalone.gd) desenhar e
capturar. Também converte um PNG (um quadro real salvo pelo tools/te_host.py) para TAF2, para comparar os filtros.

Uso (sempre python3 -I):
  te_ui_teste.py --saida DIR                 cria DIR/dialogo, DIR/menu, DIR/combate (frame + ui), DIR/filtros (só
                                             o quadro: carta dos filtros) e DIR/invalido
  te_ui_teste.py --saida DIR --real NOME=quadro.png[:LxA[:PAR]]   (repetível) cria DIR/NOME só com o frame
Formatos: docs/TUI1.md.
"""
import argparse, struct, sys
from pathlib import Path

KEY = (255, 0, 254)
K = 2                     # escala interna da imagem sintética (o motor manda k x o tamanho lógico)
LW, LH = 256, 224


def taf2(seq, img, lw, lh, par):
    w, h = img.size
    return b"TAF2" + struct.pack("<IIIIIII", seq, w, h, lw, lh, par, 0) + img.convert("RGB").tobytes()


def tui1(seq, w, h, tela, recs):
    corpo = b""
    for r in recs:
        txt = r.get("txt", "").encode("utf-8")
        corpo += struct.pack("<BBBBhhhhHHHH", r["t"], r.get("a", 0), r.get("b", 0), r.get("c", 0), r.get("x", 0),
                             r.get("y", 0), r.get("w", 0), r.get("h", 0), r.get("v1", 0), r.get("v2", 0), len(txt), 0) + txt
    return b"TUI1" + struct.pack("<IHHBBH", seq, w, h, tela, 1, len(recs)) + b"\0" * 8 + corpo


# ---- registros -----------------------------------------------------------------------------------------------------
def painel(x, y, w, h, tipo, alfa=255): return dict(t=1, a=tipo, b=alfa, x=x, y=y, w=w, h=h)
def texto(x, y, s, tam=8, cor=0, al=0, celulas=0): return dict(t=2, a=tam, b=cor, c=al, x=x, y=y, w=celulas * 8, h=tam, txt=s)
def cursor(x, y, tipo=0): return dict(t=3, a=tipo, x=x, y=y)
def barra(x, y, w, v, m, tipo=0, h=2): return dict(t=4, a=tipo, x=x, y=y, w=w, h=h, v1=v, v2=m)
def icone(x, y, cod): return dict(t=5, x=x, y=y, v1=cod)
def arte(x, y, w, h, corpo, quem, apagado=0): return dict(t=6, a=corpo, b=apagado, x=x, y=y, w=w, h=h, v1=quem)


# ---- desenhos sintéticos (formas simples, sem nada do jogo) -----------------------------------------------------------
def boneco(d, x, y, cabelo, roupa, k=K):
    """Um personagem de 16x24 pixels lógicos feito de retângulos."""
    def r(x0, y0, x1, y1, c): d.rectangle([(x + x0) * k, (y + y0) * k, (x + x1) * k - 1, (y + y1) * k - 1], fill=c)
    r(4, 0, 12, 4, cabelo); r(3, 2, 5, 7, cabelo); r(11, 2, 13, 7, cabelo)
    r(5, 4, 11, 9, (240, 196, 160)); r(6, 6, 7, 7, (30, 30, 40)); r(9, 6, 10, 7, (30, 30, 40))
    r(4, 9, 12, 17, roupa); r(2, 10, 4, 16, (240, 196, 160)); r(12, 10, 14, 16, (240, 196, 160))
    r(5, 17, 7, 23, (60, 60, 90)); r(9, 17, 11, 23, (60, 60, 90))
    r(4, 23, 7, 24, (90, 50, 30)); r(9, 23, 12, 24, (90, 50, 30))


def cena_campo(Image, ImageDraw):
    img = Image.new("RGB", (LW * K, LH * K)); d = ImageDraw.Draw(img)
    for y in range(LH):                                         # céu em faixas (como um degradê de 15 bits)
        c = (64 + y // 3, 120 + y // 4, 200 - y // 6) if y < 90 else (70 + (y % 16 < 8) * 8, 140 + (y // 8) % 3 * 6, 60)
        d.rectangle([0, y * K, LW * K - 1, y * K + K - 1], fill=c)
    for i, (cx, cy, rr) in enumerate([(30, 84, 18), (60, 78, 22), (210, 82, 20), (238, 88, 16)]):
        d.ellipse([(cx - rr) * K, (cy - rr) * K, (cx + rr) * K, (cy + rr) * K], fill=(30, 100 + i * 10, 50))
        d.rectangle([(cx - 3) * K, cy * K, (cx + 3) * K, (cy + 18) * K], fill=(100, 70, 40))
    d.rectangle([150 * K, 60 * K, 196 * K, 96 * K], fill=(200, 180, 140)); d.polygon([(146 * K, 60 * K), (173 * K, 40 * K), (200 * K, 60 * K)], fill=(160, 60, 50))
    d.rectangle([168 * K, 78 * K, 178 * K, 96 * K], fill=(90, 60, 40))
    d.rectangle([100 * K, 96 * K, 140 * K, LH * K - 1], fill=(190, 170, 120))
    boneco(d, 104, 104, (220, 60, 40), (40, 120, 200)); boneco(d, 126, 108, (150, 100, 200), (230, 140, 40))
    return img


def cena_menu(Image, ImageDraw):
    img = Image.new("RGB", (LW * K, LH * K), KEY); d = ImageDraw.Draw(img)
    # "retratos" (arte que fica no quadro) com bordas encostadas na cor-chave: testa a borda sem magenta
    for i, (cab, roupa) in enumerate([((220, 60, 40), (40, 120, 200)), ((250, 220, 120), (240, 240, 250)), ((150, 100, 200), (230, 140, 40))]):
        boneco(d, 16, 20 + i * 48, cab, roupa)
    d.ellipse([196 * K, 150 * K, 232 * K, 186 * K], fill=(120, 200, 255))        # um "orbe" redondo: borda curva sobre a chave
    d.rectangle([206 * K, 160 * K, 222 * K, 176 * K], fill=(255, 255, 255))
    return img


def cena_combate(Image, ImageDraw):
    img = Image.new("RGB", (LW * K, LH * K)); d = ImageDraw.Draw(img)
    for y in range(LH):
        c = (40 + y // 4, 30 + y // 5, 60 + y // 3) if y < 120 else (90 - (y // 4) % 2 * 10, 70, 50)
        d.rectangle([0, y * K, LW * K - 1, y * K + K - 1], fill=c)
    for i, (x, y) in enumerate([(40, 70), (80, 92), (56, 118)]):                  # inimigos: bolhas
        d.ellipse([x * K, y * K, (x + 28) * K, (y + 22) * K], fill=(110 + i * 40, 200 - i * 50, 90))
        d.ellipse([(x + 7) * K, (y + 6) * K, (x + 11) * K, (y + 10) * K], fill=(255, 255, 255))
        d.ellipse([(x + 17) * K, (y + 6) * K, (x + 21) * K, (y + 10) * K], fill=(255, 255, 255))
    boneco(d, 176, 64, (220, 60, 40), (40, 120, 200)); boneco(d, 200, 92, (250, 220, 120), (240, 240, 250))
    boneco(d, 180, 118, (150, 100, 200), (230, 140, 40))
    return img


def cena_filtros(Image, ImageDraw):
    """Carta dos filtros (sem "ui"): degraus a 45° (claro onde x > y) e 2:1, faixa vermelha sobre cinza, xadrez de 1 pixel e
    um canto com a cor-chave e arte encostada. Coordenadas que o teste do Abalone mede (não mudar sem mudar o teste)."""
    img = Image.new("RGB", (LW * K, LH * K), (40, 60, 90)); d = ImageDraw.Draw(img)
    def px(x, y, c): d.rectangle([x * K, y * K, x * K + K - 1, y * K + K - 1], fill=c)
    for y in range(10, 70):                                    # degrau a 45°
        for x in range(10, 70):
            if x > y: px(x, y, (240, 230, 200))
    for y in range(10, 70):                                    # degrau deitado 2:1 (claro onde x - 80 > 2 (y - 10))
        for x in range(80, 200):
            if x - 80 > 2 * (y - 10): px(x, y, (240, 230, 200))
    d.rectangle([130 * K, 80 * K, 250 * K - 1, 150 * K - 1], fill=(128, 128, 128))
    d.rectangle([140 * K, 85 * K, 144 * K - 1, 145 * K - 1], fill=(255, 0, 0))   # faixa vermelha de 4 pixels
    for y in range(160, 220):                                  # xadrez de 1 pixel (pontilhado)
        for x in range(10, 120):
            if (x + y) % 2 == 0: px(x, y, (200, 200, 220))
    d.rectangle([10 * K, 80 * K, 120 * K - 1, 150 * K - 1], fill=KEY)            # chave com arte encostada
    d.ellipse([30 * K, 90 * K, 80 * K, 140 * K], fill=(80, 200, 120))
    d.polygon([(90 * K, 140 * K), (115 * K, 90 * K), (118 * K, 140 * K)], fill=(250, 220, 80))
    return img


def ui_dialogo():
    return 0, [
        painel(56, 8, 144, 24, 5), texto(56, 12, "Floresta de Guardia", 16, 4, 2, 18),
        painel(8, 136, 240, 80, 1, 230),
        texto(18, 144, "Lucca: Ação rápida! Você é demais, não é?", 12),
        texto(18, 160, "Crono: Pinguïm, ü? Ótimo — é já, então!", 12),
        texto(18, 176, "Quer mesmo atravessar a ponte?", 12, 0),
        cursor(28, 194), texto(40, 192, "Sim, vamos lá", 12, 2), texto(136, 192, "Não agora", 12, 1),
    ]


def ui_menu():
    recs = [
        painel(8, 8, 112, 152, 0), painel(128, 8, 120, 152, 0), painel(8, 168, 240, 48, 3),
        painel(12, 14, 104, 44, 4),
        texto(136, 14, "Equipamento", 16, 4),
    ]
    party = [("Crono", 2, 122, 122, 18, 18), ("Marle", 0, 45, 98, 30, 40), ("Lucca", 0, 10, 80, 0, 36)]
    for i, (nome, cor, hp, mhp, mp, mmp) in enumerate(party):
        y = 18 + i * 48
        recs += [texto(40, y, nome, 8, cor), texto(84, y, "Nv %d" % (12 - i), 8, 0, 1, 4),
                 texto(40, y + 10, "PV", 8, 1), texto(56, y + 10, "%d/%d" % (hp, mhp), 8, 5 if hp * 4 < mhp else 0, 1, 7),
                 barra(40, y + 20, 72, hp, mhp, 0),
                 texto(40, y + 24, "PM", 8, 1), texto(56, y + 24, "%d/%d" % (mp, mmp), 8, 0, 1, 7),
                 barra(40, y + 34, 72, mp, mmp, 1)]
    eq = [(0x20, "Espada de Madeira", 0), (0x27, "Capacete de Couro", 0), (0x28, "Armadura Leve", 2), (0x29, "Anel de Prata", 1), (0x2F, "Magia: Chama", 0)]
    for i, (ic, nome, cor) in enumerate(eq):
        recs += [icone(136, 36 + i * 12, ic), texto(146, 36 + i * 12, nome, 8, cor, 0, 12)]
    recs += [cursor(124, 60), cursor(236, 34, 3), cursor(236, 86, 4)]   # mão + setas de rolagem (sobe/desce)
    stats = [("Força", "10", "12", 3), ("Vigor", "14", "11", 6), ("Veloc.", "9", "9", 0)]
    for i, (n, a, b, cor) in enumerate(stats):
        y = 102 + i * 12
        recs += [texto(136, y, n, 8), texto(184, y, a, 8, 0, 1, 3), texto(208, y, "›", 8, 1), texto(216, y, b, 8, cor, 1, 3)]
    recs += [texto(136, 140, "Peso excessivo!", 8, 5), icone(232, 140, 0x2A),
             texto(16, 176, "A: trocar  ·  B: voltar", 8, 0),
             texto(16, 192, "Ação, você, é, não, ü? Equipe o anel para ganhar +2 de Magia.", 8, 1, 0, 28)]
    return 1, recs


def ui_menu_arte():
    """1.1.0: menu com os ícones próprios das interfaces novas (30–4D) e a arte dos personagens (registro 6): fita de sete
    ícones (um escolhido; o sétimo é o pergaminho de Missões, 1.1.1), dez ícones de ajustes, as duas caixas, as pontas da régua, um retrato, três figuras (uma
    apagada) e três rostinhos. Mais um código desconhecido (4E), que o Abalone não pode desenhar."""
    recs = [painel(8, 8, 112, 152, 0), painel(128, 8, 120, 152, 0), painel(8, 168, 240, 48, 3)]
    recs += [icone(16 + 16 * k, 176, (0x38 if k == 2 else 0x30) + k) for k in range(7)]
    recs += [icone(136 + 56 * (k % 2), 70 + 16 * (k // 2), 0x40 + k) for k in range(10)]
    recs += [icone(152, 70, 0x4A), icone(208, 70, 0x4B), icone(136, 152, 0x4C), icone(216, 152, 0x4D), icone(232, 176, 0x4E)]
    recs += [arte(144, 16, 48, 48, 0, 0)]
    recs += [arte(12, 14 + 48 * i, 24, 42, 1, i, 1 if i == 2 else 0) for i in range(3)]
    recs += [arte(96, 20 + 48 * i, 16, 16, 0, i + 1) for i in range(3)]
    recs += [texto(40, 18, "Crono", 8, 0), cursor(124, 60)]
    return 1, recs


def ui_combate():
    recs = [painel(48, 8, 160, 20, 3), texto(48, 14, "Cura dupla!", 8, 0, 2, 20),
            painel(8, 152, 80, 64, 2),
            texto(28, 160, "Ataque", 8, 2), texto(28, 176, "Técnica", 8, 0), texto(28, 192, "Item", 8, 0),
            cursor(16, 160),
            painel(96, 152, 152, 64, 0)]
    party = [("Crono", 122, 122, 18, 18, 100), ("Marle", 45, 98, 30, 40, 60), ("Lucca", 10, 80, 0, 36, 20)]
    for i, (nome, hp, mhp, mp, mmp, atb) in enumerate(party):
        y = 160 + i * 18
        recs += [texto(104, y, nome, 8, 2 if i == 0 else 0), texto(136, y, "%d" % hp, 8, 5 if hp * 4 < mhp else 0, 1, 4),
                 texto(172, y, "%d" % mp, 8, 0, 1, 3),
                 barra(144, y + 10, 52, hp, mhp, 0), barra(204, y + 2, 36, atb, 100, 2, 3), barra(204, y + 10, 36, mp, mmp, 1)]
    recs += [cursor(30, 96, 2), texto(76, 60, "128", 8, 5, 2, 4), texto(112, 120, "Desvio", 8, 3)]
    return 2, recs


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--saida", required=True)
    ap.add_argument("--real", action="append", default=[])
    a = ap.parse_args()
    from PIL import Image, ImageDraw
    out = Path(a.saida); out.mkdir(parents=True, exist_ok=True)
    if not a.real:
        for nome, cena, ui, par in [("dialogo", cena_campo, ui_dialogo, 1167), ("menu", cena_menu, ui_menu, 1167),
                                    ("combate", cena_combate, ui_combate, 1167), ("menu_arte", cena_menu, ui_menu_arte, 1167)]:
            d = out / nome; d.mkdir(exist_ok=True)
            seq = 100
            tela, recs = ui()
            (d / "ui").write_bytes(tui1(seq, LW, LH, tela, recs))
            (d / "frame").write_bytes(taf2(seq, cena(Image, ImageDraw), LW, LH, par))
            print(nome, "registros", len(recs), "tela", tela)
        d = out / "filtros"; d.mkdir(exist_ok=True)            # só o quadro: a carta dos filtros
        (d / "frame").write_bytes(taf2(100, cena_filtros(Image, ImageDraw), LW, LH, 1167))
        print("filtros", "quadro", LW, LH)
        d = out / "invalido"; d.mkdir(exist_ok=True)           # "ui" corrompido: o Abalone não desenha nada
        tela, recs = ui_dialogo()
        bom = tui1(100, LW, LH, tela, recs)
        (d / "ui").write_bytes(bom[:-3])
        (d / "frame").write_bytes(taf2(100, cena_campo(Image, ImageDraw), LW, LH, 1167))
        print("invalido", len(bom) - 3, "bytes")
    for spec in a.real:
        nome, resto = spec.split("=", 1)
        partes = resto.split(":")
        img = Image.open(partes[0]).convert("RGB")
        lw, lh = (int(v) for v in partes[1].split("x")) if len(partes) > 1 else (img.size[0] // 2, img.size[1] // 2)
        par = int(partes[2]) if len(partes) > 2 else 1000
        d = out / nome; d.mkdir(exist_ok=True)
        (d / "frame").write_bytes(taf2(7, img, lw, lh, par))
        if (d / "ui").exists(): (d / "ui").unlink()
        print(nome, img.size, (lw, lh), par)


if __name__ == "__main__":
    sys.exit(main())
