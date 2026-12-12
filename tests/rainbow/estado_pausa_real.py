#!/usr/bin/env python3
"""1.0.5 -- prova REAL do Salvar / Salvar e sair da pausa e do Continuar de onde parei, no pacote Linux, com o
Abalone e o motor de verdade (Xvfb + xdotool, como um jogador). Usa a bancada de tests/rainbow/dev09_regressao_real.py.

Roteiro (save de origem: slot 1 no mapa-múndi de 600 d.C., ao lado da Floresta de Guardia):
  1 Abalone abre · 2 preparação (--rom) ou dados prontos (--dados) · 3 importa a origem 1 para o jogo 1 e carrega
  4 no MAPA-MÚNDI, parado: Start > Salvar grava o mesmo lugar e quadrado que o próprio jogo gravou no save de origem
  5 na LUTA da floresta: Start > Salvar é recusado com aviso, o arquivo não muda; foge da luta (L+R)
  6 no CAMPO da floresta: Start > Salvar grava ct_sram.srm.estado (slot válido, selo TRSE, lugar = a floresta,
    quadrado = onde o líder está); os 9 jogos não mudam
  7 anda mais; Start > Salvar e sair: grava o novo ponto e fecha a partida; o Abalone fica aberto
  8 Jogar > Continuar de onde parei: o motor carrega o estado (registro do motor), mesmo lugar e quadrado, e a tela
    volta igual à do momento do Salvar e sair (pixels do quadro do jogo, no melhor alinhamento da câmera)
  9 controle negativo: os 9 jogos (ct_sram.srm) ficam iguais do começo ao fim
Uso:
  python3 -I tests/rainbow/estado_pausa_real.py --pacote PACOTE.tar.gz --srm saves/2026-11-26_ctsave01_sequestro.srm \
      --saida PASTA_VAZIA (--dados PASTA_DE_DADOS_PRONTA | --rom ROM.sfc) [--display :99] [--pulse unix:/.../native]
Nada do jogo vai para o repositório: a casa de teste fica na pasta de saída.
"""
import argparse, hashlib, os, re, struct, sys, time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import dev09_regressao_real as base   # noqa: E402

ITENS = [(1, "JOGAR abre o Abalone"), (2, "Preparação dos dados"), (3, "Importar e carregar o jogo 1"),
         (4, "Salvar no mapa-múndi"), (5, "Salvar na luta é recusado"), (6, "Salvar no campo"), (7, "Salvar e sair"),
         (8, "Continuar de onde parei"), (9, "Os 9 jogos não mudam")]
base.ITENS = ITENS
TELA_LUTA = 2


def estado_info(b):
    """(loc, x, y, bits) do slot 0 do ct_sram.srm.estado, ou None se não for um estado válido do motor."""
    if len(b) != 8192 or b[0x1FE4:0x1FE8] != b"TRSE" or struct.unpack_from("<H", b, 0x1FF8)[0] != 0xE41B:
        return None
    soma, c = 0, 0
    for y in range(0x9FE, -1, -2):
        v = soma + struct.unpack_from("<H", b, y)[0] + c
        c = 1 if v > 0xFFFF else 0
        soma = v & 0xFFFF
    if soma != struct.unpack_from("<H", b, 0x1FF0)[0]:
        return None
    return (struct.unpack_from("<H", b, 0x5F3)[0] & 0x1FF, b[0x5F5], b[0x5F6], b[0x5F7])


def parecido(a, b, desloc=40):
    """Fração de pixels iguais (tolerância pequena) entre dois quadros TAF2 do mesmo tamanho, no melhor alinhamento
    até `desloc` px: a volta recomeça a chegada ao lugar, e a câmera do jogo centra no líder (ao salvar ela podia estar
    atrasada alguns pixels). Devolve (fração, dx, dy)."""
    if not a or not b or (a["w"], a["h"]) != (b["w"], b["h"]):
        return 0.0, 0, 0
    import numpy as np
    w, h = a["w"], a["h"]
    pa = np.frombuffer(bytes(a["px"]), np.uint8).reshape(h, w, 3).astype(np.int16)
    pb = np.frombuffer(bytes(b["px"]), np.uint8).reshape(h, w, 3).astype(np.int16)
    melhor = (0.0, 0, 0)
    for dy in range(-desloc, desloc + 1):
        for dx in range(-desloc, desloc + 1):
            ya, yb = max(0, dy), max(0, -dy)
            xa, xb = max(0, dx), max(0, -dx)
            hh, ww = h - abs(dy), w - abs(dx)
            d = np.abs(pa[ya:ya + hh, xa:xa + ww] - pb[yb:yb + hh, xb:xb + ww]).sum(axis=2)
            v = float((d <= 24).mean())
            if v > melhor[0]:
                melhor = (v, dx, dy)
    return melhor


