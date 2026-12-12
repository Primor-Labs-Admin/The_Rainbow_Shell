#!/usr/bin/env python3
"""Regressão REAL do pacote WINDOWS (TheRainbowShell-Windows-x86_64.zip) no Wine, com os mesmos 16 itens do Linux.

Reaproveita o roteiro de tests/rainbow/dev09_regressao_real.py (teclas pelo X, conferência pelos arquivos que o próprio
jogo escreve: quadro TAF2, interface TUI1, saves, registros, módulos instalados). Só troca o que é do Windows:
  * um prefixo Wine novo dentro da pasta de saída (um "Windows" vazio, sem nada de testes anteriores);
  * o pacote é extraído em C:\\Jogos e aberto pelo JOGAR.exe;
  * pastas do jogador: %APPDATA%\\the-rainbow-shell (dados, saves, ROM), %LOCALAPPDATA%\\the-rainbow-shell (registro,
    registro do motor, sessão da janela integrada), %APPDATA%\\Godot\\app_userdata\\The Rainbow Shell (importar .srm).
Vale como trava contra regressão no Wine; NÃO substitui um teste num Windows de verdade.

Uso (fora do repositório; nada do jogo é copiado para o repositório):
  python3 -I tests/rainbow/regressao_real_windows.py --pacote TheRainbowShell-Windows-x86_64.zip --srm SAVE.srm \
      --saida PASTA (--dados PASTA_DE_DADOS_PRONTA | --rom ROM.sfc) [--display :99] [--wine /opt/wine-stable/bin/wine]
Precisa: Wine 10 ou mais novo (o 9 não tem a CopyFile2 que o Python 3.13 usa), Xvfb, gerenciador de janelas, xdotool,
ImageMagick (import), Python com Pillow, unzip.
"""
import argparse, getpass, hashlib, importlib.util, os, shutil, signal, subprocess, sys, time
from pathlib import Path

_spec = importlib.util.spec_from_file_location("dev09_regressao_real", Path(__file__).with_name("dev09_regressao_real.py"))
L = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(L)

PASTA_WIN = r"C:\Jogos\TheRainbowShell"


