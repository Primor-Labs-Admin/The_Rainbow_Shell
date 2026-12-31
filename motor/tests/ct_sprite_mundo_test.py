"""Roda ct_sprite_mundo_test com uma folha sintética. Uso: python3 -I tests/ct_sprite_mundo_test.py EXE"""
import os, pathlib, struct, subprocess, sys, tempfile, zlib
def png(w, h, px):
    b = lambda t, d: struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
    linhas = b"".join(b"\0" + b"".join(px(x, y) for x in range(w)) for y in range(h))
    return b"\x89PNG\r\n\x1a\n" + b(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)) + b(b"IDAT", zlib.compress(linhas)) + b(b"IEND", b"")
BASE = "escala 4\ncelula 8 8 4 8\nfolha f.png\n"
TUDO = BASE + "".join(f"parado 0 {d} {3 * d}\nanda 0 {d} {3 * d + 1} 2 3\n" for d in range(4))
with tempfile.TemporaryDirectory() as t:
    p = pathlib.Path(t); (p / "f.png").write_bytes(png(96, 128, lambda x, y: bytes((y // 32 * 3 + x // 32, 0, 0, 255)))); ok = 0
    def rode(espera, texto=TUDO, pasta=str(p)):
        global ok
        (p / "mundo.txt").write_text(texto); env = dict(os.environ); env.pop("CT_SPRITES_MUNDO", None)
        if pasta is not None: env["CT_SPRITES_MUNDO"] = pasta
        r = subprocess.run([sys.argv[1]], env=env, capture_output=True, text=True, timeout=30)
        assert r.returncode == 0 and r.stdout.strip() == espera, (espera, texto, r.returncode, r.stdout, r.stderr); ok += 1
    rode("off 0", pasta=None); rode("off 0", pasta="")                       # desligado por padrão
    rode("on 1 0 0 0 0 0 0 | 0 3 6 9 | 4 4 4 5 5 5 4 | 4 4 3 3 | -1 -1 -1 | 3 3 3 3 3 3 3 3 4")
    EP = "quadro e35e 7\ncelula 24 32 12 16\nfolha f.png\nquadro e5ec 0\n"
    rode("on 1 0 0 0 0 0 0 | 0 3 6 9 | 4 4 4 5 5 5 4 | 4 4 3 3 | 7 0 -1 | 3 3 3 3 3 3 3 3 4", TUDO + EP)   # a Epoch, com célula própria
    rode("on 1 0 0 0 0 0 0 | 0 3 6 9 | 4 4 4 5 5 5 4 | 4 4 3 3 | -1 -1 -1 | 10 11 10 11 10 11 3 3 4", TUDO + "ocioso 0 10\n")   # a pose de espera
    rode("off 0", TUDO + "ocioso 0 11\n"); rode("off 0", TUDO + "ocioso 7 0\n")   # precisa de duas células; personagem inexistente
    rode("off 0", TUDO + "quadro e35e 12\n"); rode("off 0", TUDO + "quadro e35e 0\nquadro e35e 1\n"); rode("off 0", TUDO + "quadro 1e35e 0\n")
    rode("off 0", pasta=str(p / "nada")); rode("off 0", BASE)                # pasta ausente; nenhum personagem
    rode("off 0", TUDO.rsplit("\n", 2)[0] + "\n")                            # falta uma direção
    rode("off 0", TUDO.replace("escala 4", "escala 2")); rode("off 0", TUDO.replace("f.png", "../f.png"))
    rode("off 0", TUDO + "parado 7 0 0\n"); rode("off 0", TUDO + "anda 0 0 11 2 3\n"); rode("off 0", TUDO + "lixo\n")
    print("ct_sprite_mundo_test:", ok, "OK")
