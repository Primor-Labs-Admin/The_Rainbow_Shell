#!/usr/bin/env python3
"""DEV09 -- regressão REAL dos 15 recursos mostrados na DEV08 (+ a derrota em combate), no pacote Linux, com o Abalone
de verdade.

Não é prova sintética: abre o pacote numa casa de teste vazia, roda o JOGAR num X (Xvfb), aperta as teclas pelo X
(xdotool, como um jogador) e confere o efeito nos arquivos que o próprio jogo escreve: o quadro (TAF2) e a interface
(TUI1) da sessão em /dev/shm, os saves, os registros e os módulos instalados. Cada item sai PASSOU, FALHOU ou NÃO
RODOU, com a evidência e uma captura de tela. Vale como trava contra regressão; não substitui a homologação do
produtor no hardware dele.

Uso (fora do repositório; nada do jogo é copiado para o repositório):
  python3 -I tests/rainbow/dev09_regressao_real.py --pacote PACOTE.tar.gz --srm SAVE.srm --saida PASTA \
      (--dados PASTA_DE_DADOS_PRONTA | --rom ROM.sfc) [--display :99] [--pulse unix:/caminho/native]

  --dados copia uma pasta de dados já preparada (sem saves): o item 2 (preparação) fica NÃO RODOU.
  --rom   põe a ROM na pasta local do jogo e prepara pela tela, como o jogador (10 a 30 min): o item 2 roda.
  --srm   save de origem com: slot 1 em campo e slot 2 no mapa-múndi (o minimapa só existe lá). Só lido; a importação
          trabalha numa cópia dentro da casa de teste. O item 16 anda do slot 1 (mapa-múndi de 600 d.C., ao lado da
          Floresta de Guardia e do Cânion Truce) até os inimigos da floresta.
  --so-derrota  roda só o item 16 (precisa de --dados): importa a origem 1 e perde a luta; serve de controle rápido.
Item 16 (derrota): o Abalone é reaberto com CT_BATTLE_PCHP=1 (gancho de teste do motor, inerte sem a variável: a
equipe entra na luta com 1 de vida); confere que o motor segue vivo na espera da derrota, que o botão escurece a tela
(brilho do TUI1 até perto de 0) e que o jogo volta ao título rodando. Achado na DEV09: com a tela 16:9 o motor fechava
("buffer overflow detected", código 6) na espera da derrota.
Precisa: Xvfb no DISPLAY dado, um gerenciador de janelas, xdotool, ImageMagick (import), Python com Pillow.
"""
import argparse, hashlib, json, os, re, shutil, signal, struct, subprocess, sys, tarfile, time
from pathlib import Path

RAIZ = Path(__file__).resolve().parents[2]
NOME_GODOT = "The Rainbow Shell"
MODULOS_DEV08 = ["ajustes_mapas", "apresentacao_widescreen", "efeitos_video", "idioma_interface", "idioma_ptbr_nativo",
                 "janelas_transparentes", "magias_rapidas", "menus_amplos", "modo_25d", "objetos_laterais",
                 "regras_cenario", "regras_sequencias", "temporizacao", "voz_ayla", "voz_crono", "voz_duplas",
                 "voz_frog", "voz_lucca", "voz_magus", "voz_marle", "voz_robo"]
ABAS = ["Equipar", "Itens", "Técnicas", "Ajustes", "Grupo", "Salvar"]
BORDA_MINIMAPA = (85, 166, 171)                       # motor/src/ct_te_minimap.h
TELA_CAMPO, TELA_MENU = 0, 1

ITENS = [
    (1, "JOGAR abre o Abalone"), (2, "Preparação dos dados a partir da ROM"), (3, "Instalação automática dos módulos"),
    (4, "Novo jogo"), (5, "Importar save (.srm)"), (6, "Carregar o jogo importado"), (7, "Salvar no jogo (convencional)"),
    (8, "Cópias de segurança"), (9, "Diálogo traduzido"), (10, "Tela ampla real"), (11, "Janelas transparentes"),
    (12, "Menu moderno do jogo"), (13, "Minimapa"), (14, "Sair para o Abalone"), (15, "Vozes R14.5"),
    (16, "Derrota em combate (fim de jogo)"),
]