def grava_quadro(q, caminho):
    """Grava um quadro TAF2 do jogo (sem a interface do Abalone por cima) como PNG, para conferir a olho."""
    if not q:
        return None
    from PIL import Image
    Image.frombytes("RGB", (q["w"], q["h"]), bytes(q["px"])).save(caminho)
    return caminho


class Prova(base.Teste):
    def estado(self):
        p = self.saves() / "ct_sram.srm.estado"
        return p.read_bytes() if p.exists() else b""

    def pausa(self):
        """Start (Return) e espera o motor parar na pausa de Start (pause-kind S)."""
        self.tecla("Return", 0.2)
        def pausado():
            s = self.sessao()
            try: return s and (s / "paused").exists() and (s / "pause-kind").read_text() == "S"
            except FileNotFoundError: return False
        return self.espera(pausado, 6, 0.2)

    def continua(self):
        self.tecla("x", 1.2)                                   # B: continuar

    def jogo_aberto(self):
        self.t_jogo = time.time()
        vivo = self.espera(self.motor_vivo, 30)
        q = self.espera(lambda: (lambda f: f if f and f["seq"] > 120 else None)(self.quadro()), 60)
        return bool(vivo and q)

    def item3(self):
        self.importar(0, 0, False, True)                       # origem 1 (mapa-múndi) -> jogo 1
        self.srm_inicio = hashlib.sha256(self.srm()).hexdigest()
        self.teclas("Return")                                  # Jogar > Continuar jogo (o jogo 1)
        ok = self.jogo_aberto()
        time.sleep(4)
        u = self.ui()
        ok = ok and bool(u) and u["tela"] == base.TELA_CAMPO and not self.estado()
        return self.confere(3, ok, "jogo 1 importado e aberto no mapa-múndi, sem estado da pausa ainda",
                            f"o jogo não abriu no campo (interface={bool(u)}) ou já havia estado", self.tela("03-jogo-1"))

    def item4(self):
        """No mapa-múndi, parado onde o jogo 1 abriu: o Salvar tem de gravar o mesmo lugar e quadrado que o próprio
        jogo gravou no save de origem (o jeito do jogo de guardar o mapa-múndi)."""
        self.estado_mundo = b""
        if not self.pausa():
            return self.marca(4, "FALHOU", "o Start não abriu a pausa no mapa-múndi", self.tela("04-sem-pausa"))
        self.teclas("Down", "z", 1.5)                          # Salvar
        png = self.tela("04-mundo-salvo")
        info = estado_info(self.estado())
        srm = self.srm()
        origens = [((struct.unpack_from("<H", srm, b + 0x5F3)[0] & 0x1FF), srm[b + 0x5F5], srm[b + 0x5F6])
                   for i, b in enumerate((0, 0xA00, 0x1400))
                   if len(srm) >= 0x2000 and struct.unpack_from("<H", srm, 0x1FF8 + 2 * i)[0] == 0xE41B]
        ok = bool(info) and info[0] >= 0x1F0 and info[:3] in origens and self.motor_vivo()
        if ok: self.estado_mundo = self.estado()
        self.confere(4, ok, f"ct_sram.srm.estado gravado no mapa-múndi: lugar {info[0]:03X}, quadrado {info[1]},{info[2]}, igual "
                     f"ao que o próprio jogo gravou no save de origem" if info else "",
                     f"estado={info}, saves do jogo={origens}, motor={self.motor_vivo()}", png)
        self.continua()
        return ok

    def item5(self):
        self.segura("Up", 3); self.tecla("z", 2)               # entra na Floresta de Guardia (rota do item 16)
        self.segura("Up", 1); self.segura("Left", 1.5); self.segura("Up", 1.5)
        luta = None
        for k in ["Down", "Left", "Right"] * 4:
            self.segura(k, 0.4)
            luta = self.espera(lambda: (lambda u: u if u and u["tela"] == TELA_LUTA else None)(self.ui()), 1.0, 0.2)
            if luta: break
        if not luta:
            return self.marca(5, "NÃO RODOU", "a luta não começou (não achou os inimigos)", self.tela("05-sem-luta"))
        time.sleep(2.5)
        pausou = self.pausa()
        if not pausou:
            self.marca(5, "NÃO RODOU", "o Start não abriu a pausa na luta", self.tela("05-sem-pausa"))
        else:
            self.teclas("Down", "z", 1.5)                      # Salvar
            png = self.tela("05-luta-salvar-recusado")
            self.confere(5, self.estado() == self.estado_mundo and self.motor_vivo(),
                         "na luta o Salvar respondeu 'termine a luta' e o arquivo salvo no mapa-múndi não mudou (ver tela)",
                         "na luta o ct_sram.srm.estado mudou (ou o motor fechou)", png)
            self.continua()
        # foge da luta (L+R seguros) e volta ao campo da floresta
        base.subprocess.run(["xdotool", "keydown", "d", "keydown", "c"], env=self.env())
        campo = self.espera(lambda: (lambda u: u if u and u["tela"] == base.TELA_CAMPO else None)(self.ui()), 25, 0.3)
        base.subprocess.run(["xdotool", "keyup", "d", "keyup", "c"], env=self.env())
        time.sleep(3)
        if not campo: self.marca(6, "NÃO RODOU", "não saiu da luta", self.tela("06-preso-na-luta"))
        return bool(campo)

    def item6(self):
        self.segura("Down", 0.5)
        time.sleep(1)
        if not self.pausa():
            return self.marca(6, "FALHOU", "o Start não abriu a pausa no campo", self.tela("06-sem-pausa"))
        t0 = time.time()
        self.teclas("Down", "z", 1.5)                          # Salvar
        png = self.tela("06-campo-salvo")
        info = estado_info(self.estado())
        p = self.saves() / "ct_sram.srm.estado"
        novo = p.exists() and p.stat().st_mtime >= t0 - 1
        self.estado1 = info
        ok = bool(info) and novo and info[0] < 0x1F0 and self.motor_vivo()
        self.confere(6, ok, f"ct_sram.srm.estado gravado: lugar {info[0]:03X} (campo da floresta), quadrado {info[1]},{info[2]}, "
                     f"virado {info[3] & 3}; a partida seguiu pausada" if info else "",
                     f"estado ausente/inválido ou não é campo ({info})", png)
        self.continua()

    def item7(self):
        self.segura("Right", 0.7); self.segura("Down", 0.4)
        time.sleep(1.5)
        if not self.pausa():
            return self.marca(7, "FALHOU", "o Start não abriu a pausa", self.tela("07-sem-pausa"))
        self.quadro_salvo = self.quadro()                     # o que estava na tela no momento do Salvar e sair
        grava_quadro(self.quadro_salvo, self.telas / "07-quadro-do-jogo-ao-salvar.png")
        self.tela("07-pausa-antes-de-sair")
        t0 = time.time()
        self.teclas("Down", "Down", "Down", "z")               # Salvar e sair
        parou = self.espera(lambda: not self.motor_vivo(), 20)
        time.sleep(3)
        png = self.tela("07-de-volta-ao-abalone")
        info = estado_info(self.estado())
        p = self.saves() / "ct_sram.srm.estado"
        novo = p.exists() and p.stat().st_mtime >= t0 - 1
        bak = estado_info((self.saves() / "ct_sram.srm.estado.bak").read_bytes()) if (self.saves() / "ct_sram.srm.estado.bak").exists() else None
        self.estado2 = info
        ok = bool(parou) and self.godot_vivo() and bool(info) and novo and info != self.estado1 and bak == self.estado1
        self.confere(7, ok, f"gravou o ponto novo (lugar {info[0]:03X}, quadrado {info[1]},{info[2]}), o anterior ficou em "
                     f".estado.bak, motor fechou e o Abalone ficou aberto" if info else "",
                     f"motor parou={bool(parou)}, Abalone={self.godot_vivo()}, estado={info}, anterior={self.estado1}, bak={bak}", png)

    def item8(self):
        self.teclas("Return", 1.5, "Down", 0.8)                # Jogar > Continuar de onde parei (2ª linha)
        png_lista = self.tela("08-tela-jogar-continuar-de-onde-parei")
        self.teclas("Return")
        ok = self.jogo_aberto()
        # espera o fim do clarear e a tela parar (a mesma cena do momento do Salvar e sair)
        time.sleep(20)
        q = self.quadro()
        grava_quadro(q, self.telas / "08-quadro-do-jogo-ao-voltar.png")
        melhor, dx, dy = parecido(self.quadro_salvo, q)
        png = self.tela("08-carregado")
        u = self.ui()
        parou, sumiu, _ = self.sair_partida("08-sai")
        time.sleep(2)
        log = self.log_texto()
        m = re.findall(r"\[estado\] carregado da pausa: loc ([0-9A-F]{3}) tile (\d+),(\d+)", log)
        carregado = (int(m[-1][0], 16), int(m[-1][1]), int(m[-1][2])) if m else None
        reboot = re.findall(r"reboot: JML C0:0000 -> loc ([0-9A-F]{3}) tile\((\d+),(\d+)\) bits([0-9A-F]{2}) \[from a save\]", log)
        e = self.estado2
        ok = ok and bool(u) and u["tela"] == base.TELA_CAMPO and e is not None and carregado == e[:3] and bool(reboot) \
            and (int(reboot[-1][0], 16), int(reboot[-1][1]), int(reboot[-1][2])) == e[:3] and melhor >= 0.7
        self.confere(8, ok, f"motor: 'carregado da pausa: loc {e[0]:03X} tile {e[1]},{e[2]}' e o reinício do jogo no mesmo lugar e "
                     f"quadrado; tela {melhor:.0%} igual à do momento do Salvar e sair (câmera {dx:+d},{dy:+d} px; tela de jogar: "
                     f"{png_lista.name if png_lista else ''})"
                     if ok else "",
                     f"carregado={carregado}, reinício={reboot[-1] if reboot else None}, estado={e}, tela igual={melhor:.0%} "
                     f"(câmera {dx:+d},{dy:+d} px), "
                     f"interface={u['tela'] if u else None}", png)

    def item9(self):
        fim = hashlib.sha256(self.srm()).hexdigest()
        self.confere(9, fim == self.srm_inicio, "ct_sram.srm (os 9 jogos) com o mesmo SHA-256 antes e depois de tudo",
                     f"ct_sram.srm mudou ({self.srm_inicio[:12]} -> {fim[:12]})")

    def relatorio(self):
        linhas = ["# 1.0.5 — Salvar / Salvar e sair da pausa e Continuar de onde parei (jogo real)", "",
                  f"Pacote: `{Path(self.a.pacote).name}` sha256 `{hashlib.sha256(Path(self.a.pacote).read_bytes()).hexdigest()}`",
                  f"Data: {time.strftime('%Y-%m-%d %H:%M:%S %Z')} · display {self.a.display} · "
                  f"preparação: {'ROM pela tela' if self.a.rom else 'dados prontos copiados'}",
                  "", "| # | Passo | Resultado | Evidência | Tela |", "|---|---|---|---|---|"]
        for n, nome in ITENS:
            e, ev, t = self.res.get(n, ("NÃO RODOU", "o roteiro parou antes", None))
            linhas.append(f"| {n} | {nome} | **{e}** | {ev} | {('telas/' + t.name) if t else ''} |")
        cont = {k: sum(1 for v in self.res.values() if v[0] == k) for k in ("PASSOU", "FALHOU")}
        linhas += ["", f"PASSOU {cont['PASSOU']} · FALHOU {cont['FALHOU']} · NÃO RODOU {len(ITENS) - cont['PASSOU'] - cont['FALHOU']}"]
        (self.saida / "relatorio.md").write_text("\n".join(linhas) + "\n")
        print(linhas[-1], "->", self.saida / "relatorio.md")
        return cont["FALHOU"] == 0 and cont["PASSOU"] >= len(ITENS) - (1 if self.a.dados else 0)

    def rodar(self):
        self.montar()
        try:
            if not self.item1(): return self.relatorio()
            self.item2()
            if self.item3():
                self.item4()
                if self.item5():
                    self.item6()
                    self.item7()
                    if self.estado2: self.item8()
            self.item9()
        finally:
            try: self.fechar()
            except Exception as e: print("fechar:", e)
        return self.relatorio()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--pacote", required=True); ap.add_argument("--srm", required=True); ap.add_argument("--saida", required=True)
    g = ap.add_mutually_exclusive_group(required=True); g.add_argument("--dados"); g.add_argument("--rom")
    ap.add_argument("--display", default=os.environ.get("DISPLAY", ":99")); ap.add_argument("--pulse")
    a = ap.parse_args()
    a.so_derrota = False
    sys.exit(0 if Prova(a).rodar() else 1)


if __name__ == "__main__":
    main()
