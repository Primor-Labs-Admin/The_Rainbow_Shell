#!/usr/bin/env python3
"""te27_homologacao.py -- prova permanente do Crono falante (TE-27) no motor real, com os dados do jogador.

Roda o motor (TheRainbowShell) sem janela pela rota automática (motor/tools/playthrough/route.txt, a partir do
ligar) e confere, para cada âncora homologada:
  1. a página extra aparece uma vez, no quadro esperado (sonda CT_TE27_FRAME);
  2. EQUIVALÊNCIA: com a página extra (LIGADO) o jogo fica byte a byte igual ao de um jogador que espera o mesmo tempo
     na última página original (ESPERA: a rota sem os toques de A que a página extra consome). Compara o estado inteiro
     da cena (CtScene, jogador, 128 KB de WRAM, VRAM; sonda CT_TE27_STATES) e o quadro do jogo nos quadros pedidos; a
     parte que o save grava (CT_SAVE_RECS, menu.c) tem de ser igual em TODOS os quadros; o estado inteiro, nos quadros
     "depois" (os bytes da caixa $0129/$0131/$0134-36/$0215 só podem diferir enquanto a caixa fecha). DESLIGADO (a rota
     sem a opção) é o controle de que a comparação enxerga diferença;
  3. CONTROLES NEGATIVOS (no C003): desligado, valor 0, sem a interface Abalone, fora do Abalone, catálogo ausente,
     cabeçalho inválido, texto adulterado (1 letra), contexto divergente, id trocado, linha de caixa de escolha e linha
     duplicada: nenhuma página e estado/quadro iguais ao desligado;
  4. CARREGAR SAVE (opcional, --save): o slot 1 de um save do jogador antes do castelo de 600 d.C. (o
     2026-11-26_ctsave01_sequestro.srm do repositório privado) carregado pela tela de título, o mesmo caminho da rota, e
     a página do C018 volta; o arquivo do save não muda (é lido de uma cópia).

Nada do jogo vai para a saída além de estados/quadros em PASTA (temporária; não publicar). Uso (sempre python3 -I):
  python3 -I tests/rainbow/te27_homologacao.py --motor build/TheRainbowShell --dados .../ct_assets.dat \\
      --catalogo mods/idioma_textos/crono.txt --saida /tmp/te27h [--save saves/...sequestro.srm] [--so controles]
Tempo: ~25 min com 3 processos (o C018 fica no quadro 49.587 da rota).
"""
import argparse, hashlib, importlib.util, json, os, shutil, subprocess, sys, tempfile, threading
from pathlib import Path

RAIZ = Path(__file__).resolve().parents[2]
A = 0x100  # botão A no pad da rota

# Âncoras homologadas: quadro da página na rota (inglês, sem mods), índices do pad dos toques de A que a página extra
# consome (removidos em ESPERA) e quadros comparados (os primeiros pegam a caixa fechando; os "depois" exigem tudo igual).
ANCORAS = {
    "C003": {"pagina": 5296, "ultima": "07_merchant", "toques": [5434],
             "quadros": [5440, 5490, 5600, 7388, 11700], "depois": [5600, 7388, 11700]},
    "C011": {"pagina": 21715, "ultima": "15_forest_castle", "toques": [21884],
             "quadros": [21890, 21945, 22200, 24000, 28730, 32099], "depois": [21945, 22200, 24000, 28730, 32099]},
    "C018": {"pagina": 49587, "ultima": "20_forest_fights", "toques": [49745, 49785],
             "quadros": [49760, 49845, 50000, 52119, 54000], "depois": [50000, 52119, 54000]},
}
CAIXA = {0x0129, 0x0131, 0x0134, 0x0135, 0x0136, 0x0215}
RECS = [(0x2400, 0x5B0), (0x2C23, 0x33), (0x0400, 0x10), (0x0100, 0x10), (0x10000, 0x200), (0x027E, 2), (0x0290, 0x11),
        (0x2C7C, 0x1E)]  # o que o save grava (menu.c CT_SAVE_RECS), em deslocamentos da imagem de 128 KB


def carregar_rota():
    spec = importlib.util.spec_from_file_location("pt", RAIZ / "motor/tools/playthrough.py")
    pt = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(pt)
    return pt


