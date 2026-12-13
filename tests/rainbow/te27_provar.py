#!/usr/bin/env python3
"""te27_provar.py -- prova das falas novas do Crono falante (TE-27), perna a perna, com os dados do jogador.

Cada âncora é uma caixa de fala do jogo (local, objeto, pc, índice, história) depois da qual entra a página extra
"Crono: ...". A prova roda o motor de produção (TheRainbowShell) sem janela, SEMEADO no estado do cartucho do início
da perna da rota em que a caixa aparece (motor/tools/playthrough.py: o mesmo semear do `cmp`, `--scene --loadwram`), e
segue a rota até algumas pernas depois. Para cada âncora:
  1. LIGADO (só a linha dessa âncora no catálogo): a página extra aparece exatamente uma vez;
  2. os toques de A que a página extra consome são achados sozinhos: os A depois do que fecha a caixa no DESLIGADO
     até a caixa fechar no LIGADO ($0129 volta a 0);
  3. ESPERA = um jogador que fica na última página original até o mesmo quadro (a rota sem o A que fechava a caixa e
     sem os A do meio; o último fecha a caixa no mesmo quadro do LIGADO). EQUIVALÊNCIA: nos quadros
     comparados, o que o save grava (CT_SAVE_RECS) é igual em todos; logo depois de a caixa fechar só os bytes da
     caixa podem diferir; 300, 1000 e 2500 quadros depois só o cursor de linha da caixa ($0131, que o jogo zera ao
     abrir a próxima caixa e que o save não grava); e 2 quadros depois de a PRÓXIMA caixa fechar, o estado inteiro
     (CtScene, jogador, WRAM, VRAM) e o quadro do jogo são iguais. Na CtScene não se comparam sndElig/sndOrder fora
     de uso: a cópia da fila da trava do som (ct_vm.c) só é lida no quadro em que o jogo volta da trava, e as posições
     além de nobj/sndNq são lixo da pilha (a página extra roda código que deixa outra pilha);
  4. DESLIGADO (a mesma rota, opção desligada) tem de diferir do LIGADO em algum quadro: a comparação enxerga.
Uma vez só: a chave da caixa aparece uma única vez no registro da rota (CT_TE27_TRACE), conferido à parte.

Precisa de uma árvore do motor preparada (motor/tools/setup.py: build/ct.exe, ct_assets.dat) com os estados da rota
(`python3 tools/playthrough.py play <perna>` até a perna anterior à primeira âncora, em saves/playthrough/). Nada do
jogo vai para a saída além de estados/quadros em PASTA (temporária; não publicar). Uso (sempre python3 -I):
  python3 -I tests/rainbow/te27_provar.py --motor build/TheRainbowShell --raiz /tmp/te_setup \\
      --catalogo mods/idioma_textos/crono.txt --saida /tmp/te27p [--so C006,C016] [--processos 3]
"""
import argparse, hashlib, importlib.util, json, os, re, shutil, subprocess, sys, threading
from pathlib import Path

RAIZ = Path(__file__).resolve().parents[2]
A = 0x100
CAIXA = {0x0129, 0x0131, 0x0134, 0x0135, 0x0136, 0x0215}
RECS = [(0x2400, 0x5B0), (0x2C23, 0x33), (0x0400, 0x10), (0x0100, 0x10), (0x10000, 0x200), (0x027E, 2), (0x0290, 0x11),
        (0x2C7C, 0x1E)]  # o que o save grava (menu.c CT_SAVE_RECS), em deslocamentos da imagem de 128 KB

