#!/usr/bin/env python3
"""Prova do "efeito de magia na faixa do menu de combate" (motor: btFxCompose, hudOpen).

Com a interface (Abalone, painéis TUI1 por cima da imagem; menu compacto; janelas transparentes) o motor não pinta mais a faixa
do menu, mas o jogo ainda a trata como faixa: nas linhas dela o efeito de tela cheia (BG3 + mistura de cor) não era composto e
sobrava um retângulo sem o efeito. Agora essas linhas mostram o efeito da linha de arena mais próxima.

A prova filma o começo da luta de dentro do Lavos (1999 d.C., save 16), quando ele solta os feixes amarelos e as bolas de luz que
enchem a tela, e conta os pixels amarelos nas linhas 160-207 da imagem (onde fica a faixa do menu, mesma altura em 4:3 e no
widescreen). Cenários (todos com o menu compacto):

  1. 4:3, correção ligada        -> há amarelo na faixa (>= MINIMO pixels em algum quadro).
  2. widescreen, correção ligada -> o mesmo.
  3. widescreen, TRS_FAIXA_EFEITO=0 (controle negativo: o corte antigo) -> quase nada na faixa (<= 1/4 do cenário 2).
  4. (opcional) --motor-antigo: o motor de antes da correção, widescreen -> o mesmo do controle negativo.

Precisa do ct_assets.dat do jogador (feito por tools/primeira_execucao.py a partir da ROM dele) e do save 16 do autor, FORA do
repositório (nada do jogo vai para o Git): os quadros ficam só na pasta temporária e são apagados no fim.

    python3 -I tests/rainbow/faixa_efeito_prova.py --motor build/TheRainbowShell --dados PASTA_DADOS \\
        --save saves/2026-11-26_ctsave16_lavos.srm [--motor-antigo OUTRO/TheRainbowShell]

Precisa de uma tela (Xvfb) em --display. Sai 0 com todos os itens OK, 1 se algum falhar, 2 se a luta não começou.
"""
import argparse, hashlib, os, shutil, struct, subprocess, sys, tempfile, threading, time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
import te_host as T                                              # noqa: E402

MINIMO = 300                                                      # pixels amarelos na faixa que valem como "o efeito aparece"
LINHAS = (160, 208)


def registros(sess):
    """Tela e textos dos registros TUI1 publicados (None se ainda não há)."""
    try:
        raw = (sess / "ui").read_bytes()
    except OSError:
        return None
    if len(raw) < 24 or raw[:4] != b"TUI1":
        return None
    seq, sw, sh, tela, ver, cnt = struct.unpack_from("<IHHBBH", raw, 4)
    p, textos = 24, []
    for _ in range(cnt):
        if p + 20 > len(raw):
            return None
        t, a, b, c, x, y, w, h, v1, v2, ln, _r = struct.unpack_from("<BBBBhhhhHHHH", raw, p)
        if p + 20 + ln > len(raw):
            return None
        if t == 2:
            textos.append(raw[p + 20:p + 20 + ln].decode("utf-8", "replace"))
        p += 20 + ln
    return {"tela": tela, "textos": textos}


def amarelos(taf):
    """Pixels amarelos (bordas dos feixes e das bolas de luz do Lavos) nas linhas da faixa, no quadro TAF2."""
    w, h = struct.unpack_from("<II", taf, 8)
    px = taf[32:32 + w * h * 3]
    n = 0
    for y in range(LINHAS[0], min(LINHAS[1], h)):
        linha = px[y * w * 3:(y + 1) * w * 3]
        for i in range(0, len(linha), 3):
            if linha[i] > 200 and linha[i + 1] > 180 and linha[i + 2] < 90:
                n += 1
    return n