class Banco:
    def __init__(self, a):
        self.a, self.pt = a, carregar_rota()
        self.legs = self.pt.route()
        self.nomes = [l["name"] for l in self.legs]
        self.saida = Path(a.saida)
        self.saida.mkdir(parents=True, exist_ok=True)

    def quadros_ate(self, ultima, primeira="00_newgame"):
        out = []
        for k in range(self.nomes.index(primeira), self.nomes.index(ultima) + 1):
            for mk, n in self.legs[k]["pad"]:
                out += [mk] * n
        return out

    def pacote(self, fr):
        pad = []
        for m in fr:
            if pad and pad[-1][0] == m: pad[-1][1] += 1
            else: pad.append([m, 1])
        return [tuple(x) for x in pad]

    def rodar(self, nome, fr, env_extra, fim, estados=(), quadros=(), sram=None):
        work = self.saida / nome
        if work.exists(): shutil.rmtree(work)
        sess = work / "sess"
        sess.mkdir(parents=True, mode=0o700)
        host = subprocess.Popen(["sleep", "7200"])
        env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", CT_NOPACE="1", CT_NOAUDIO="1",
                   CT_TE27_TRACE="1", CT_TE27_FRAME="1", TRS_SESSION_DIR=str(sess), TRS_HOST_PID=str(host.pid),
                   CT_SHOTS=str(work / "s"), CT_SHOTS_AT=",".join(map(str, sorted(set(quadros) | {fim + 1}))),
                   CT_SHOTS_EXIT="1")
        for k in ("TRS_EMBEDDED", "TRS_UI_ABALONE", "TRS_CRONO_FALANTE", "TRS_CRONO_CATALOGO", "CT_SRAM_FRESH",
                  "CT_MODS", "CT_TEXTO_JOGO", "TRS_FRAME_NATIVO"):
            env.pop(k, None)
        if sram:
            shutil.copy(sram, work / "s.srm"); os.chmod(work / "s.srm", 0o600); env["CT_SRAM"] = str(work / "s.srm")
        else:
            env["CT_SRAM_FRESH"] = "1"; env["CT_SRAM"] = str(work / "port.srm")
        if estados: env["CT_TE27_STATES"] = "%s:%s" % (work, ",".join(map(str, estados)))
        env.update({k: v for k, v in env_extra.items() if v is not None})
        for k, v in env_extra.items():
            if v is None: env.pop(k, None)
        with open(work / "out.txt", "w") as fo, open(work / "err.txt", "w") as fe:
            rc = subprocess.run([self.a.motor, "--assets", self.a.dados, "--boot", "--walkscript",
                                 self.pt.walkscript(self.pacote(fr))], stdin=subprocess.DEVNULL, stdout=fo, stderr=fe,
                                env=env, cwd=work, timeout=self.a.limite).returncode
        host.kill()
        err = (work / "err.txt").read_text(errors="replace")
        paginas = [int(l.split()[1][1:]) for l in err.splitlines() if l.startswith("[te27-frame]")]
        img = {q: hashlib.sha256((work / ("s_f%d.raw" % q)).read_bytes()).hexdigest()
               for q in quadros if (work / ("s_f%d.raw" % q)).exists()}
        st = {q: work / ("st_f%d.state" % q) for q in estados if (work / ("st_f%d.state" % q)).exists()}
        return {"rc": rc, "paginas": paginas, "img": img, "estados": st, "work": str(work)}


def regioes(n):
    s = n - 12 - 32 - 0x20000 - 8 - 0x10000
    return {"cabecalho": (0, 12), "cena": (12, 12 + s), "jogador": (12 + s, 44 + s), "wram": (44 + s, 44 + s + 0x20000),
            "vram": (44 + s + 0x20000 + 8, n)}


def comparar(x, y):
    if len(x) != len(y): return {"tamanho": [len(x), len(y)]}
    out = {}
    for nome, (a, b) in regioes(len(x)).items():
        d = [i - a for i in range(a, b) if x[i] != y[i]]
        if d: out[nome] = d
    return out


def save_de(x):
    w0 = regioes(len(x))["wram"][0]
    return b"".join(x[w0 + o:w0 + o + n] for o, n in RECS)


def so_linha(b, cat, aid):
    """Catálogo só com a linha da âncora: as outras falas do catálogo (capítulo 1, 13/12) também abririam páginas pela
    rota e consumiriam toques de A, tirando a rota do trilho antes da cena provada aqui."""
    linha = next(l for l in Path(cat).read_text(encoding="utf-8").splitlines() if "\t%s\t" % aid in l)
    pasta = b.saida / "catalogos"; pasta.mkdir(exist_ok=True)
    p = pasta / ("so_%s.txt" % aid)
    p.write_text("TRSCRONO/1\n" + linha + "\n", encoding="utf-8")
    return str(p)


def env_ligado(cat):
    return {"TRS_EMBEDDED": "1", "TRS_UI_ABALONE": "1", "TRS_CRONO_FALANTE": "1", "TRS_CRONO_CATALOGO": cat}


EMB = {"TRS_EMBEDDED": "1", "TRS_UI_ABALONE": "1"}