# Âncoras do capítulo 1 (13/12/2026): a perna da rota em que a caixa aparece e a última perna rodada (a cena tem de
# terminar antes do fim dela). As chaves (local, objeto, pc, índice, história) estão no catálogo.
ANCORAS = {
    "C001": ("01_wakeup", "02_downstairs"),
    "C004": ("03_kitchen", "06_marle"),
    "C005": ("06_marle", "06_marle"),
    "C008": ("08_candy", "10_demo"),
    "C009": ("10_demo", "11_gate"),
    "C010": ("11_gate", "11_gate"),
    "C012": ("12_after_her", "13_canyon"),
    "C016": ("15_forest_castle", "16_castle_in"),
    "C017": ("17_queen", "17_queen"),
    "C019": ("17_queen", "19_to_forest"),
    "C020": ("18_lucca", "18_lucca"),
    "C022": ("22_cathedral", "22_cathedral"),
    "C026": ("26_yakra", "27_castle_return"),
    "C028": ("27_castle_return", "28_castle_out"),
    "C030": ("30_arrest", "31_trial"),
    "C031": ("31_trial", "31_trial"),
    "C032": ("32_cell", "32_cell"),
    "C034": ("32_cell", "33_escape"),
    "C035": ("35_dragon_tank", "37_gate_2300"),
    "C036": ("36_castle_hall", "37_gate_2300"),
    "C037": ("37_gate_2300", "38_lab16"),
}
DEPOIS = (300, 1000, 2500)   # quadros depois de a caixa fechar no LIGADO: só $0131 pode diferir até a próxima caixa
CEDO = (2, 30)               # quadros logo depois: só os bytes da caixa podem diferir
# CtScene (ct_vm.c) como CtSceneSaveState a grava: deslocamentos de nobj e da cópia da fila da trava do som. Se o
# tamanho mudar, a prova para (é preciso refazer a tabela com `ptype /o struct CtScene` no gdb).
CENA = {22856: {"nobj": 12, "sndWait": 22544, "sndElig": 22584, "sndOrder": 22648, "sndNq": 22712, "sndPostResumeFreeze": 22720}}


def carregar_pt(raiz, tmp):
    os.environ["PT_TMP"] = str(tmp)
    Path(tmp).mkdir(parents=True, exist_ok=True)
    spec = importlib.util.spec_from_file_location("pt", Path(raiz) / "tools" / "playthrough.py")
    pt = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(pt)
    return pt


def regioes(n):
    s = n - 12 - 32 - 0x20000 - 8 - 0x10000
    return {"cabecalho": (0, 12), "cena": (12, 12 + s), "jogador": (12 + s, 44 + s), "wram": (44 + s, 44 + s + 0x20000),
            "vram": (44 + s + 0x20000 + 8, n)}


def fora_de_uso(x):
    """Posições da CtScene que o jogo não lê: a cópia da fila da trava do som (sndElig/sndOrder) só é lida no quadro em
    que o jogo volta da trava; fora dela é inteira lixo, e dentro dela só valem as primeiras nobj/sndNq posições."""
    s = int.from_bytes(x[8:12], "little")
    if s not in CENA: raise SystemExit("te27_provar: CtScene de %d bytes, tabela CENA desatualizada" % s)
    c = CENA[s]
    i32 = lambda o: int.from_bytes(x[12 + o:16 + o], "little", signed=True)
    travado = i32(c["sndWait"]) > 0 or i32(c["sndPostResumeFreeze"]) != 0
    ne = min(64, max(0, i32(c["nobj"]))) if travado else 0
    nq = min(64, max(0, i32(c["sndNq"]))) if travado else 0
    return set(range(c["sndElig"] + ne, c["sndElig"] + 64)) | set(range(c["sndOrder"] + nq, c["sndOrder"] + 64))


def comparar(x, y):
    if len(x) != len(y): return {"tamanho": [len(x), len(y)]}
    out = {}
    lixo = fora_de_uso(x) & fora_de_uso(y)
    for nome, (a, b) in regioes(len(x)).items():
        d = [i - a for i in range(a, b) if x[i] != y[i] and not (nome == "cena" and i - a in lixo)]
        if d: out[nome] = d
    return out


def save_de(x):
    w0 = regioes(len(x))["wram"][0]
    return b"".join(x[w0 + o:w0 + o + n] for o, n in RECS)