def filmar(motor, dados, save, slot, env_extra, display, segundos=25, cada=3):
    """Entra na luta do Lavos e devolve o maior número de pixels amarelos na faixa em algum quadro filmado."""
    sess = Path(tempfile.mkdtemp(prefix=".trs-session-", dir="/dev/shm")); os.chmod(sess, 0o700)
    work = Path(tempfile.mkdtemp(prefix="trs-faixa-"))
    env = {k: v for k, v in os.environ.items() if not k.startswith(("CT_", "TRS_"))}
    sram = work / "ct_sram.srm"; shutil.copy(save, sram)
    raw = Path(save).read_bytes()
    env.update({"DISPLAY": display, "TRS_EMBEDDED": "1", "TRS_SESSION_DIR": str(sess), "TRS_HOST_PID": str(os.getpid()),
                "TRS_HOST_FILTERS": "1", "TRS_FRAME_NATIVO": "1", "TRS_ABALONE_SESSION": "1", "CT_SRAM": str(sram),
                "CT_DATA_DIR": str(dados), "TRS_UI_ABALONE": "1", "TRS_BOOT_PICK": str(slot),
                "TRS_BOOT_SLOT_SHA": hashlib.sha256(raw[(slot - 1) * 0xA00:slot * 0xA00]).hexdigest()})
    env.update(env_extra)
    log = open(work / "motor.log", "w")
    p = subprocess.Popen([str(motor), "--assets", str(Path(dados) / "ct_assets.dat"), "--boot"], env=env, stdout=log,
                         stderr=subprocess.STDOUT)
    host = T.Host(sess); host.send(0)
    estado = {"melhor": 0, "quadros": 0, "luta": False, "parar": False}

    def gravador():                                            # filma do primeiro quadro da luta
        ultimo, visto, t0 = None, 0, None
        while not estado["parar"]:
            if t0 is None:
                r = registros(sess)
                if r and r["tela"] == 2:
                    t0 = time.time(); estado["luta"] = True
                else:
                    time.sleep(0.003); continue
            if time.time() - t0 > segundos:
                break
            try:
                st = os.stat(sess / "frame"); k = (st.st_ino, st.st_mtime_ns, st.st_size)
            except OSError:
                time.sleep(0.002); continue
            if k != ultimo:
                ultimo = k; visto += 1
                if (visto - 1) % cada == 0:
                    try:
                        taf = (sess / "frame").read_bytes()
                    except OSError:
                        continue
                    if taf[:4] == b"TAF2":
                        estado["melhor"] = max(estado["melhor"], amarelos(taf)); estado["quadros"] += 1
            time.sleep(0.002)

    th = threading.Thread(target=gravador, daemon=True); th.start()

    def tecla(k, seg=0.04, depois=0.16):
        host.send(host.level | T.BITS[k]); time.sleep(seg); host.send(host.level & ~T.BITS[k]); time.sleep(depois)

    try:
        time.sleep(4)
        for _ in range(12):                                    # a entrada da luta (a mesma de cursor_segue_prova.py)
            if estado["luta"]:
                break
            host.send(T.BITS["up"]); time.sleep(3.33)
            host.send(T.BITS["up"] | T.BITS["a"]); time.sleep(0.04); host.send(T.BITS["up"]); time.sleep(0.33); host.send(0)
            tecla("b", 0.04, 0.1)
            for _k in range(8):
                tecla("a")
        th.join(timeout=segundos + 40)
    finally:
        estado["parar"] = True
        (sess / "quit").write_bytes(b"1")
        try:
            p.wait(timeout=5)
        except subprocess.TimeoutExpired:
            p.terminate()
            try:
                p.wait(timeout=5)
            except subprocess.TimeoutExpired:
                p.kill()
        shutil.rmtree(sess, ignore_errors=True); log.close(); shutil.rmtree(work, ignore_errors=True)
    return estado


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--motor", required=True); ap.add_argument("--dados", required=True); ap.add_argument("--save", required=True)
    ap.add_argument("--slot", type=int, default=1); ap.add_argument("--display", default=os.environ.get("DISPLAY", ":99"))
    ap.add_argument("--motor-antigo")
    a = ap.parse_args()
    compacto = {"TRS_UI_BATALHA": "compacto"}
    wide = {"CT_PRESENT_MOD": "widescreen=on", "CT_PRESENT_PROFILE": "16:9,0,0"}
    cenarios = [("4:3, correção ligada", a.motor, dict(compacto)),
                ("widescreen, correção ligada", a.motor, {**compacto, **wide}),
                ("widescreen, TRS_FAIXA_EFEITO=0 (controle negativo)", a.motor, {**compacto, **wide, "TRS_FAIXA_EFEITO": "0"})]
    if a.motor_antigo:
        cenarios.append(("widescreen, motor de antes da correção", a.motor_antigo, {**compacto, **wide}))
    res = []
    for nome, motor, env in cenarios:
        e = filmar(motor, a.dados, a.save, a.slot, env, a.display)
        if not e["luta"] or not e["quadros"]:
            print("a luta não começou em '%s'" % nome); return 2
        print("%-55s quadros %4d  amarelo na faixa (maior) %6d" % (nome, e["quadros"], e["melhor"]))
        res.append(e["melhor"])
    ok = True

    def item(cond, texto):
        nonlocal ok
        print(("OK    " if cond else "FALHA ") + texto); ok = ok and cond
    item(res[0] >= MINIMO, "4:3: o efeito aparece na faixa (>= %d)" % MINIMO)
    item(res[1] >= MINIMO, "widescreen: o efeito aparece na faixa (>= %d)" % MINIMO)
    item(res[2] * 4 <= res[1], "controle negativo: com a correção desligada a faixa volta a ser cortada (%d <= %d/4)" % (res[2], res[1]))
    if a.motor_antigo:
        item(res[3] * 4 <= res[1], "motor antigo: faixa cortada (%d <= %d/4)" % (res[3], res[1]))
    print("TUDO OK" if ok else "HÁ FALHAS")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