def prova_equivalencia(b, aid, cat, res):
    an = ANCORAS[aid]
    cat = so_linha(b, cat, aid)
    P = b.quadros_ate(an["ultima"])
    ESP = list(P)
    for k in an["toques"]:
        assert P[k] & A, "%s: o pad %d não tem A (rota mudou?)" % (aid, k)
        i = k
        while i < len(ESP) and ESP[i] & A: ESP[i] &= ~A; i += 1
    fim = max(an["quadros"])
    r = {}
    def um(nome, pad, env):
        r[nome] = b.rodar("%s-%s" % (aid, nome), pad, env, fim, estados=an["quadros"], quadros=an["quadros"])
    th = [threading.Thread(target=um, args=x) for x in
          (("LIGADO", P, env_ligado(cat)), ("ESPERA", ESP, EMB), ("DESLIGADO", P, EMB))]
    for t in th: t.start()
    for t in th: t.join()
    ok = r["LIGADO"]["rc"] == 0 and an["pagina"] in r["LIGADO"]["paginas"] and not r["ESPERA"]["paginas"]
    linhas = ["%s: página no quadro %s (esperado %d)" % (aid, r["LIGADO"]["paginas"], an["pagina"])]
    viu_diferenca = False
    for q in an["quadros"]:
        if not all(q in r[n]["estados"] for n in r):
            linhas.append("  quadro %d: sem estado (troca de local)" % q); continue
        x, y, z = (r[n]["estados"][q].read_bytes() for n in ("LIGADO", "ESPERA", "DESLIGADO"))
        d = comparar(x, y)
        so_caixa = set(d) <= {"wram"} and all(i in CAIXA for i in d.get("wram", []))
        save_ok = save_de(x) == save_de(y)
        img_ok = r["LIGADO"]["img"].get(q) == r["ESPERA"]["img"].get(q) is not None
        dneg = sum(1 for i in range(min(len(x), len(z))) if x[i] != z[i])
        viu_diferenca |= dneg > 0
        exige_tudo = q in an["depois"]
        passou = save_ok and img_ok and (not d if exige_tudo else so_caixa)
        ok &= passou
        linhas.append("  quadro %d: LIGADO=ESPERA %s | save igual %s | imagem igual %s | LIGADO x DESLIGADO %d bytes -> %s" % (
            q, "tudo igual" if not d else {k: ["%05X" % i for i in v[:8]] for k, v in d.items()}, save_ok, img_ok, dneg,
            "PASSOU" if passou else "FALHOU"))
    ok &= viu_diferenca
    linhas.append("  controle: a comparação enxergou diferença no DESLIGADO: %s" % viu_diferenca)
    res[aid] = {"ok": ok, "linhas": linhas}


def prova_controles(b, cat, res):
    cat = so_linha(b, cat, "C003")
    texto = Path(cat).read_text(encoding="utf-8")
    l003 = next(l for l in texto.splitlines() if "\tC003\t" in l)
    pasta = b.saida / "catalogos"; pasta.mkdir(exist_ok=True)
    def c(nome, txt):
        p = pasta / nome; p.write_text(txt, encoding="utf-8"); return str(p)
    f = l003.split("\t")
    adult = list(f); adult[11] = adult[11][:-1] + ("!" if adult[11][-1] != "!" else ".")
    hist = list(f); hist[8] = str(int(hist[8]) + 1)
    escolha = "03aae3fc10fd30bf\t2781\t439\t3\t432\t192\t3979776\t41\t6\t" + "af1b377d5cfe997225ffc708df1b798140d38274aa956ba10c131a59b87e7bf0\tC901\tTeste escolha.\n"
    casos = [
        ("ligado (controle positivo)", env_ligado(cat), 1),
        ("desligado, catálogo presente", dict(EMB, TRS_CRONO_CATALOGO=cat), 0),
        ("opção com valor 0", dict(env_ligado(cat), TRS_CRONO_FALANTE="0"), 0),
        ("sem a interface Abalone", dict(env_ligado(cat), TRS_UI_ABALONE="0"), 0),
        ("fora do Abalone", dict(env_ligado(cat), TRS_EMBEDDED=None), 0),
        ("catálogo ausente", env_ligado(str(pasta / "nao_existe.txt")), 0),
        ("cabeçalho inválido", env_ligado(c("cabecalho.txt", texto.replace("TRSCRONO/1", "TRSCRONO/2", 1))), 0),
        ("texto adulterado (1 letra)", env_ligado(c("adulterado.txt", texto.replace(l003, "\t".join(adult)))), 0),
        ("contexto divergente (história+1)", env_ligado(c("historia.txt", texto.replace(l003, "\t".join(hist)))), 0),
        ("id trocado", env_ligado(c("id.txt", texto.replace("\tC003\t", "\tC904\t"))), 0),
        ("linha de caixa de escolha", env_ligado(c("escolha.txt", texto + escolha)), 0),
        ("linha duplicada", env_ligado(c("duplicado.txt", texto + l003.replace("\tC003\t", "\tC909\t") + "\n")), 0),
    ]
    P = b.quadros_ate("04_to_fair")
    r = {}
    fila = list(enumerate(casos))
    def trabalhador():
        while True:
            try: i, (nome, env, esp) = fila.pop(0)
            except IndexError: return
            r[i] = b.rodar("ctl%02d" % i, P, env, 5600, estados=[5600], quadros=[5600])
    th = [threading.Thread(target=trabalhador) for _ in range(b.a.processos)]
    for t in th: t.start()
    for t in th: t.join()
    ref = r[1]
    ref_st = ref["estados"][5600].read_bytes()
    ok_total, linhas = True, []
    for i, (nome, env, esp) in enumerate(casos):
        x = r[i]
        npag = sum(1 for p in x["paginas"] if p == ANCORAS["C003"]["pagina"])
        igual = 5600 in x["estados"] and x["estados"][5600].read_bytes() == ref_st and x["img"].get(5600) == ref["img"].get(5600)
        passou = x["rc"] == 0 and npag == esp and (igual if esp == 0 else not igual)
        ok_total &= passou
        linhas.append("  %-34s páginas=%d (esperado %d) estado/quadro = desligado: %s -> %s" % (
            nome, npag, esp, igual, "PASSOU" if passou else "FALHOU"))
    res["controles"] = {"ok": ok_total, "linhas": linhas}