class Banco:
    def __init__(self, a):
        self.a = a
        self.saida = Path(a.saida); self.saida.mkdir(parents=True, exist_ok=True)
        self.pt = carregar_pt(a.raiz, self.saida / "pt")
        self.legs = self.pt.route()
        self.nomes = [l["name"] for l in self.legs]
        self.trava = threading.Lock()
        self.linhas = {}
        for l in Path(a.catalogo).read_text(encoding="utf-8").splitlines()[1:]:
            f = l.split("\t")
            if len(f) == 12: self.linhas[f[10]] = l

    def pad(self, primeira, ultima):
        out = []
        for k in range(self.nomes.index(primeira), self.nomes.index(ultima) + 1):
            for mk, n in self.legs[k]["pad"]: out += [mk] * n
        return out

    def semente(self, perna, pasta):
        """O estado do cartucho no início da perna, como o `cmp` semeia o motor (WRAM, VRAM, som, rampa de luz)."""
        i = self.nomes.index(perna)
        start = self.pt.start_of(self.legs, i)
        if start == "boot": return {"onde": ["--boot"], "env": {}, "primeiro": 0}
        with self.trava:
            w = self.pt.wram_of(start)
            lw = pasta / "seed.lakewram"
            lw.write_bytes(b"#lakewram\nRAM:131072:" + w)
            shutil.copy(os.path.join(self.pt.TMP, "seed.raw.vram"), pasta / "seed.raw.vram")
            fade = self.pt.seed_in_load_fade(start, w)
        loc = (w[0x100] | (w[0x101] << 8)) & 0x1FF
        env = {"CT_AUDIO_SEEDSTATE": start, "CT_SEED_VRAM": str(pasta / "seed.raw.vram"), "CT_AUDIO_LOCKSTEP": "1",
               "CT_WS_BATTLE_LEAD": "1"}
        if fade: env["CT_SEED_LOADFADE"] = "1"
        return {"onde": ["--scene", str(loc), "--loadwram", str(lw)], "env": env, "primeiro": self.pt.last_key(self.legs, i)}

    def rodar(self, nome, perna, fr, env_extra, estados=(), catalogo=None):
        work = self.saida / nome
        if work.exists(): shutil.rmtree(work)
        sess = work / "sess"; sess.mkdir(parents=True, mode=0o700)
        sem = self.semente(perna, work)
        host = subprocess.Popen(["sleep", "7200"])
        fim = len(fr)
        env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", CT_NOPACE="1",
                   CT_TE27_TRACE="1", CT_TE27_FRAME="1", TRS_SESSION_DIR=str(sess), TRS_HOST_PID=str(host.pid),
                   CT_FIELD_MEMMON="0129:1", CT_SHOTS=str(work / "s"),
                   CT_SHOTS_AT=",".join(map(str, sorted(set(estados) | {fim + 1}))), CT_SHOTS_EXIT="1",
                   CT_SRAM_FRESH="1", CT_SRAM=str(work / "port.srm"))
        for k in ("TRS_EMBEDDED", "TRS_UI_ABALONE", "TRS_CRONO_FALANTE", "TRS_CRONO_CATALOGO", "CT_MODS", "CT_TEXTO_JOGO",
                  "TRS_FRAME_NATIVO", "PT_TMP"):
            env.pop(k, None)
        env.update(sem["env"])
        if estados: env["CT_TE27_STATES"] = "%s:%s" % (work, ",".join(map(str, estados)))
        env.update(env_extra)
        if catalogo: env["TRS_CRONO_CATALOGO"] = catalogo
        pad = self.pacote(fr)
        ws = self.pt.walkscript(pad, sem["primeiro"]) if sem["primeiro"] else self.pt.walkscript(pad)
        (work / "walk.txt").write_text(ws)
        with open(work / "out.txt", "w") as fo, open(work / "err.txt", "w") as fe:
            rc = subprocess.run([self.a.motor, "--assets", self.a.dados] + sem["onde"] + ["--walkfile", str(work / "walk.txt")],
                                stdin=subprocess.DEVNULL, stdout=fo, stderr=fe, env=env, cwd=work,
                                timeout=self.a.limite).returncode
        host.kill()
        err = (work / "err.txt").read_text(errors="replace")
        paginas = [int(l.split()[1][1:]) for l in err.splitlines() if l.startswith("[te27-frame]")]
        fechou = []   # quadros em que $0129 volta a 0 (a caixa terminou de fechar)
        ant = None
        for l in (work / "out.txt").read_text(errors="replace").splitlines():
            m = re.match(r"fmemmon f(\d+) .*?\b0129=([0-9A-F]{2})", l)
            if m:
                v = int(m.group(2), 16)
                if v == 0 and ant not in (None, 0): fechou.append(int(m.group(1)))
                ant = v
        img = {q: hashlib.sha256((work / ("s_f%d.raw" % q)).read_bytes()).hexdigest()
               for q in estados if (work / ("s_f%d.raw" % q)).exists()}
        st = {q: work / ("st_f%d.state" % q) for q in estados if (work / ("st_f%d.state" % q)).exists()}
        return {"rc": rc, "paginas": paginas, "fechou": fechou, "img": img, "estados": st, "work": str(work)}

    @staticmethod
    def pacote(fr):
        pad = []
        for m in fr:
            if pad and pad[-1][0] == m: pad[-1][1] += 1
            else: pad.append([m, 1])
        return [tuple(x) for x in pad]