class TesteWindows(L.Teste):
    def __init__(self, a):
        super().__init__(a)
        self.prefixo = self.saida / "wine"
        self.usuario = self.prefixo / "drive_c" / "users" / getpass.getuser()

    # ---- Wine
    def env(self, extra=None):
        e = super().env(extra)
        for k in ("TMPDIR", "TEMP", "TMP"):            # o Wine desta nuvem cai com TMPDIR definido
            e.pop(k, None)
        e.update({"WINEPREFIX": str(self.prefixo), "WINEARCH": "win64", "WINEDEBUG": "-all",
                  "WINEDLLOVERRIDES": "mscoree,mshtml="})
        return e

    def wineserver(self, *args):
        ws = Path(self.a.wine).with_name("wineserver")
        subprocess.run([str(ws) if ws.exists() else "wineserver", *args], env=self.env(), check=False,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)

    # ---- processos: o Wine mostra a linha de comando do Windows em /proc
    def pids(self, trecho):
        achados = []
        for d in Path("/proc").iterdir():
            if not d.name.isdigit(): continue
            try: cmd = (d / "cmdline").read_bytes().replace(b"\0", b" ").decode("utf-8", "replace")
            except OSError: continue
            if trecho in cmd and "regressao_real" not in cmd: achados.append(int(d.name))
        return achados

    def godot_vivo(self): return bool(self.pids("runtime\\godot.exe"))
    def motor_vivo(self): return bool(self.pids("TheRainbowShell-motor.exe"))

    def sessao(self):
        base = self.usuario / "AppData/Local/the-rainbow-shell"
        melhores = []
        for d in base.glob(".trs-session-*"):
            try:
                if d.stat().st_mtime >= self.t_jogo - 1: melhores.append(d)
            except FileNotFoundError:
                pass
        return max(melhores, key=lambda d: d.stat().st_mtime) if melhores else None

    # ---- caminhos do jogador no Windows
    def dados(self): return self.usuario / "AppData/Roaming/the-rainbow-shell/dados"
    def log_inicio(self): return self.usuario / "AppData/Local/the-rainbow-shell/inicializacao.log"
    def pasta_import(self): return self.usuario / "AppData/Roaming/Godot/app_userdata" / L.NOME_GODOT / "importar_srm"

    def log_texto(self):
        # no Windows o motor escreve no próprio registro (TRS_MOTOR_LOG), ao lado do da abertura
        t = ""
        for p in (self.log_inicio(), self.log_inicio().with_name("motor.log")):
            try: t += p.read_text(encoding="utf-8", errors="replace")
            except FileNotFoundError: pass
        return t

    # ---- passos
    def montar(self):
        self.casa.mkdir(parents=True)
        t0 = time.time()
        r = subprocess.run([self.a.wine, "wineboot", "-i"], env=self.env(), stdin=subprocess.DEVNULL,
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=600)
        if r.returncode or not self.usuario.exists():
            sys.exit("prefixo Wine não foi criado")
        print(f"prefixo Wine novo em {time.time() - t0:.0f} s", flush=True)
        jogos = self.prefixo / "drive_c" / "Jogos"; jogos.mkdir(parents=True)
        subprocess.run(["unzip", "-q", str(Path(self.a.pacote).resolve())], cwd=jogos, check=True)
        self.jogo = jogos / "TheRainbowShell"
        r = subprocess.run(["sha256sum", "-c", "--quiet", "SHA256SUMS.txt"], cwd=self.jogo, capture_output=True, text=True)
        print("integridade do pacote:", "ok" if r.returncode == 0 else "FALHOU\n" + r.stdout[-2000:], flush=True)
        if r.returncode: sys.exit(3)
        self.dados().parent.mkdir(parents=True, exist_ok=True)
        if self.a.dados:
            shutil.copytree(self.a.dados, self.dados(), ignore=shutil.ignore_patterns("saves", "mods", "*.log"))
        else:
            rom = self.dados().parent / "rom"; rom.mkdir(parents=True)
            shutil.copy(self.a.rom, rom / Path(self.a.rom).name)
        self.pasta_import().mkdir(parents=True)
        shutil.copy(self.a.srm, self.pasta_import() / "regressao.srm")
        self.srm_origem = Path(self.a.srm).read_bytes()
        self.srm_sha = hashlib.sha256(self.srm_origem).hexdigest()

    def abrir(self, extra=None):
        self.t_jogo = time.time()
        log = open(self.saida / "jogar.log", "a")
        self.proc = subprocess.Popen([self.a.wine, PASTA_WIN + "\\JOGAR.exe"], cwd=self.jogo, env=self.env(extra),
                                     stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT, start_new_session=True)
        ok = self.espera(self.godot_vivo, 90)
        time.sleep(25)                                     # o Godot no Wine (llvmpipe) demora mais a desenhar
        png = self.tela("01-abalone")
        return ok and self.variada(png), png

    def fechar(self):
        try: super().fechar()
        finally: self.wineserver("-k")

    def relatorio(self):
        ok = super().relatorio()
        p = self.saida / "relatorio.md"
        t = p.read_text().splitlines()
        t[0] = "# Windows no Wine — regressão real dos 15 recursos da DEV08 + derrota em combate"
        t.insert(1, "")
        t.insert(2, f"Wine: `{subprocess.run([self.a.wine, '--version'], capture_output=True, text=True).stdout.strip()}` · "
                    "teste num Windows de verdade: ainda não feito")
        p.write_text("\n".join(t) + "\n")
        return ok


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--pacote", required=True); ap.add_argument("--srm", required=True); ap.add_argument("--saida", required=True)
    g = ap.add_mutually_exclusive_group(required=True); g.add_argument("--dados"); g.add_argument("--rom")
    ap.add_argument("--display", default=os.environ.get("DISPLAY", ":99")); ap.add_argument("--pulse")
    ap.add_argument("--wine", default="/opt/wine-stable/bin/wine" if os.path.exists("/opt/wine-stable/bin/wine") else "wine")
    ap.add_argument("--so-derrota", action="store_true")
    a = ap.parse_args()
    if a.so_derrota and not a.dados: ap.error("--so-derrota precisa de --dados")
    sys.exit(0 if TesteWindows(a).rodar() else 1)


if __name__ == "__main__":
    main()
