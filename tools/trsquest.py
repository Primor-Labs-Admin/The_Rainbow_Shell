#!/usr/bin/env python3
"""trsquest: valida o rascunho de missões (formato trs-quest/1, docs/QUESTS.md).

    python3 -I tools/trsquest.py validar quests/pilotos [--estrito]

Confere só o que o formato exige, sem ROM e sem dados do jogo: verbos permitidos, chaves de texto que existem, flags
declaradas, itens declarados, missões das quais outra depende, limites de nome e de linha. Marcadores "A_DEFINIR_" são
escolhas que dependem do estudo no motor (sprite, efeito-base, grupo de inimigos, local simbólico): aparecem como
pendências; com --estrito viram erro (o pacote só vale quando não sobrar nenhum).
Sai com 0 se não houver erro. O motor ainda não lê esse formato (etapa B do plano).
"""
import json
import pathlib
import re
import sys

VERBOS = {"falar", "escolher", "flag", "se_flag", "se_tem", "dar_item", "tirar_item", "som", "lutar", "diario"}
CHAVES_PASSO = {
    "falar": {"falar"}, "escolher": {"escolher", "sim", "nao"}, "flag": {"flag"},
    "se_flag": {"se_flag", "entao", "senao"}, "se_tem": {"se_tem", "entao", "senao"},
    "dar_item": {"dar_item", "qtd"}, "tirar_item": {"tirar_item", "qtd"}, "som": {"som"},
    "lutar": {"lutar", "vitoria"}, "diario": {"diario"},
}
ID_RE = re.compile(r"^[a-z][a-z0-9_]{0,31}$")
NOME_MAX = 11      # letras do nome de item (mesmo limite prudente dos nomes de Techs)
LINHA_MAX = 52     # letras por linha de fala (separada por "|")
LINHAS_MAX = 6


class Rel:
    def __init__(self):
        self.erros, self.pend = [], []

    def e(self, q, m):
        self.erros.append("%s: %s" % (q, m))

    def p(self, q, m):
        self.pend.append("%s: %s" % (q, m))


def carregar(p):
    with open(p, encoding="utf-8") as f:
        return json.load(f)


def passos(lista, ctx, rel, q):
    if not isinstance(lista, list):
        rel.e(q, "lista de passos esperada")
        return
    for st in lista:
        if not isinstance(st, dict):
            rel.e(q, "passo não é objeto")
            continue
        verbo = next((k for k in st if k in VERBOS), None)
        if verbo is None:
            rel.e(q, "passo sem verbo conhecido: %s" % sorted(st))
            continue
        extra = set(st) - CHAVES_PASSO[verbo]
        if extra:
            rel.e(q, "chaves não permitidas em '%s': %s" % (verbo, sorted(extra)))
        if verbo == "falar":
            ctx["texto"](st["falar"], q)
        elif verbo == "escolher":
            ops = st["escolher"]
            if not (isinstance(ops, list) and len(ops) == 2):
                rel.e(q, "'escolher' pede 2 opções")
            else:
                for o in ops:
                    ctx["texto"](o, q)
            passos(st.get("sim", []), ctx, rel, q)
            passos(st.get("nao", []), ctx, rel, q)
        elif verbo == "flag":
            ctx["flag"](st["flag"], q)
        elif verbo == "se_flag":
            ctx["flag"](st["se_flag"], q)
            passos(st.get("entao", []), ctx, rel, q)
            passos(st.get("senao", []), ctx, rel, q)
        elif verbo == "se_tem":
            for it in st["se_tem"]:
                ctx["item"](it["item"] if isinstance(it, dict) else it, q)
            passos(st.get("entao", []), ctx, rel, q)
            passos(st.get("senao", []), ctx, rel, q)
        elif verbo in ("dar_item", "tirar_item"):
            ctx["item"](st[verbo], q)
            n = st.get("qtd", 1)
            if not (isinstance(n, int) and 1 <= n <= 99):
                rel.e(q, "qtd fora de 1..99")
        elif verbo == "som":
            if str(st["som"]).startswith("A_DEFINIR"):
                rel.p(q, "som: %s" % st["som"])
        elif verbo == "lutar":
            b = st["lutar"]
            if not isinstance(b, dict) or "base" not in b or "ajustes" not in b:
                rel.e(q, "'lutar' pede base e ajustes")
            else:
                if str(b["base"]).startswith("A_DEFINIR"):
                    rel.p(q, "grupo de inimigos: %s" % b["base"])
                for k in ("hp_x", "ataque_x", "defesa_x"):
                    v = b["ajustes"].get(k)
                    if not isinstance(v, (int, float)) or not 0.25 <= v <= 8:
                        rel.e(q, "ajuste %s fora de 0,25..8" % k)
            passos(st.get("vitoria", []), ctx, rel, q)
        elif verbo == "diario":
            v = st["diario"]
            if v != "concluida" and not re.fullmatch(r"passo:[1-9]", str(v)):
                rel.e(q, "diario: 'concluida' ou 'passo:N'")


