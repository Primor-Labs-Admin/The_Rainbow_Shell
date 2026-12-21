#!/usr/bin/env python3
"""Mesma rota, quadro a quadro, com o motor embutido: o hash de cada quadro apresentado.

  te_quadros_prova.py --motor BIN --dados DIR --sram ARQ --slot N --env ARQ --rota ROTA --saida ARQ [VAR=valor ...]

O motor roda como no Abalone (TRS_EMBEDDED, quadro nativo TAF2) mas sem ritmo (CT_NOPACE) e com as teclas de cada
quadro pedidas por --walkpipe: duas execuções com a mesma rota veem os mesmos quadros. CT_OVERLAY_SHOT apontado para
um quadro que nunca chega deixa a execução "interativa", senão o motor sem ritmo ignora tela larga, 2.5D e voxel.

ROTA: "máscara:quadros,..." em hexadecimal (cima 10, baixo 20, esquerda 40, direita 80, A 100); ex.
"0:900,80:60,20:60" = 900 quadros parado (o save carrega), 60 para a direita, 60 para baixo.

A saída tem uma linha por quadro: número, hash (largura, altura e pixels) e tamanho. Para provar que uma otimização não
muda a imagem, rode com e sem ela (ex. CT_NO_WINBAKE=1) e compare as saídas com cmp. Nada do jogo é gravado: só hashes.
"""
import argparse, hashlib, os, shutil, struct, subprocess, sys, tempfile
from pathlib import Path


def main():
    ap = argparse.ArgumentParser()
    for a in ("--motor", "--dados", "--sram", "--env", "--rota", "--saida"): ap.add_argument(a, required=True)
    ap.add_argument("--slot", type=int, required=True)
    ap.add_argument("extra", nargs="*", help="VAR=valor a mais no ambiente do motor")
    a = ap.parse_args()
    sess = Path(tempfile.mkdtemp(prefix="trs-prova-", dir="/dev/shm" if os.path.isdir("/dev/shm") else None))
    work = Path(tempfile.mkdtemp(prefix="trs-prova-w-"))
    try:
        env = {k: v for k, v in os.environ.items() if not k.startswith(("CT_", "TRS_"))}
        for line in Path(a.env).read_text().splitlines():
            if "=" in line and not line.startswith("#"):
                k, v = line.split("=", 1)
                if k.startswith("CT_") and k not in ("CT_SRAM", "CT_DATA_DIR"): env[k] = v
        shutil.copy(a.sram, work / "s.srm")                       # o motor grava saves: sempre numa cópia
        sr = Path(a.sram).read_bytes()[:0x2000]
        env.update({"TRS_EMBEDDED": "1", "TRS_SESSION_DIR": str(sess), "TRS_HOST_PID": str(os.getpid()),
                    "TRS_HOST_FILTERS": "1", "TRS_FRAME_NATIVO": "1", "TRS_ABALONE_SESSION": "1", "TRS_UI_ABALONE": "1",
                    "CT_SRAM": str(work / "s.srm"), "CT_DATA_DIR": a.dados, "CT_NOPACE": "1",
                    "CT_OVERLAY_SHOT": str(work / "nunca.bmp") + "@999999999",
                    "SDL_VIDEODRIVER": "dummy", "SDL_AUDIODRIVER": "dummy", "TRS_BOOT_PICK": str(a.slot),
                    "TRS_BOOT_SLOT_SHA": hashlib.sha256(sr[(a.slot - 1) * 0xA00:a.slot * 0xA00]).hexdigest()})
        env.update(kv.split("=", 1) for kv in a.extra)
        (sess / "input").write_bytes(b"TAI1" + b"\0" * 56)
        teclas = []
        for tok in a.rota.split(","):
            m, n = tok.split(":"); teclas += [(int(m, 16), i == 0) for i in range(int(n))]
        p = subprocess.Popen([a.motor, "--assets", str(Path(a.dados) / "ct_assets.dat"), "--boot", "--walkpipe"], env=env,
                             stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=open(work / "motor.log", "w"),
                             text=True, bufsize=1)
        linhas = []; i = 0; fr = sess / "frame"
        for line in p.stdout:
            if not line.startswith("wk "): continue
            n = int(line.split()[1])
            try: raw = fr.read_bytes()
            except OSError: raw = b""
            if len(raw) > 32 and raw[:4] == b"TAF2":
                w, h = struct.unpack_from("<II", raw, 8)
                linhas.append("%d %s %dx%d" % (n, hashlib.sha1(raw[8:16] + raw[32:]).hexdigest()[:16], w, h))
            if i >= len(teclas):
                p.stdin.write("E\n"); p.stdin.flush(); break
            m, primeiro = teclas[i]; i += 1
            p.stdin.write("%x %d\n" % (m, 1 if primeiro else 0)); p.stdin.flush()
        p.kill(); p.wait()
        Path(a.saida).write_text("\n".join(linhas) + "\n")
        print("%s: %d quadros, %d diferentes" % (a.saida, len(linhas), len({l.split()[1] for l in linhas})))
        return 0 if linhas else 1
    finally:
        shutil.rmtree(sess, ignore_errors=True); shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