EMB = {"TRS_EMBEDDED": "1", "TRS_UI_ABALONE": "1"}


def prova(b, aid, res):
    perna, ultima = ANCORAS[aid]
    linha = b.linhas.get(aid)
    if not linha:
        res[aid] = {"ok": False, "linhas": ["%s: sem linha no catálogo" % aid]}; return
    cat = b.saida / ("cat_%s.txt" % aid)
    cat.write_text("TRSCRONO/1\n" + linha + "\n", encoding="utf-8")
    lig = dict(EMB, TRS_CRONO_FALANTE="1")
    P = b.pad(perna, ultima)
    # 1. LIGADO e DESLIGADO sem estados: a página, os fechamentos de caixa
    r1 = {}
    th = [threading.Thread(target=lambda n, e, c: r1.__setitem__(n, b.rodar("%s-%s0" % (aid, n), perna, P, e, catalogo=c)),
                           args=x) for x in (("LIGADO", lig, str(cat)), ("DESLIGADO", EMB, None))]
    for t in th: t.start()
    for t in th: t.join()
    L, D = r1["LIGADO"], r1["DESLIGADO"]
    linhas = []
    if L["rc"] != 0 or len(L["paginas"]) != 1 or D["paginas"]:
        res[aid] = {"ok": False, "linhas": ["%s: páginas LIGADO=%s DESLIGADO=%s rc=%s" % (aid, L["paginas"], D["paginas"], L["rc"])]}
        return
    pg = L["paginas"][0]
    fl = next((f for f in L["fechou"] if f > pg), None)       # a caixa com a página extra fecha
    fd = next((f for f in D["fechou"] if f > pg), None)        # a mesma caixa, sem a página (abre no mesmo quadro)
    if fl is None or fd is None or fd >= fl:
        res[aid] = {"ok": False, "linhas": ["%s: fechamento não achado (LIGADO %s, DESLIGADO %s)" % (aid, fl, fd)]}; return
    inicios = [k for k in range(pg, fl) if P[k] & A and not P[k - 1] & A]
    pD = max((k for k in inicios if k <= fd), default=None)     # o A que fecha a caixa sem a página
    toques = [k for k in inicios if pD is not None and k > pD]  # os A que a página extra consome (pular o texto, fechar)
    if not toques:
        res[aid] = {"ok": False, "linhas": ["%s: nenhum toque de A entre %s e %d" % (aid, pD, fl)]}; return
    # ESPERA: o jogador fica na última página original até o mesmo quadro: tira o A que a fechava (pD) e os A do meio;
    # o último toque fecha a caixa no mesmo quadro do LIGADO, e o resto da rota segue igual quadro a quadro.
    ESP = list(P)
    for k in [pD] + toques[:-1]:
        i = k
        while i < len(ESP) and ESP[i] & A: ESP[i] &= ~A; i += 1
    toque = toques
    cedo = [fl + d for d in CEDO if fl + d < len(P)]
    depois = [fl + d for d in DEPOIS if fl + d < len(P)]
    prox = next((f for f in L["fechou"] if f > fl + CEDO[-1]), None)   # a próxima caixa da rota terminou de fechar
    if prox is None:   # a rota não tem outra caixa depois: o último quadro da rota é o "final" (tudo igual)
        prox = len(P) - 4
    if len(depois) < 2 or prox + 2 >= len(P):
        res[aid] = {"ok": False, "linhas": ["%s: a rota acaba cedo demais depois da caixa (fecha %d, próxima %s, fim %d)" % (
            aid, fl, prox, len(P))]}; return
    final = prox + 2
    quadros = sorted(set(cedo + depois + [final]))
    r = {}
    th = [threading.Thread(target=lambda n, pad, e, c: r.__setitem__(n, b.rodar("%s-%s" % (aid, n), perna, pad, e,
                                                                              estados=quadros, catalogo=c)), args=x)
          for x in (("LIGADO", P, lig, str(cat)), ("ESPERA", ESP, EMB, None), ("DESLIGADO", P, EMB, None))]
    for t in th: t.start()
    for t in th: t.join()
    ok = r["LIGADO"]["rc"] == 0 and r["LIGADO"]["paginas"] == [pg] and not r["ESPERA"]["paginas"]
    linhas.append("%s (%s): página no quadro %d da perna; caixa fecha em %d (sem a página: %d); toques consumidos %s; "
                  "a próxima caixa fecha em %d" % (aid, perna, pg, fl, fd, toque, prox))
    viu = False
    for q in quadros:
        if not all(q in r[n]["estados"] for n in r):
            linhas.append("  quadro %d: sem estado (troca de local)" % q)
            if q >= final or q in depois: ok = False
            continue
        x, y, z = (r[n]["estados"][q].read_bytes() for n in ("LIGADO", "ESPERA", "DESLIGADO"))
        d = comparar(x, y)
        so_caixa = set(d) <= {"wram"} and all(i in CAIXA for i in d.get("wram", []))
        save_ok = save_de(x) == save_de(y)
        img_ok = r["LIGADO"]["img"].get(q) == r["ESPERA"]["img"].get(q) is not None
        dneg = sum(1 for i in range(min(len(x), len(z))) if x[i] != z[i])
        viu |= dneg > 0
        if q >= final: passou = save_ok and img_ok and not d                      # depois da próxima caixa: tudo igual
        elif q in depois: passou = save_ok and img_ok and (not d or d == {"wram": [0x0131]})
        else: passou = save_ok and (so_caixa or not d)
        ok &= passou
        linhas.append("  quadro %d: LIGADO=ESPERA %s | save igual %s | imagem igual %s | LIGADO x DESLIGADO %d bytes -> %s" % (
            q, "tudo igual" if not d else {k: ["%05X" % i for i in v[:6]] for k, v in d.items()}, save_ok, img_ok, dneg,
            "PASSOU" if passou else "FALHOU"))
    ok &= viu
    linhas.append("  controle: a comparação enxergou diferença no DESLIGADO: %s" % viu)
    res[aid] = {"ok": ok, "linhas": linhas, "pagina": pg, "fecha": fl, "toque": toque, "proxima": prox}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--motor", required=True)
    ap.add_argument("--raiz", required=True, help="árvore do motor preparada (build/ct.exe, estados da rota)")
    ap.add_argument("--dados", help="ct_assets.dat do jogador (padrão: o da raiz)")
    ap.add_argument("--catalogo", required=True)
    ap.add_argument("--saida", required=True)
    ap.add_argument("--so", default="")
    ap.add_argument("--processos", type=int, default=1, help="âncoras ao mesmo tempo (cada uma roda 3 motores)")
    ap.add_argument("--limite", type=int, default=3600)
    a = ap.parse_args()
    a.motor = os.path.abspath(a.motor)
    a.dados = os.path.abspath(a.dados or os.path.join(a.raiz, "ct_assets.dat"))
    b = Banco(a)
    ids = [x for x in a.so.split(",") if x] or list(ANCORAS)
    res = {}
    fila = list(ids)
    def trabalhador():
        while True:
            with b.trava:
                if not fila: return
                aid = fila.pop(0)
            try: prova(b, aid, res)
            except Exception as e: res[aid] = {"ok": False, "linhas": ["%s: erro %r" % (aid, e)]}
    th = [threading.Thread(target=trabalhador) for _ in range(max(1, a.processos))]
    for t in th: t.start()
    for t in th: t.join()
    total = 0
    for aid in ids:
        for l in res[aid]["linhas"]: print(l)
        total += res[aid]["ok"]
        print("%s -> %s" % (aid, "PASSOU" if res[aid]["ok"] else "FALHOU"))
    print("te27_provar: %d/%d âncoras" % (total, len(ids)))
    (Path(a.saida) / "resultado.json").write_text(json.dumps({k: {x: y for x, y in v.items() if x != "linhas"} | {"linhas": v["linhas"]}
                                                              for k, v in res.items()}, ensure_ascii=False, indent=1))
    sys.exit(0 if total == len(ids) else 1)


if __name__ == "__main__":
    main()
