#!/usr/bin/env python3
"""Testes sintéticos do validador de missões (sem ROM, sem dados do jogo)."""
import copy, importlib.util, json, pathlib, shutil, tempfile, unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("trsquest", ROOT / "tools" / "trsquest.py")
tq = importlib.util.module_from_spec(spec)
spec.loader.exec_module(tq)
PILOTOS = ROOT / "quests" / "pilotos"


class Tests(unittest.TestCase):
    def copia(self):
        d = tempfile.TemporaryDirectory()
        self.addCleanup(d.cleanup)
        p = pathlib.Path(d.name) / "q"
        shutil.copytree(PILOTOS, p)
        return p

    def edita(self, p, arq, f):
        c = p / arq
        o = json.loads(c.read_text(encoding="utf-8"))
        f(o)
        c.write_text(json.dumps(o, ensure_ascii=False), encoding="utf-8")

    def test_pilotos_sem_erro(self):
        r = tq.validar(PILOTOS)
        self.assertEqual(r.erros, [])
        self.assertTrue(r.pend)  # ainda há marcadores A_DEFINIR (dependem do motor)

    def test_seis_missoes_mais_a_de_1999(self):
        idx = json.loads((PILOTOS / "indice.json").read_text(encoding="utf-8"))
        self.assertEqual(len(idx["missoes"]) + len(idx["segredos"]), 7)
        self.assertIn("lanterna_de_truce", idx["missoes"])
        self.assertEqual(len(idx["segredos"]), 3)

    def test_texto_inexistente(self):
        p = self.copia()
        self.edita(p, "caldo_zenaide.quest.json", lambda o: o["scripts"]["zenaide"].insert(0, {"falar": "nao.existe"}))
        self.assertTrue(any("nao.existe" in e for e in tq.validar(p).erros))

    def test_flag_nao_declarada(self):
        p = self.copia()
        self.edita(p, "caldo_zenaide.quest.json", lambda o: o["scripts"]["pimenta"].append({"flag": "fantasma"}))
        self.assertTrue(any("fantasma" in e for e in tq.validar(p).erros))

    def test_verbo_desconhecido(self):
        p = self.copia()
        self.edita(p, "caldo_zenaide.quest.json", lambda o: o["scripts"]["pimenta"].append({"teletransportar": 1}))
        self.assertTrue(any("verbo" in e for e in tq.validar(p).erros))

    def test_item_nao_declarado(self):
        p = self.copia()
        self.edita(p, "caldo_zenaide.quest.json", lambda o: o["scripts"]["pimenta"].append({"dar_item": "espada_lendaria"}))
        self.assertTrue(any("espada_lendaria" in e for e in tq.validar(p).erros))

    def test_nome_de_item_longo(self):
        p = self.copia()
        tx = json.loads((p / "textos/pt-BR.json").read_text(encoding="utf-8"))
        tx["item.caldo.nome"] = "Caldo de Truce Muito Longo"
        (p / "textos/pt-BR.json").write_text(json.dumps(tx, ensure_ascii=False), encoding="utf-8")
        self.assertTrue(any("letras" in e for e in tq.validar(p).erros))

    def test_chefe_com_ajuste_absurdo(self):
        p = self.copia()
        def f(o):
            o["scripts"]["eco"][-1]["lutar"]["ajustes"]["hp_x"] = 99
        self.edita(p, "segredo_eco_do_guarda.quest.json", f)
        self.assertTrue(any("hp_x" in e for e in tq.validar(p).erros))

    def test_dependencia_inexistente(self):
        p = self.copia()
        self.edita(p, "segredo_o_remetente.quest.json", lambda o: o["requer"]["missoes"].append("nao_existe"))
        self.assertTrue(any("nao_existe" in e for e in tq.validar(p).erros))

    def test_estrito_falha_com_pendencia(self):
        self.assertEqual(tq.main(["x", "validar", str(PILOTOS), "--estrito"]), 1)

    def test_sem_bytes_do_jogo(self):
        for f in PILOTOS.rglob("*"):
            if f.is_file():
                self.assertIn(f.suffix, {".json", ".md"})


if __name__ == "__main__":
    unittest.main()