def validar(pasta):
    pasta = pathlib.Path(pasta)
    rel = Rel()
    idx = carregar(pasta / "indice.json")
    textos = carregar(pasta / "textos" / "pt-BR.json")
    itens = carregar(pasta / "itens.json")
    if idx.get("formato") != "trs-quest-indice/1":
        rel.e("indice", "formato inesperado")
    ids_item = set()
    for it in itens.get("itens", []):
        i = it.get("id", "")
        if not ID_RE.match(i) or i in ids_item:
            rel.e("itens", "id inválido ou repetido: %r" % i)
        ids_item.add(i)
        for k in ("nome", "descricao"):
            if it.get(k) not in textos:
                rel.e("itens", "%s sem texto: %s" % (i, it.get(k)))
        nome = textos.get(it.get("nome"), "")
        if len(nome) > NOME_MAX:
            rel.e("itens", "nome de '%s' tem %d letras (máx %d): %s" % (i, len(nome), NOME_MAX, nome))
        if str(it.get("icone", "")).startswith("A_DEFINIR"):
            rel.p("itens", "%s: ícone" % i)
        if str(it.get("efeito_base", "")).startswith("A_DEFINIR"):
            rel.p("itens", "%s: efeito base" % i)
    usados_texto = set()
    todas = {**{m: idx["arquivos"][m] for m in idx.get("missoes", [])}, **{m: idx["arquivos"][m] for m in idx.get("segredos", [])}}
    flags_de = {}
    quests = {}
    for mid, arq in todas.items():
        quests[mid] = carregar(pasta / arq)
        flags_de[mid] = set(quests[mid].get("flags", []))
    for mid, q in quests.items():
        if q.get("formato") != "trs-quest/1" or q.get("id") != mid or not ID_RE.match(mid):
            rel.e(mid, "formato/id incorretos")
        decl = set(q.get("flags", []))
        scripts = set(q.get("scripts", {}))
        vistos = set()

        def txt(k, ctxq, _q=mid, _fala=True):
            usados_texto.add(k)
            if k not in textos:
                rel.e(_q, "chave de texto inexistente: %s" % k)
                return
            linhas = textos[k].split("|")
            if len(linhas) > LINHAS_MAX:
                rel.e(_q, "texto %s tem %d linhas (máx %d)" % (k, len(linhas), LINHAS_MAX))
            for ln in linhas if _fala else ():
                if len(ln) > LINHA_MAX:
                    rel.e(_q, "linha longa em %s (%d > %d): %s" % (k, len(ln), LINHA_MAX, ln))

        def flg(f, ctxq, _q=mid, _d=decl):
            if f not in _d:
                rel.e(_q, "flag não declarada: %s" % f)

        def itm(i, ctxq, _q=mid):
            if i not in ids_item:
                rel.e(_q, "item não declarado em itens.json: %s" % i)
        ctx = {"texto": txt, "flag": flg, "item": itm}
        txt(q.get("titulo"), None, _fala=False)
        d = q.get("diario", {})
        txt(d.get("dica"), None, _fala=False)
        for k in d.get("passos", []):
            txt(k, None, _fala=False)
        if d.get("texto_final"):
            txt(d["texto_final"], None, _fala=False)
        for dep in q.get("requer", {}).get("missoes", []):
            if dep not in quests:
                rel.e(mid, "depende de missão que não existe: %s" % dep)
        for dep, fl in q.get("requer", {}).get("flags_de", {}).items():
            for f in fl:
                if dep in flags_de and f not in flags_de[dep]:
                    rel.e(mid, "flag %s não existe em %s" % (f, dep))
        if str(q.get("requer", {}).get("historia_minima", "")).startswith("A_CONFERIR"):
            rel.p(mid, "ponto da história: %s" % q["requer"]["historia_minima"])
        for loc in q.get("locais", []):
            rel.p(mid, "local simbólico a resolver no motor: %s" % loc["local"])
            for a in loc.get("atores", []):
                if a["id"] in vistos or not ID_RE.match(a["id"]):
                    rel.e(mid, "ator repetido ou id inválido: %s" % a["id"])
                vistos.add(a["id"])
                if a.get("script") not in scripts:
                    rel.e(mid, "ator %s sem script %s" % (a["id"], a.get("script")))
                if str(a.get("sprite", "")).startswith("A_DEFINIR"):
                    rel.p(mid, "sprite de %s: %s" % (a["id"], a["sprite"]))
        for sn, lista in q.get("scripts", {}).items():
            passos(lista, ctx, rel, "%s/%s" % (mid, sn))
        for r in q.get("recompensas", []):
            itm(r["item"], None)
    for k in textos:
        if k not in usados_texto and not k.startswith("item.") and k != "q.sim" and k != "q.nao":
            rel.e("textos", "texto sem uso: %s" % k)
    return rel


def main(argv):
    if len(argv) < 3 or argv[1] != "validar":
        print(__doc__)
        return 2
    rel = validar(argv[2])
    estrito = "--estrito" in argv
    for m in rel.erros:
        print("ERRO", m)
    pend = sorted(set(rel.pend))
    for m in pend:
        print("PENDENTE", m)
    if estrito and pend:
        print("%d pendência(s) em modo estrito" % len(pend))
        return 1
    print("%s: %d erro(s), %d pendência(s)" % ("OK" if not rel.erros else "FALHOU", len(rel.erros), len(pend)))
    return 1 if rel.erros else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