class Teste:
    def __init__(self, a):
        self.a = a
        self.saida = Path(a.saida).resolve()
        if self.saida.exists() and any(self.saida.iterdir()):
            sys.exit("a pasta de saída precisa estar vazia: " + str(self.saida))
        self.saida.mkdir(parents=True, exist_ok=True)
        self.casa = self.saida / "casa"
        self.telas = self.saida / "telas"; self.telas.mkdir()
        self.res = {}
        self.na_tela_jogar = False
        self.jogo = None
        self.proc = None
        self.t_jogo = 0.0

    # ---- registro
    def marca(self, n, estado, evid, tela=None):
        anterior = self.res.get(n)
        if anterior and anterior[0] == "FALHOU" and estado == "PASSOU":
            return                                       # uma falha não é apagada por um acerto depois
        self.res[n] = (estado, evid, tela)
        print(f"[{n:2d}] {estado:9s} {dict(ITENS)[n]}: {evid}", flush=True)

    def confere(self, n, cond, evid_ok, evid_falha, tela=None):
        self.marca(n, "PASSOU" if cond else "FALHOU", evid_ok if cond else evid_falha, tela)
        return cond

    # ---- X
    def env(self, extra=None):
        e = {k: v for k, v in os.environ.items() if not k.startswith(("XDG_", "TRS_", "CT_"))}
        if extra: e.update(extra)
        rt = self.saida / "xdgrt"; rt.mkdir(exist_ok=True); os.chmod(rt, 0o700)
        e.update({"HOME": str(self.casa), "DISPLAY": self.a.display, "XDG_RUNTIME_DIR": str(rt), "TRS_SEM_DIALOGO": "1"})
        if self.a.pulse: e["PULSE_SERVER"] = self.a.pulse
        return e

    def segura(self, k, seg):
        subprocess.run(["xdotool", "keydown", k], env=self.env(), check=False); time.sleep(seg)
        subprocess.run(["xdotool", "keyup", k], env=self.env(), check=False); time.sleep(0.3)

    def tecla(self, k, espera=0.4):
        subprocess.run(["xdotool", "keydown", k], env=self.env(), check=False); time.sleep(0.08)
        subprocess.run(["xdotool", "keyup", k], env=self.env(), check=False); time.sleep(espera)

    def teclas(self, *seq):
        for k in seq:
            if isinstance(k, (int, float)): time.sleep(k)
            else: self.tecla(k)

    def tela(self, nome):
        p = self.telas / (nome + ".png")
        subprocess.run(["import", "-display", self.a.display, "-window", "root", str(p)], check=False,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        return p if p.exists() else None

    @staticmethod
    def variada(png):
        from PIL import Image, ImageStat
        if not png: return False
        st = ImageStat.Stat(Image.open(png).convert("L"))
        return st.stddev[0] > 8.0

    # ---- processos e sessão
    def pids(self, trecho):
        r = subprocess.run(["pgrep", "-f", trecho], capture_output=True, text=True)
        return [int(x) for x in r.stdout.split()]

    def godot_vivo(self): return bool(self.pids(str(self.jogo / "runtime" / "godot")))
    def motor_vivo(self): return bool(self.pids(str(self.jogo / "motor" / "TheRainbowShell-motor")))

    def sessao(self):
        melhores = []
        for d in Path("/dev/shm").glob(".trs-session-*"):
            try:
                if d.stat().st_uid == os.getuid() and d.stat().st_mtime >= self.t_jogo - 1: melhores.append(d)
            except FileNotFoundError:
                pass
        return max(melhores, key=lambda d: d.stat().st_mtime) if melhores else None

    def ui(self):
        s = self.sessao()
        if not s or not (s / "ui").exists(): return None
        try: b = (s / "ui").read_bytes()
        except FileNotFoundError: return None
        if len(b) < 24 or b[:4] != b"TUI1": return None
        n = struct.unpack_from("<H", b, 14)[0]; p = 24; recs = []
        for _ in range(n):
            if p + 20 > len(b): return None
            t, a, c1, c2, x, y, w, h, v1, v2, ln = struct.unpack_from("<BBBBhhhhHHH", b, p)
            recs.append({"t": t, "a": a, "b": c1, "c": c2, "x": x, "y": y, "w": w, "h": h,
                         "txt": b[p + 20:p + 20 + ln].decode("utf-8", "replace")})
            p += 20 + ln
        return {"tela": b[12], "recs": recs, "textos": [r["txt"] for r in recs if r["t"] == 2],
                "brilho": b[16] - 1 if b[16] else 15}

    def quadro(self):
        s = self.sessao()
        if not s or not (s / "frame").exists(): return None
        try: b = (s / "frame").read_bytes()
        except FileNotFoundError: return None
        if b[:4] != b"TAF2": return None
        seq, w, h, lw, lh, par = struct.unpack_from("<IIIIII", b, 4)
        return {"seq": seq, "w": w, "h": h, "lw": lw, "lh": lh, "px": b[32:32 + w * h * 3]}

    def espera(self, cond, limite, passo=1.0):
        fim = time.time() + limite
        while time.time() < fim:
            v = cond()
            if v: return v
            time.sleep(passo)
        return None

    # ---- caminhos do jogador
    def dados(self): return self.casa / ".local/share/the-rainbow-shell/dados"
    def saves(self): return self.dados() / "saves"
    def log_inicio(self): return self.casa / ".local/state/the-rainbow-shell/inicializacao.log"
    def pasta_import(self): return self.casa / ".local/share/godot/app_userdata" / NOME_GODOT / "importar_srm"

    def log_texto(self):
        try: return self.log_inicio().read_text(errors="replace")
        except FileNotFoundError: return ""

    @staticmethod
    def slot(b, i):
        if len(b) != 8192: return None
        sig = struct.unpack_from("<H", b, 0x1FF8 + 2 * i)[0]
        return b[i * 0xA00:(i + 1) * 0xA00] if sig == 0xE41B else None

    def srm(self, nome="ct_sram.srm"):
        p = self.saves() / nome
        return p.read_bytes() if p.exists() else b""

    # ---- passos
    def montar(self):
        (self.casa / "Jogos").mkdir(parents=True)
        with tarfile.open(self.a.pacote) as t:
            try: t.extractall(self.casa / "Jogos", filter="data")
            except TypeError: t.extractall(self.casa / "Jogos")
        self.jogo = next((self.casa / "Jogos").iterdir())
        r = subprocess.run(["sha256sum", "-c", "--quiet", "SHA256SUMS.txt"], cwd=self.jogo, capture_output=True, text=True)
        print("integridade do pacote:", "ok" if r.returncode == 0 else "FALHOU\n" + r.stdout[-2000:], flush=True)
        if r.returncode: sys.exit(3)
        self.dados().parent.mkdir(parents=True, exist_ok=True)
        if self.a.dados:
            shutil.copytree(self.a.dados, self.dados(), ignore=shutil.ignore_patterns("saves", "saves-time-egg", "mods", "*.log"))
        else:
            rom = self.casa / ".local/share/the-rainbow-shell/rom"; rom.mkdir(parents=True)
            shutil.copy(self.a.rom, rom / Path(self.a.rom).name)
        self.pasta_import().mkdir(parents=True)
        shutil.copy(self.a.srm, self.pasta_import() / "regressao.srm")
        self.srm_origem = Path(self.a.srm).read_bytes()
        self.srm_sha = hashlib.sha256(self.srm_origem).hexdigest()

    def abrir(self, extra=None):
        self.t_jogo = time.time()
        log = open(self.saida / "jogar.log", "a")
        self.proc = subprocess.Popen(["./JOGAR"], cwd=self.jogo, env=self.env(extra), stdout=log, stderr=subprocess.STDOUT,
                                     start_new_session=True)
        ok = self.espera(self.godot_vivo, 60)
        time.sleep(18)
        png = self.tela("01-abalone")
        return ok and self.variada(png), png

    def item1(self):
        ok, png = self.abrir()
        self.confere(1, ok, "Godot do pacote no ar, menu desenhado", "o Abalone não abriu (ver jogar.log)", png)
        return ok

    def item2(self):
        if self.a.dados:
            self.marca(2, "NÃO RODOU", "dados prontos copiados (--dados); rode com --rom para provar a preparação")
            return True
        esperado = json.loads((RAIZ / "tools/primeira_execucao_esperado.json").read_text())["ct_assets.dat"]["sha256"]
        self.teclas("Return", 1.2, "Return", 2)            # Jogar > Abrir ROM (a ROM já está na pasta local)
        self.tela("02-preparando")
        t0 = time.time()
        dat = self.dados() / "ct_assets.dat"
        def pronto():
            if not dat.exists(): return None
            h = hashlib.sha256(dat.read_bytes()).hexdigest()
            return h if h == esperado else None
        h = self.espera(pronto, 50 * 60, 20)
        mins = (time.time() - t0) / 60
        self.confere(2, bool(h), f"ct_assets.dat = hash esperado {esperado[:8]}… em {mins:.1f} min",
                     f"dados não ficaram prontos com o hash esperado em {mins:.0f} min", self.tela("02-pronto"))
        # depois de preparar o Abalone fica na tela Jogar ("Preparação concluída. Escolha como jogar.");
        # se alguma versão abrir o jogo sozinha, sair dele para seguir o roteiro
        time.sleep(8)
        if self.espera(self.motor_vivo, 20):
            time.sleep(15); self.sair_partida("02-sai-do-jogo-auto")
        else:
            self.na_tela_jogar = True
        return bool(h)

    def item3(self):
        inst = self.jogo / "mods/.installed"
        mods = sorted(d.name for d in inst.iterdir() if d.is_dir() and not d.name.startswith(".")) if inst.exists() else []
        faltam = [m for m in MODULOS_DEV08 if m not in mods]
        esc = {}
        try: esc = json.loads((inst / ".choices.json").read_text())
        except Exception: pass
        self.confere(3, not faltam and len(mods) >= 21 and bool(esc),
                     f"{len(mods)} módulos instalados sozinhos (os 21 da DEV08 + {len(mods) - 21}), perfil gravado",
                     f"faltam {faltam} ou perfil ausente ({len(mods)} instalados)")

    def importar(self, origem, destino, ocupado, primeira):
        # a 1ª parte do menu principal (abre Jogar); depois de importar o Abalone já volta à tela Jogar.
        # Jogar sem partidas: [Novo jogo, Importar]; com partidas: [Continuar, Estado, Nativo, Importar, Novo]
        if primeira and not self.na_tela_jogar: self.teclas("Return", 1.5)
        self.na_tela_jogar = False
        self.teclas(*(["Down"] if primeira else ["Down", "Down", "Down"]), "Return", 1.5)
        self.teclas("Down", "Down", "Down", "Down", "Return", 1.5)   # guia, atualizar, pasta, .rsave, ARQUIVO
        self.teclas(*(["Down"] * origem), "Return", 1.5)             # Origem 1..3
        self.teclas(*(["Down"] * destino), "Return", 1.5)            # Destino 1..9
        png = self.tela(f"05-confirma-origem{origem + 1}-destino{destino + 1}")
        self.teclas("Down", "Return", 3)                             # [Cancelar, Confirmar]
        return png

    def item5_6_8(self):
        antes = set(p.name for p in self.saves().iterdir()) if self.saves().exists() else set()
        png = self.importar(1, 0, False, True)                       # mapa-múndi -> jogo 1 (livre)
        b = self.srm()
        ok5 = self.slot(b, 0) is not None and self.slot(b, 0) == self.slot(self.srm_origem, 1)
        ok5 &= hashlib.sha256((self.pasta_import() / "regressao.srm").read_bytes()).hexdigest() == self.srm_sha
        self.confere(5, ok5, "origem 2 importada para o jogo 1 byte a byte; arquivo de origem intacto",
                     "o jogo 1 não ficou igual à origem 2 (ou a origem mudou)", png)
        self.importar(0, 0, True, False)                             # campo -> jogo 1 (ocupado): substituição
        b2 = self.srm()
        novos = [p for p in self.saves().iterdir() if p.name not in antes and p.name != "ct_sram.srm"]
        copia = [p for p in novos if p.is_file() and self.slot(p.read_bytes(), 0) == self.slot(b, 0)]
        ok8 = self.slot(b2, 0) == self.slot(self.srm_origem, 0) and bool(copia)
        self.confere(8, ok8, f"substituição guardou cópia com a partida anterior: {copia[0].name if copia else ''}",
                     f"sem cópia de segurança da partida substituída (novos: {[p.name for p in novos]})",
                     self.tela("08-depois-da-substituicao"))
        self.importar(1, 1, False, False)                            # mapa-múndi -> jogo 2 (livre)
        ok = self.slot(self.srm(), 1) == self.slot(self.srm_origem, 1)
        if not ok: self.marca(5, "FALHOU", "segunda importação (jogo 2) não gravou")
        # carregar o jogo 2 (mapa-múndi): (já na tela Jogar) Carregar jogo nativo > Jogo 2
        self.teclas("Down", "Down", "Return", 1.5, "Down", "Return")
        self.t_jogo = time.time()
        vivo = self.espera(self.motor_vivo, 30)
        q = self.espera(lambda: (lambda f: f if f and f["seq"] > 120 else None)(self.quadro()), 60)
        time.sleep(4)
        png = self.tela("06-jogo-importado")
        u = self.ui()
        ok6 = bool(vivo and q) and bool(u) and u["tela"] == TELA_CAMPO
        # o registro do motor só chega ao arquivo quando a partida termina: conferido no item 14
        self.confere(6, ok6, f"motor rodando o jogo 2 importado (quadro nº {q['seq'] if q else 0}, campo)",
                     f"o jogo importado não abriu (motor={bool(vivo)}, quadro={bool(q)}, interface={bool(u)})", png)
        return ok6

    def item10_13(self):
        q = self.quadro()
        ok10 = bool(q) and q["lw"] > 300
        self.confere(10, ok10, f"quadro do jogo {q['lw']}x{q['lh']} pixels do jogo (4:3 seria 256)" if q else "",
                     f"quadro com {q['lw'] if q else '?'} de largura", self.tela("10-tela-ampla"))
        n = 0
        if q:
            px = q["px"]; alvo = bytes(BORDA_MINIMAPA)
            n = sum(1 for i in range(0, len(px), 3) if px[i:i + 3] == alvo)
        self.confere(13, n > 200, f"{n} pixels da moldura do minimapa no quadro do mapa-múndi",
                     f"minimapa não apareceu ({n} pixels da moldura)", self.tela("13-minimapa"))

    def item12_7(self):
        self.teclas("s", 1.8)
        u = self.espera(lambda: (lambda x: x if x and x["tela"] == TELA_MENU else None)(self.ui()), 10)
        faltam = [a for a in ABAS if not u or a not in u["textos"]]
        # 1.1.0: com o módulo retratos_novos instalado e ligado (perfil recomendado), os cartões do grupo trazem a figura
        # nova (registro 6, tipo corpo) no lugar do boneco do jogo; sem o módulo, a arte do jogo (nada a exigir).
        inst = self.jogo / "mods/.installed"
        try: esc = json.loads((inst / ".choices.json").read_text())
        except Exception: esc = {}
        figuras = sum(1 for r in (u["recs"] if u else []) if r["t"] == 6 and r["a"] == 1)
        retratos = (inst / "retratos_novos").is_dir() and esc.get("retratos_novos") == "ligado"
        ok12 = not faltam and (figuras >= 1 if retratos else True)
        extra = f"; figuras novas nos cartões: {figuras}" if retratos else "; retratos novos não instalados (arte do jogo)"
        self.confere(12, ok12, "menu do jogo em abas PT (Equipar, Itens, Técnicas, Ajustes, Grupo, Salvar) na interface Abalone" + extra,
                     f"abas ausentes: {faltam}" if faltam else f"retratos novos ligados mas {figuras} figuras novas no menu",
                     self.tela("12-menu-moderno"))
        antes = self.srm(); t0 = time.time()
        self.teclas("Right", "Right", "Right", "Right", "Right", "z", 1.8)     # Salvar (6 abas desde que Missões ficou escondido: 5 passos)
        self.tela("07-tela-de-salvar")
        atual = self.espaco_do_cursor()                                       # o cursor do jogo (a seta) na TUI1
        self.teclas(*(["Down"] * ((2 - atual) % 3 if atual is not None else 2)), "z", 3)   # espaço 3 (livre)
        depois = self.srm()
        bak = self.saves() / "ct_sram.srm.bak"
        ok7 = self.slot(depois, 2) is not None and self.slot(antes, 2) is None
        ok7 &= self.slot(depois, 0) == self.slot(antes, 0) and self.slot(depois, 1) == self.slot(antes, 1)
        ok7b = bak.exists() and bak.stat().st_mtime >= t0 - 1 and bak.read_bytes() == antes
        self.confere(7, ok7, "jogo 3 gravado pelo menu do jogo (assinatura válida); jogos 1 e 2 intactos",
                     "a gravação não chegou ao espaço 3 do arquivo (ou mexeu nos outros)", self.tela("07-salvo"))
        if ok7 and not ok7b: self.marca(8, "FALHOU", "gravar no jogo não deixou .bak com o conteúdo anterior")
        elif ok7b and 8 in self.res and self.res[8][0] == "PASSOU":
            e, ev, t = self.res[8]; self.res[8] = (e, ev + "; gravar no jogo deixou ct_sram.srm.bak = conteúdo anterior", t)
        self.teclas("x", 0.8, "x", 0.8, "x", 1.0)

    def espaco_do_cursor(self):
        u = self.ui()
        if not u: return None
        cur = [r for r in u["recs"] if r["t"] == 3]
        num = [r for r in u["recs"] if r["t"] == 2 and r["txt"].strip() in ("1", "2", "3", "4", "5", "6", "7", "8", "9") and r["x"] < 80]
        if not cur or not num: return None
        c = min(cur, key=lambda r: r["x"])
        n = min(num, key=lambda r: abs(r["y"] - c["y"]))
        return (int(n["txt"]) - 1) % 3

    def sair_partida(self, nome):
        # Home abre o menu do Abalone em qualquer momento (o Start do jogo não abre a pausa durante uma fala):
        # [Continuar, Configurações, Sair da partida] > Encerrar
        self.teclas("Home", 1.5, "Down", "Down", "Return", 1.2)
        self.tela(nome + "-confirma")
        self.teclas("z", 1)                                       # Encerrar
        s = self.sessao()
        parou = self.espera(lambda: not self.motor_vivo(), 20)
        time.sleep(2)
        sumiu = not (s and s.exists())
        return bool(parou), sumiu, self.tela(nome)

    def anexa(self, n, texto):
        if n in self.res and self.res[n][0] == "PASSOU":
            e, ev, t = self.res[n]; self.res[n] = (e, ev + "; " + texto, t)

    def item14(self):
        parou, sumiu, png = self.sair_partida("14-de-volta-ao-abalone")
        ok = parou and sumiu and self.godot_vivo()
        self.confere(14, ok, "motor encerrado, sessão apagada, Abalone continua aberto",
                     f"motor parou={parou}, sessão apagada={sumiu}, Abalone vivo={self.godot_vivo()}", png)
        time.sleep(2)
        log = self.log_texto()                                   # o registro do motor, completo agora
        if "[from a save]" in log: self.anexa(6, "registro: 'from a save'")
        else: self.marca(6, "FALHOU", "o registro do motor não mostra o carregamento do save")
        if "profile accepted: 16:9" in log: self.anexa(10, "registro: perfil 16:9 aceito")
        else: self.marca(10, "FALHOU", "o registro do motor não mostra o perfil 16:9")

    def item4_9_11(self):
        if self.motor_vivo(): self.sair_partida("04-antes-sai-da-partida")
        # Jogar > Novo jogo (5ª linha com partidas)
        self.teclas("Return", 1.5, "Down", "Down", "Down", "Down", "Return")
        self.t_jogo = time.time()
        vivo = self.espera(self.motor_vivo, 30)
        dialogo = None; passos = []; vistas = []
        fim = time.time() + 150
        while time.time() < fim and not dialogo:
            time.sleep(2)
            u = self.ui()
            if not u: continue
            falas = [r for r in u["recs"] if r["t"] == 2 and r["a"] == 12 and u["tela"] == TELA_CAMPO]
            linha = " ".join(r["txt"].strip() for r in falas).strip()
            if linha:
                if linha not in vistas: vistas.append(linha)
                if len(vistas) >= 3 or len(" ".join(vistas)) >= 40:     # três falas seguidas (não um nome de lugar)
                    dialogo = (u, falas); break
                self.tecla("z", 0.6); continue                            # A passa a fala
            if u["tela"] == TELA_MENU:
                if any("Modo" in t for t in u["textos"]): passos.append("modo de batalha: A"); self.tecla("z", 1.5)
                else: passos.append("nome: Start"); self.tecla("Return", 1.5)
        png = self.tela("04-novo-jogo-dialogo")
        self.confere(4, bool(vivo and dialogo), f"novo jogo até a primeira fala ({', '.join(passos) or 'direto'})",
                     "o novo jogo não chegou à primeira fala em 150 s", png)
        if dialogo:
            u, falas = dialogo
            txt = " / ".join(vistas)
            pt = any(c in txt for c in "ãõçáéíóúâêôÃÉ") or re.search(
                r"\b(bom|dia|você|vamos|não|que|para|com|uma|levante|acorde|mamãe|hoje|está)\b", txt, re.I)
            ingles = re.findall(r"\b(the|you|and|what|are|is|your|wake|up|good|morning|come|on)\b", txt, re.I)
            self.confere(9, bool(pt) and not ingles, f"falas em português na interface Abalone: \"{txt[:120]}\"",
                         f"falas sem português ou com inglês ({ingles}): \"{txt[:120]}\"", png)
            paineis = [r for r in u["recs"] if r["t"] == 1]
            alfa = [r["b"] for r in paineis]
            ok11 = bool(paineis) and all(a < 255 for a in alfa)
            self.confere(11, ok11, f"caixa de fala com opacidade {alfa} (de 255)",
                         f"caixa de fala opaca ou sem painel ({alfa})", png)
        else:
            self.marca(9, "NÃO RODOU", "sem fala na tela"); self.marca(11, "NÃO RODOU", "sem fala na tela")
        parou, sumiu, png = self.sair_partida("14b-sai-do-novo-jogo")
        if not (parou and sumiu): self.marca(14, "FALHOU", "a segunda saída (do novo jogo) não encerrou o motor")
        time.sleep(2)
        log = self.log_texto()
        if "external window opacity: 50%" in log: self.anexa(11, "registro: janelas a 50%")
        elif dialogo: self.marca(11, "FALHOU", "o registro do motor não mostra a opacidade das janelas")

    def item15(self):
        log = self.log_texto()
        m = re.search(r"voz: mapa externo aceito, (\d+) eventos", log)
        sel = (self.dados() / "vozes-selecao.txt")
        linhas = sel.read_text().splitlines() if sel.exists() else []
        r141 = any(l.endswith("voz_ayla/chutetriplo_voz.mp3") for l in linhas)
        ptbr = sum(1 for l in linhas if "_ptbr_voz.mp3" in l)
        # 1.0.4 (R14.4-TECNICAS): o ataque normal e o crítico não têm voz (antes, R14.2: gritos sem palavras).
        ataque = sum(1 for l in linhas if l.count("\t") >= 3 and l.split("\t")[1] in ("ataque", "critico"))
        arquivos = [self.jogo / "mods/.installed" / l.split("\t")[3] for l in linhas if l.count("\t") >= 3]
        ausentes = [str(p) for p in arquivos if not p.exists() or p.stat().st_size == 0]
        # 1.0.6 (R14.5-UNISSONO): o padrão das duplas e triplas é o uníssono, uma fala por técnica (t57..t116) com todos
        # juntos; o mapa fica com 57 técnicas solo + 60 uníssonos = 117 eventos. No Diálogo (o modelo antigo) são >= 180.
        uni = sorted({l.split("\t")[1] for l in linhas if l.count("\t") >= 3 and "voz_duplas/unissono/" in l.split("\t")[3]})
        minimo = 110 if uni else 180
        ok = (bool(m) and int(m.group(1)) >= minimo and int(m.group(1)) == len(arquivos) and (not uni or len(uni) == 60)
              and r141 and ptbr >= 10 and not ausentes and ataque == 0)
        modo = f"uníssono em {len(uni)} duplas/triplas" if uni else "diálogo nas duplas/triplas"
        self.confere(15, ok, f"mapa de vozes com {m.group(1) if m else 0} eventos ({modo}); Chute Triplo R14.1, {ptbr} falas PT, ataque e crítico sem voz; {len(arquivos)} arquivos presentes",
                     f"vozes incompletas ou ataque com voz (eventos={m.group(1) if m else 0}, mínimo={minimo}, {modo}, R14.1={r141}, PT={ptbr}, ataque/crítico={ataque}, ausentes={ausentes[:3]})")

    def item16(self, jogo):
        # Reabre o Abalone com a equipe a 1 de vida (gancho de teste do motor) e perde a luta da Floresta de Guardia.
        if self.motor_vivo(): self.sair_partida("16-antes-sai-da-partida")
        if self.godot_vivo():
            self.teclas("Down", "Down", "Return", 3)              # menu principal: Sair
            if not self.espera(lambda: not self.godot_vivo(), 20) and self.proc: os.killpg(self.proc.pid, signal.SIGTERM)
        time.sleep(2)
        ok, _ = self.abrir({"CT_BATTLE_PCHP": "1"})
        if not ok: return self.marca(16, "FALHOU", "o Abalone não reabriu para a derrota")
        # Jogar > Carregar jogo nativo > Jogo N (o 1, origem 1: mapa-múndi ao lado da floresta)
        self.teclas("Return", 1.5, "Down", "Down", "Return", 1.5, *(["Down"] * jogo), "Return")
        self.t_jogo = time.time()
        vivo = self.espera(self.motor_vivo, 30)
        q = self.espera(lambda: (lambda f: f if f and f["seq"] > 120 else None)(self.quadro()), 60)
        if not (vivo and q): return self.marca(16, "FALHOU", "o jogo não abriu para a derrota", self.tela("16-nao-abriu"))
        time.sleep(4)
        self.segura("Up", 3); self.tecla("z", 2)                  # entra na Floresta de Guardia
        self.segura("Up", 1); self.segura("Left", 1.5); self.segura("Up", 1.5)
        luta = None
        for k in ["Down", "Left", "Right"] * 4:                   # anda até os inimigos
            self.segura(k, 0.4)
            luta = self.espera(lambda: (lambda u: u if u and u["tela"] == 2 else None)(self.ui()), 1.0, 0.2)
            if luta: break
        if not luta: return self.marca(16, "NÃO RODOU", "a luta não começou (não achou os inimigos)", self.tela("16-sem-luta"))
        png_luta = self.tela("16-luta-com-1-de-vida")
        # a derrota: a equipe cai, o painel da luta some e o jogo espera um botão (C0/02A0) com o motor vivo
        espera = self.espera(lambda: (lambda u: u if u and u["tela"] == TELA_CAMPO and not u["recs"] else None)(self.ui())
                             if self.motor_vivo() else "morreu", 90, 0.5)
        time.sleep(6)
        png_caido = self.tela("16-derrota-espera-botao")
        vivo_espera = self.motor_vivo() and espera not in (None, "morreu")
        if not vivo_espera:
            log = self.log_texto()
            motivo = "buffer overflow" if "buffer overflow" in log else ("motor fechou" if not self.motor_vivo() else "a espera da derrota não chegou em 90 s")
            return self.marca(16, "FALHOU", f"derrota: {motivo}", png_caido)
        # o botão: a tela escurece (brilho do TUI1 até perto de 0) e o jogo volta ao título
        self.tecla("z", 0.05)
        menor = 15; fim = time.time() + 4
        while time.time() < fim:
            u = self.ui()
            if u: menor = min(menor, u["brilho"])
            time.sleep(0.004)
        q0 = self.quadro()
        time.sleep(15)
        q1 = self.quadro()
        png_titulo = self.tela("16-titulo-depois-da-derrota")
        segue = self.motor_vivo() and q0 and q1 and q1["seq"] > q0["seq"] + 300
        self.confere(16, menor <= 4 and bool(segue),
                     f"luta perdida com 1 de vida; motor vivo na espera; botão escureceu (brilho mínimo {menor}); voltou ao título rodando "
                     f"(quadro {q0['seq'] if q0 else 0} -> {q1['seq'] if q1 else 0})",
                     f"depois do botão: brilho mínimo {menor} (esperado <= 4), motor vivo={self.motor_vivo()}, "
                     f"quadros {q0['seq'] if q0 else None} -> {q1['seq'] if q1 else None}", png_titulo)
        self.sair_partida("16-sai-da-partida")

    def fechar(self):
        if self.motor_vivo(): self.sair_partida("99-saida-final")
        self.teclas("Down", "Down", "Return", 3)                  # menu principal: Sair
        if self.espera(lambda: not self.godot_vivo(), 20): return
        if self.proc: os.killpg(self.proc.pid, signal.SIGTERM)

    def relatorio(self):
        linhas = ["# DEV09 — regressão real dos 15 recursos da DEV08 + derrota em combate", "",
                  f"Pacote: `{Path(self.a.pacote).name}` sha256 `{hashlib.sha256(Path(self.a.pacote).read_bytes()).hexdigest()}`",
                  f"Data: {time.strftime('%Y-%m-%d %H:%M:%S %Z')} · display {self.a.display} · preparação: {'ROM pela tela' if self.a.rom else 'dados prontos copiados'}",
                  "", "| # | Recurso | Resultado | Evidência | Tela |", "|---|---|---|---|---|"]
        for n, nome in ITENS:
            e, ev, t = self.res.get(n, ("NÃO RODOU", "o roteiro parou antes", None))
            linhas.append(f"| {n} | {nome} | **{e}** | {ev} | {('telas/' + t.name) if t else ''} |")
        cont = {k: sum(1 for v in self.res.values() if v[0] == k) for k in ("PASSOU", "FALHOU", "NÃO RODOU")}
        linhas += ["", f"PASSOU {cont['PASSOU']} · FALHOU {cont['FALHOU']} · NÃO RODOU {len(ITENS) - cont['PASSOU'] - cont['FALHOU']}"]
        (self.saida / "relatorio.md").write_text("\n".join(linhas) + "\n")
        print("\n".join(linhas[-1:]), "->", self.saida / "relatorio.md")
        if self.a.so_derrota: return self.res.get(16, ("",))[0] == "PASSOU"
        return cont["FALHOU"] == 0 and cont["PASSOU"] >= (len(ITENS) - 1 if self.a.dados else len(ITENS))

    def rodar(self):
        self.montar()
        try:
            if not self.item1(): return self.relatorio()
            if self.a.so_derrota:                                 # controle rápido: origem 1 -> jogo 1, perde a luta
                self.importar(0, 0, False, True)
                self.item16(0)
                return self.relatorio()
            self.item2()
            self.item3()
            if self.item5_6_8():
                self.item10_13()
                self.item12_7()
                self.item14()
            self.item4_9_11()
            self.item15()
            self.item16(0)
        finally:
            try: self.fechar()
            except Exception as e: print("fechar:", e)
        return self.relatorio()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--pacote", required=True); ap.add_argument("--srm", required=True); ap.add_argument("--saida", required=True)
    g = ap.add_mutually_exclusive_group(required=True); g.add_argument("--dados"); g.add_argument("--rom")
    ap.add_argument("--display", default=os.environ.get("DISPLAY", ":99")); ap.add_argument("--pulse")
    ap.add_argument("--so-derrota", action="store_true")
    a = ap.parse_args()
    if a.so_derrota and not a.dados: ap.error("--so-derrota precisa de --dados")
    sys.exit(0 if Teste(a).rodar() else 1)


if __name__ == "__main__":
    main()
