import importlib.util
import io
import json
import tempfile
import threading
import unittest
import urllib.request
import urllib.error
from http.server import ThreadingHTTPServer
from pathlib import Path

TOOLS = Path(__file__).resolve().parents[1] / "tools"
spec = importlib.util.spec_from_file_location("lab", TOOLS / "sprite_lab.py")
lab = importlib.util.module_from_spec(spec)
spec.loader.exec_module(lab)
cs = lab.cs

# Paleta sintética (nada do jogo): 0 transparente, 1..12 cores inventadas.
PAL = [(0, 0, 0)] + [(20 * i, 255 - 20 * i, 40 * (i % 5)) for i in range(1, 13)] + [(0, 0, 0)] * 3


def rgba(w, h, cor=(0, 0, 0, 0)):
    return [w, h, bytearray(bytes(cor) * (w * h))]


def png_bytes(im):
    return lab.codifica_png_rgba(im[0], im[1], bytes(im[2]))


class LabTest(unittest.TestCase):
    def setUp(self):
        t = tempfile.TemporaryDirectory()
        self.addCleanup(t.cleanup)
        self.dados = str(Path(t.name) / "dados")
        d = Path(self.dados) / "sprites" / "folhas"
        d.mkdir(parents=True)
        px = bytes((x // 8 + y // 8) % 13 for y in range(32) for x in range(128))
        cs.png_escreve(str(d / "teste.png"), 128, 32, px, PAL)
        self.px0 = px

    def meu(self, size=(16, 16), cor=(20, 235, 0, 255)):
        return png_bytes(rgba(size[0], size[1], cor))

    def test_usar_registra_e_gera_mod(self):
        troca = lab.usar(self.dados, "teste", self.meu(), (8, 8, 16, 16))
        self.assertEqual(troca["regiao"], [8, 8, 16, 16])
        mod = Path(self.dados) / "mods" / "meus_sprites"
        m = json.loads((mod / "mod.json").read_text())
        self.assertEqual(m["options"][1]["sprites"], "sprites")
        w, h, px, _ = cs.png_le(str(mod / "sprites/folhas/teste.png"))
        self.assertEqual((w, h), (128, 32))
        mudados = [i for i, v in enumerate(px) if v != cs.MANTER]
        self.assertTrue(mudados)
        for i in mudados:                       # só dentro da região
            self.assertTrue(8 <= i % 128 < 24 and 8 <= i // 128 < 24)
        self.assertEqual(len(lab.le_registro(self.dados)["trocas"]), 1)

    def test_original_intocado(self):
        lab.usar(self.dados, "teste", self.meu(), (0, 0, 16, 16))
        _, _, px, _ = cs.png_le(str(Path(self.dados) / "sprites/folhas/teste.png"))
        self.assertEqual(px, self.px0)

    def test_desfazer_remove_mod(self):
        t = lab.usar(self.dados, "teste", self.meu(), (0, 0, 16, 16))
        lab.desfazer(self.dados, t["id"])
        self.assertFalse((Path(self.dados) / "mods" / "meus_sprites").exists())
        self.assertEqual(lab.le_registro(self.dados)["trocas"], [])

    def test_duas_trocas_compoem(self):
        a = lab.usar(self.dados, "teste", self.meu(cor=(20, 235, 0, 255)), (0, 0, 16, 16))
        lab.usar(self.dados, "teste", self.meu(cor=(240, 15, 160, 255)), (32, 0, 16, 16))
        mod = Path(self.dados) / "mods" / "meus_sprites/sprites/folhas/teste.png"
        _, _, px, _ = cs.png_le(str(mod))
        self.assertNotEqual(px[0], cs.MANTER)
        self.assertNotEqual(px[32], cs.MANTER)
        lab.desfazer(self.dados, a["id"])
        _, _, px, _ = cs.png_le(str(mod))
        self.assertEqual(px[0], cs.MANTER)
        self.assertNotEqual(px[32], cs.MANTER)

    def test_cor_mais_proxima_e_transparencia(self):
        im = rgba(16, 16)
        im[2][0:4] = bytes((PAL[3][0], PAL[3][1], PAL[3][2], 255))
        idx, _, _ = lab.quantiza((16, 16, bytes(im[2])), PAL)
        self.assertEqual(idx[0], 3)
        self.assertEqual(sum(1 for v in idx if v), 1)

    def test_redimensiona_caber(self):
        lab.usar(self.dados, "teste", self.meu(size=(64, 64)), (0, 0, 16, 16))
        a, d, rel = lab.previa(self.dados, "teste", self.meu(size=(5, 9)), (0, 0, 16, 16))
        self.assertEqual(rel["tamanho_folha"], [128, 32])

    def test_decodifica_png_indexado_e_cinza(self):
        w, h, px = lab.decodifica_png(open(str(Path(self.dados) / "sprites/folhas/teste.png"), "rb").read())
        self.assertEqual((w, h), (128, 32))
        self.assertEqual(px[3], 0)                          # índice 0 é transparente (tRNS)
        self.assertEqual(tuple(px[4 * 8:4 * 8 + 4]), PAL[1] + (255,))

    def test_recusa_entrelacado(self):
        b = bytearray(self.meu())
        b[28] = 1                                           # IHDR: método de entrelaçamento
        with self.assertRaises(lab.Recusa):
            lab.decodifica_png(bytes(b))

    def _cria_sprite_sintetico(self):
        """Um sprite inventado (nada do jogo): 2 blocos na folha, 2 quadros, 1 animação de 2 passos."""
        import struct
        d = Path(self.dados)
        px = bytearray(128 * 8)
        for y in range(8):
            for x in range(8):
                px[y * 128 + x] = 3                         # bloco 0: cor 3
                px[y * 128 + 8 + x] = 5 if x < 4 else 0     # bloco 1: cor 5 na metade esquerda
        cs.png_escreve(str(d / "sprites/folhas/sint.png"), 128, 8, bytes(px), PAL)
        pal = b"".join(bytes(c) for c in PAL)
        tiles = bytes([3] * 64) + bytes((5 if x < 4 else 0) for y in range(8) for x in range(8))
        quadros = b""
        for q in range(2):
            chips = [0 if q == 0 else 1] + [0x7FF] * 15      # só a primeira peça desenha (as outras estão fora)
            quadros += struct.pack("<16H", *chips) + bytes([0, 0, 16, 0, 0, 16, 16, 16])
        blob = bytes([0, 2]) + struct.pack("<H", 2) + pal + tiles + quadros
        entradas = [(cs.T_SPRITE, 0, blob)]
        off = 12 + 16 * len(entradas)
        cab = b"CTAS" + struct.pack("<II", 1, len(entradas))
        corpo = b""
        for t, i, b in entradas:
            cab += struct.pack("<IIII", t, i, off + len(corpo), len(b))
            corpo += b
        (d / "ct_assets.dat").write_bytes(cab + corpo)
        man = {"versao": 1, "folhas": [], "sprites": [{"id": 0, "nome": "sint", "folha": "sint", "quadros": 2,
               "animacoes": [[{"U": 0, "D": 0, "L": 0, "R": 0, "espera": 3}, {"U": 1, "D": 1, "L": 1, "R": 1, "espera": 5}]]}]}
        (d / "sprites/manifesto.json").write_text(json.dumps(man))

    def test_animacao_original_e_alterada(self):
        self._cria_sprite_sintetico()
        self.assertEqual(lab.lista_sprites(self.dados)[0]["alterado"], False)
        a = lab.animacao(self.dados, 0, 0, "D", "original")
        self.assertEqual([(q["quadro"], q["espera"]) for q in a["quadros"]], [(0, 3), (1, 5)])
        w, h, rgba = lab.decodifica_png(__import__("base64").b64decode(a["quadros"][0]["png"]))
        self.assertEqual((w, h), (a["largura"], a["altura"]))
        self.assertEqual(tuple(rgba[0:4]), PAL[3] + (255,))          # quadro 0 = bloco cor 3
        lab.usar(self.dados, "sint", self.meu((8, 8), (PAL[7][0], PAL[7][1], PAL[7][2], 255)), (0, 0, 8, 8))
        self.assertTrue(lab.lista_sprites(self.dados)[0]["alterado"])
        o = lab.animacao(self.dados, 0, 0, "D", "original")["quadros"][0]["png"]
        n = lab.animacao(self.dados, 0, 0, "D", "atual")["quadros"][0]["png"]
        self.assertEqual(o, a["quadros"][0]["png"])                  # o original não muda
        self.assertNotEqual(o, n)                                    # a troca aparece na animação
        for ruim in [(9, 0, "D", "atual"), (0, 5, "D", "atual"), (0, 0, "X", "atual"), (0, 0, "D", "outro")]:
            with self.assertRaises(lab.Recusa):
                lab.animacao(self.dados, *ruim)

    def test_recusas(self):
        casos = [(b"nao e png", (0, 0, 16, 16), "caber", "PNG"),
                 (self.meu(), (3, 0, 16, 16), "caber", "8x8"),
                 (self.meu(), (120, 0, 16, 16), "caber", "sai da folha"),
                 (self.meu((8, 8)), (0, 0, 16, 16), "exato", "exato"),
                 (self.meu(cor=(0, 0, 0, 0)), (0, 0, 16, 16), "caber", "transparente")]
        for corpo, reg, modo, trecho in casos:
            with self.assertRaisesRegex(lab.Recusa, trecho):
                lab.usar(self.dados, "teste", corpo, reg, modo)
        with self.assertRaisesRegex(lab.Recusa, "não existe"):
            lab.usar(self.dados, "../x", self.meu(), None)
        self.assertEqual(lab.le_registro(self.dados)["trocas"], [])

    def test_servidor(self):
        token = "tk"
        porta = 0
        srv = ThreadingHTTPServer(("127.0.0.1", 0), lab.faz_handler(self.dados, None, token, 0))
        porta = srv.server_address[1]
        srv.RequestHandlerClass = lab.faz_handler(self.dados, None, token, porta)
        threading.Thread(target=srv.serve_forever, daemon=True).start()
        self.addCleanup(srv.shutdown)
        base = "http://127.0.0.1:%d" % porta

        def req(path, body=None, tok=token):
            r = urllib.request.Request(base + path, data=body, method="POST" if body is not None else "GET",
                                       headers={"X-Token": tok})
            try:
                with urllib.request.urlopen(r) as f:
                    return f.status, f.read()
            except urllib.error.HTTPError as e:
                return e.code, e.read()
        self.assertEqual(req("/api/folhas", tok="errado")[0], 403)
        self.assertEqual(json.loads(req("/api/folhas")[1])["folhas"][0]["nome"], "teste")
        c, b = req("/api/previa?folha=teste&regiao=0,0,16,16", self.meu())
        self.assertEqual(c, 200)
        self.assertGreater(json.loads(b)["relatorio"]["pixels_novos"], 0)
        c, b = req("/api/usar?folha=teste&regiao=0,0,16,16", self.meu())
        self.assertEqual(c, 200)
        tid = json.loads(b)["troca"]["id"]
        self.assertEqual(req("/folha/teste.png")[0], 200)
        c, b = req("/api/usar?folha=teste&regiao=1,0,16,16", self.meu())
        self.assertEqual(c, 400)
        self.assertEqual(req("/api/desfazer?id=" + tid, b"")[0], 200)
        self.assertEqual(json.loads(req("/api/trocas")[1])["trocas"], [])
        self.assertEqual(req("/")[0], 200)


if __name__ == "__main__":
    unittest.main()