def prova_save(b, cat, save, res):
    cat = so_linha(b, cat, "C018")
    # o slot 1 do save (mapa-múndi de 600 d.C., em frente ao Cânion Truce, história 0C) carregado pela tela de título:
    # Start, Up (o cursor começa no save mais recente, o slot 2), A; o passeio do mapa começa no mesmo tique do mundo
    # em que a rota o começa (pad 1018 aqui = quadro 31.608 da rota), e as pernas 15 a 19 seguem iguais.
    antes = hashlib.sha256(Path(save).read_bytes()).hexdigest()
    pre = [0] * 300 + [8] * 2 + [0] * 150 + [0x10] * 2 + [0] * 48 + [A] * 2
    pre += [0] * (1018 - len(pre))
    k = b.nomes.index("14_canyon_out")
    linha2 = b.pt.expand("0:1,20:32,40:16,20:32,40:64,20:16,40:16,20:16,40:32,10:16,40:48,10:16,10:4,0:30,100:2,0:150")
    ow = []
    for mk, n in linha2: ow += [mk] * n
    pad = pre + ow + b.quadros_ate("19_to_forest", "15_forest_castle")
    esperado = ANCORAS["C018"]["pagina"] - (31608 - 1018)
    x = b.rodar("save-C018", pad[:esperado + 400], env_ligado(cat), esperado + 300, sram=save)
    depois = hashlib.sha256(Path(save).read_bytes()).hexdigest()
    ok = x["rc"] == 0 and x["paginas"] == [esperado] and antes == depois
    res["save"] = {"ok": ok, "linhas": ["  save carregado: página do C018 em %s (esperado [%d]); arquivo do save igual: %s -> %s" % (
        x["paginas"], esperado, antes == depois, "PASSOU" if ok else "FALHOU")]}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--motor", required=True)
    ap.add_argument("--dados", required=True, help="ct_assets.dat do jogador")
    ap.add_argument("--catalogo", required=True, help="crono.txt aprovado (TRSCRONO/1)")
    ap.add_argument("--saida", required=True, help="pasta de trabalho (estados e quadros do jogo: não publicar)")
    ap.add_argument("--save", help=".srm com o slot 1 antes do castelo (ctsave01_sequestro)")
    ap.add_argument("--so", choices=["equivalencia", "controles", "save"], action="append")
    ap.add_argument("--ancora", choices=sorted(ANCORAS), action="append")
    ap.add_argument("--processos", type=int, default=3)
    ap.add_argument("--limite", type=int, default=3600, help="segundos por execução do motor")
    a = ap.parse_args()
    b = Banco(a)
    so = set(a.so or ["equivalencia", "controles", "save"])
    res = {}
    if "equivalencia" in so:
        for aid in a.ancora or sorted(ANCORAS): prova_equivalencia(b, aid, a.catalogo, res)
    if "controles" in so: prova_controles(b, a.catalogo, res)
    if "save" in so and a.save: prova_save(b, a.catalogo, a.save, res)
    total = sum(1 for v in res.values() if v["ok"])
    for k, v in res.items():
        print("%s: %s" % (k, "PASSOU" if v["ok"] else "FALHOU"))
        for l in v["linhas"]: print(l)
    print("TE-27 homologação: %d de %d provas passaram" % (total, len(res)))
    (b.saida / "resultado.json").write_text(json.dumps({k: v for k, v in res.items()}, ensure_ascii=False, indent=1))
    sys.exit(0 if total == len(res) and res else 1)


if __name__ == "__main__":
    main()
