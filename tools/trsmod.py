#!/usr/bin/env python3
"""trsmod: empacota e confere pacotes de mod do The Rainbow Shell (.trsmod = ZIP com uma pasta por mod).

    python3 -I tools/trsmod.py empacotar PASTA [PASTA ...] -o SAIDA.trsmod [--nome "Nome"] [--versao 1] [--rom ROM.sfc]
      (com --rom: tira do pacote as trocas que só repetem bytes da ROM, conferindo que o resultado não muda)
    python3 -I tools/trsmod.py conferir ARQ.trsmod [--rom ROM.sfc]

Desenho e regras: docs/MODS_SEPARADOS.md (seção 3). As mesmas regras estão no jogo (godot/project/mods.gd, pacote_conferir).
Com --rom: confere orig_sha256, recusa troca cujos bytes novos sejam iguais aos da ROM no mesmo lugar e roda o varredor
tools/ctvarre_rom.py (janela 24) no pacote extraído numa pasta temporária. A ROM só é lida.
Sai com 0 e "PACOTE OK" se tudo passar; 1 com a lista dos problemas.
"""
import hashlib
import json
import os
import re
import subprocess
import sys
import stat
import tempfile
import zipfile

FORMATO = "trsmod/1"
EXT_OK = {"json", "png", "webp", "mp3", "ogg", "wav", "txt", "md", "ctme"}
EXT_PROIBIDA = {"sfc", "smc", "srm", "state", "ctmd", "dat"}
MAX_ARQS = 2000
MAX_BYTES = 256 * 1024 * 1024
FORA_DO_PACOTE = {"spec.json", "SHA256SUMS"}   # fonte de desenvolvimento (pode citar o texto original): o jogo só lê mod.json
ID_RE = re.compile(r'^[a-z0-9_]{1,40}$')
AQUI = os.path.dirname(os.path.abspath(__file__))


def offset_of(addr):
    p = addr.strip().split(":")
    if len(p) != 2:
        return -1
    try:
        bank, a = int(p[0], 16), int(p[1], 16)
    except ValueError:
        return -1
    if not 0 <= a <= 0xFFFF:
        return -1
    if 0x40 <= bank <= 0x7D:          # ROM ampliada (só vale em opção com "rom_tamanho")
        return 0x400000 + (((bank - 0x40) << 16) | a)
    if not 0xC0 <= bank <= 0xFF:
        return -1
    return ((bank & 0x3F) << 16) | a


def _bytes(p):
    try:
        return bytes.fromhex(p["bytes"].replace(",", " "))
    except ValueError:
        return b""


def _novos(p, rom):
    """Bytes que a troca escreve: os do campo bytes, ou o trecho da ROM ORIGINAL indicado por copiar/tamanho."""
    if "copiar" in p:
        src, n = offset_of(p["copiar"]), int(p.get("tamanho", 0))
        if rom is None or src < 0 or n < 1 or src + n > len(rom) or src >= 0x400000:
            return b""
        return bytes(rom[src:src + n])
    return _bytes(p)


JANELA = 24      # mesmo tamanho do varredor (tools/ctvarre_rom.py)


def _trechos(nb, rom):
    """Divide bytes em pedaços: ('novo', bytes) ou ('rom', origem, tamanho) para corridas >= JANELA iguais à ROM
    (com pelo menos 8 valores diferentes, como o varredor)."""
    out, k, ini = [], 0, 0
    while k + JANELA <= len(nb):
        jan = nb[k:k + JANELA]
        j = rom.find(jan) if len(set(jan)) >= 8 else -1
        if j < 0 or j >= 0x400000:
            k += 1
            continue
        L = JANELA
        while k + L < len(nb) and j + L < len(rom) and nb[k + L] == rom[j + L]:
            L += 1
        if k > ini:
            out.append(("novo", nb[ini:k]))
        out.append(("rom", j, L))
        k += L
        ini = k
    if ini < len(nb):
        out.append(("novo", nb[ini:]))
    return out


def _endereco(off):
    if off >= 0x400000:
        off -= 0x400000
        return "%02X:%04X" % (0x40 + (off >> 16), off & 0xFFFF)
    return "%02X:%04X" % (0xC0 + (off >> 16), off & 0xFFFF)


def aplicar(rom, opcao):
    """Imagem da ROM com a opção aplicada (como mods.gd apply, sem conferências). None se alguma troca for inválida."""
    ext = int(opcao.get("rom_tamanho", 0))
    img = bytearray(rom) + bytearray(max(0, ext - len(rom)))
    for p in opcao["patches"]:
        o, nb, st = offset_of(p["addr"]), _novos(p, rom), int(p.get("stride", 1))
        if o < 0 or not nb or st < 1 or o + (len(nb) - 1) * st >= len(img):
            return None
        for i, b in enumerate(nb):
            img[o + i * st] = b
    return bytes(img)


copiados = [0]      # bytes trocados por "copiar" no último empacotamento


def limpar(m, rom):
    """Tira as trocas que só repetem os bytes da ROM (não mudam nada e seriam cópia de trecho do jogo).
    Só tira a que não encosta em outra troca da mesma opção, e confere que a imagem final é idêntica. Devolve quantas tirou."""
    tirou = 0
    for o in m["options"]:
        if not o["patches"]:
            continue
        dono = {}
        for i, p in enumerate(o["patches"]):
            off, nb, st = offset_of(p["addr"]), _bytes(p), int(p.get("stride", 1))
            for k in range(len(nb)):
                dono.setdefault(off + k * st, set()).add(i)
        fora = set()
        for i, p in enumerate(o["patches"]):
            off, nb, st = offset_of(p["addr"]), _bytes(p), int(p.get("stride", 1))
            if off < 0 or not nb or off + (len(nb) - 1) * st >= len(rom):
                continue
            if bytes(rom[off + k * st] for k in range(len(nb))) == nb and all(dono[off + k * st] == {i} for k in range(len(nb))):
                fora.add(i)
        antes = aplicar(rom, o)
        novas = []
        for i, p in enumerate(o["patches"]):
            if i in fora:
                continue
            nb, st, off = _bytes(p), int(p.get("stride", 1)), offset_of(p["addr"])
            pedacos = _trechos(nb, rom) if st == 1 and "copiar" not in p else [("novo", nb)]
            if len(pedacos) == 1 and pedacos[0][0] == "novo":
                novas.append(p)
                continue
            pos = 0
            for pd in pedacos:
                q = {"addr": _endereco(off + pos)}
                n = len(pd[1]) if pd[0] == "novo" else pd[2]
                if pd[0] == "novo":
                    q["bytes"] = pd[1].hex(" ").upper()
                else:
                    q["copiar"], q["tamanho"] = _endereco(pd[1]), pd[2]
                    copiados[0] += pd[2]
                if off + pos + n <= len(rom):      # hash dos bytes que a troca cobre (não é cópia), como as trocas originais
                    q["orig_sha256"] = hashlib.sha256(rom[off + pos:off + pos + n]).hexdigest()
                novas.append(q)
                pos += n
        if len(novas) == len(o["patches"]) and not fora:
            continue
        novo = dict(o, patches=novas)
        if antes is None or aplicar(rom, novo) != antes:
            raise SystemExit("ERRO: limpar mudaria o resultado de %s/%s; nada empacotado" % (m["id"], o["id"]))
        o["patches"] = novas
        tirou += len(fora)
    return tirou


def validar_mod(m):
    if not isinstance(m, dict):
        return "mod.json inválido (não é um objeto)"
    for k in ("id", "name"):
        if not isinstance(m.get(k), str) or not m[k]:
            return "falta o campo '%s'" % k
    ops = m.get("options")
    if not isinstance(ops, list) or not ops:
        return "falta a lista 'options'"
    ids = set()
    for o in ops:
        if not isinstance(o, dict) or not all(isinstance(o.get(k), t) for k, t in (("id", str), ("name", str), ("patches", list))):
            return "opção inválida (precisa de id, name e patches)"
        if o["id"] in ids:
            return "opção repetida: " + o["id"]
        ids.add(o["id"])
        for p in o["patches"]:
            if not isinstance(p, dict) or not isinstance(p.get("addr"), str) or not (
                    isinstance(p.get("bytes"), str) or (isinstance(p.get("copiar"), str) and isinstance(p.get("tamanho"), int))):
                return "troca inválida na opção '%s' (precisa de addr e bytes, ou copiar e tamanho)" % o["id"]
    return ""


RETRATOS_NOMES = ("crono", "marle", "lucca", "robo", "frog", "ayla", "magus", "epoch")   # abalone/project/retratos.gd


def retratos_arquivos():
    """Os 15 PNG do conjunto de retratos (capacidade "retratos"): oito retratos e sete figuras (o Epoch só tem retrato)."""
    return (["retratos/rosto/%s.png" % n for n in RETRATOS_NOMES] +
            ["retratos/corpo/%s.png" % n for n in RETRATOS_NOMES[:7]])


def retrato_png_valido(b, rosto):
    """Mesmas regras de retratos.gd (png_valido): só o cabeçalho; retrato quadrado RGB/RGBA 256..1024, figura RGBA."""
    if len(b) < 57 or len(b) > 4 * 1024 * 1024 or b[:8] != b"\x89PNG\r\n\x1a\n" or b[12:16] != b"IHDR":
        return False
    w, h = int.from_bytes(b[16:20], "big"), int.from_bytes(b[20:24], "big")
    if b[24] != 8 or b[26] or b[27] or b[28]:
        return False
    if rosto:
        return w == h and 256 <= w <= 1024 and b[25] in (2, 6)
    return b[25] == 6 and w >= 64 and 128 <= h <= 1024 and w <= 1024


def mapa_edicoes_valido(b):
    """Same CTME v1/v2 bounds as the native launcher; never parse ROM data."""
    if len(b) < 12 or len(b) > 1048576 or b[:4] != b"CTME":
        return False
    ver = int.from_bytes(b[4:8], "little")
    count = int.from_bytes(b[8:12], "little")
    at = 20 if ver == 2 else 12
    if ver not in (1, 2) or count > 98304 or len(b) != at + count * 6:
        return False
    active = count > 0
    if ver == 2:
        if any(v >= 8 and v != 255 for v in b[12:20]):
            return False
        active = active or any(v != 255 for v in b[12:20])
    seen = set()
    for i in range(at, len(b), 6):
        row = b[i:i+6]
        if row[0] >= 8 or row[1] >= 2 or row[2] >= 96 or row[3] >= 64 or row[5] != 0 or row[:4] in seen:
            return False
        seen.add(row[:4])
    return active


def conferir(caminho, rom=None):
    """Devolve (lista_de_problemas, info). Lista vazia = pacote bom."""
    erros, mods = [], {}
    try:
        z = zipfile.ZipFile(caminho)
    except (zipfile.BadZipFile, OSError) as e:
        return ["não é um ZIP legível (%s)" % e], {}
    infos = [i for i in z.infolist() if not i.is_dir()]
    if not infos:
        erros.append("pacote vazio (0 arquivos)")
    if len(infos) > MAX_ARQS:
        erros.append("arquivos demais (%d > %d)" % (len(infos), MAX_ARQS))
    if sum(i.file_size for i in infos) > MAX_BYTES:
        erros.append("grande demais (mais de 256 MiB descompactado)")
    pastas = {}
    vistos = set()
    for i in infos:
        n = i.filename
        if n in vistos:
            erros.append("arquivo duplicado: " + n)
            continue
        vistos.add(n)
        modo = stat.S_IFMT(i.external_attr >> 16)
        if modo not in (0, stat.S_IFREG) or i.flag_bits & 1:
            erros.append("arquivo especial ou criptografado: " + n)
            continue
        if n.startswith("/") or "\\" in n or ".." in n.split("/") or ":" in n:
            erros.append("caminho perigoso: " + n)
            continue
        ext = n.rsplit(".", 1)[-1].lower() if "." in n.split("/")[-1] else ""
        if ext in EXT_PROIBIDA:
            erros.append("arquivo proibido (%s): %s" % (ext, n))
            continue
        if ext == "ctme" and (len(n.split("/")) != 2 or n.split("/")[-1] != "mapa.ctme"):
            erros.append("arquivo CTME fora do perfil: " + n)
            continue
        if ext not in EXT_OK:
            erros.append("extensão não aceita: " + n)
            continue
        if n == "pacote.json":
            continue
        if "/" not in n:
            erros.append("arquivo fora de uma pasta de mod: " + n)
            continue
        pastas.setdefault(n.split("/")[0], []).append(n)
    try:
        pj = json.loads(z.read("pacote.json").decode("utf-8"))
        if not isinstance(pj, dict) or pj.get("formato") != FORMATO or not isinstance(pj.get("mods"), list) or not all(isinstance(x, str) for x in pj["mods"]) or len(pj["mods"]) != len(set(pj["mods"])) or set(pj["mods"]) != set(pastas):
            erros.append("pacote.json: formato ou lista de mods divergente")
    except (KeyError, ValueError, UnicodeDecodeError, RuntimeError, zipfile.BadZipFile):
        erros.append("pacote.json ausente ou inválido")
    if erros:
        z.close()
        return erros, {}
    for pasta, arqs in sorted(pastas.items()):
        if pasta + "/mod.json" not in arqs:
            erros.append("pasta sem mod.json: " + pasta)
            continue
        try:
            m = json.loads(z.read(pasta + "/mod.json").decode("utf-8"))
        except (ValueError, UnicodeDecodeError):
            erros.append("%s/mod.json não é JSON válido" % pasta)
            continue
        why = validar_mod(m)
        if why:
            erros.append("%s: %s" % (pasta, why))
            continue
        if not ID_RE.match(m["id"]) or m["id"] != pasta:
            erros.append("%s: o id do mod (%s) tem que ser igual ao nome da pasta e só ter a-z 0-9 _" % (pasta, m["id"]))
            continue
        map_file = pasta + "/mapa.ctme"
        declared = False
        for idx, o in enumerate(m["options"]):
            if "mapa_edicoes" in o:
                declared = True
                if idx == 0 or o["mapa_edicoes"] != "mapa.ctme" or o["patches"] or any(k in o for k in ("core", "voz", "sprites", "catalogo_interface", "mapa_voz", "rom_tamanho")):
                    erros.append(pasta + ": edições de mapa inválidas ou ativas por padrão")
            for k, v in (o.get("voz") or {}).items():
                for f in (v if isinstance(v, list) else [v] if isinstance(v, str) else []):
                    if pasta + "/" + f not in arqs:
                        erros.append("%s: a opção '%s' cita o áudio %s, que não está no pacote" % (pasta, o["id"], f))
            if "retratos" in o:
                if idx == 0 or o["retratos"] != "retratos" or o["patches"] or len(o) != 4:
                    erros.append(pasta + ": retratos inválidos ou ativos por padrão")
                for f in retratos_arquivos():
                    if pasta + "/" + f not in arqs or not retrato_png_valido(z.read(pasta + "/" + f), "/rosto/" in f):
                        erros.append("%s: retrato ausente ou inválido: %s" % (pasta, f))
            sp = o.get("sprites")
            if isinstance(sp, str) and not any(a.startswith(pasta + "/" + sp + "/") and a.endswith(".png") for a in arqs):
                erros.append("%s: a opção '%s' cita a pasta de sprites %s, sem PNG no pacote" % (pasta, o["id"], sp))
            if rom is not None:
                limite = max(len(rom), int(o.get("rom_tamanho", 0)))
                for p in o["patches"]:
                    off = offset_of(p["addr"])
                    nb = _novos(p, rom)
                    st = int(p.get("stride", 1))
                    if off < 0 or not nb or st < 1 or off + (len(nb) - 1) * st >= limite:
                        erros.append("%s: troca inválida ou fora da ROM em %s" % (pasta, p["addr"]))
                        continue
                    velho = bytes(rom[off + i * st] if off + i * st < len(rom) else 0 for i in range(len(nb)))
                    if "orig_sha256" in p and p["orig_sha256"].lower() != hashlib.sha256(velho).hexdigest():
                        erros.append("%s: os bytes da ROM em %s não são os esperados (ROM diferente?)" % (pasta, p["addr"]))
                    elif nb == velho and "copiar" not in p:
                        erros.append("%s: a troca em %s repete os bytes da ROM (cópia de trecho do jogo)" % (pasta, p["addr"]))
        if declared:
            try:
                if z.getinfo(map_file).file_size > 1048576 or not mapa_edicoes_valido(z.read(map_file)):
                    erros.append(pasta + ": CTME inválido")
            except (KeyError, RuntimeError, zipfile.BadZipFile):
                erros.append(pasta + ": CTME ausente ou inválido")
        elif map_file in arqs:
            erros.append(pasta + ": mapa não declarado")
        mods[pasta] = m
    z.close()
    return erros, {"mods": sorted(mods), "arquivos": len(infos), "bytes": sum(i.file_size for i in infos)}


def varrer(caminho, rom_path):
    """Extrai numa pasta temporária e roda o varredor da ROM (janela 24). Devolve a lista de achados."""
    with tempfile.TemporaryDirectory() as t:
        with zipfile.ZipFile(caminho) as z:
            for i in z.infolist():
                if not i.is_dir() and ".." not in i.filename.split("/") and not i.filename.startswith("/"):
                    z.extract(i, t)
        r = subprocess.run([sys.executable, "-I", os.path.join(AQUI, "ctvarre_rom.py"), t, rom_path, "24"],
                           capture_output=True, text=True)
        achados = [l.replace(t + "/", "") for l in r.stdout.splitlines() if l.startswith("ACHADO")]
        if r.returncode != 0 and not achados:
            return ["varredor falhou (código %d); auditoria inconclusiva" % r.returncode]
        if r.returncode == 0 and not any(l.startswith("arquivos ") for l in r.stdout.splitlines()):
            return ["varredor não apresentou resumo; auditoria inconclusiva"]
        return achados


def empacotar(pastas, saida, nome, versao, rom=None):
    ids, limpos = [], 0
    with zipfile.ZipFile(saida + ".tmp", "w", zipfile.ZIP_DEFLATED) as z:
        for p in pastas:
            p = p.rstrip("/")
            mid = os.path.basename(p)
            ids.append(mid)
            for raiz, dirs, arqs in os.walk(p):
                dirs.sort()
                for a in sorted(arqs):
                    if a.startswith(".") or a.startswith("_") or a in FORA_DO_PACOTE:
                        continue
                    full = os.path.join(raiz, a)
                    rel = mid + "/" + os.path.relpath(full, p).replace(os.sep, "/")
                    zi = zipfile.ZipInfo(rel, date_time=(2026, 1, 1, 0, 0, 0))   # data fixa: o mesmo pacote dá o mesmo ZIP
                    zi.compress_type = zipfile.ZIP_DEFLATED
                    with open(full, "rb") as f:
                        dado = f.read()
                    if rom is not None and a == "mod.json" and raiz == p:
                        m = json.loads(dado.decode("utf-8"))
                        antes_cop = copiados[0]
                        n = limpar(m, rom)
                        if n or copiados[0] != antes_cop:
                            limpos += n
                            dado = (json.dumps(m, ensure_ascii=False, indent=1) + "\n").encode("utf-8")
                    z.writestr(zi, dado)
        pj = {"formato": FORMATO, "nome": nome or ids[0], "versao": versao, "mods": ids}
        zi = zipfile.ZipInfo("pacote.json", date_time=(2026, 1, 1, 0, 0, 0))
        z.writestr(zi, json.dumps(pj, ensure_ascii=False, indent=1) + "\n")
    os.replace(saida + ".tmp", saida)
    if limpos:
        print("trocas que só repetiam a ROM, tiradas do pacote (resultado idêntico, conferido): %d" % limpos)
    if copiados[0]:
        print("bytes iguais a trechos da ROM trocados por \"copiar\" (resultado idêntico, conferido): %d" % copiados[0])
    return ids


def main():
    a = sys.argv[1:]
    if not a or a[0] not in ("empacotar", "conferir"):
        print(__doc__)
        return 2

    def opt(nome, padrao=None):
        if nome in a:
            i = a.index(nome)
            v = a[i + 1]
            del a[i:i + 2]
            return v
        return padrao
    if a[0] == "empacotar":
        saida, nome, versao, rp = opt("-o"), opt("--nome", ""), opt("--versao", "1"), opt("--rom")
        pastas = a[1:]
        if not saida or not pastas:
            print("uso: trsmod.py empacotar PASTA [...] -o SAIDA.trsmod")
            return 2
        rom = open(rp, "rb").read() if rp else None
        ids = empacotar(pastas, saida, nome, versao, rom)
        erros, info = conferir(saida, rom)
        print("empacotado: %s (%d mods: %s; %d arquivos; %d bytes)" % (saida, len(ids), ", ".join(ids), info.get("arquivos", 0), os.path.getsize(saida)))
        for e in erros:
            print("PROBLEMA:", e)
        return 1 if erros else 0
    rom_path = opt("--rom")
    rom = open(rom_path, "rb").read() if rom_path else None
    erros, info = conferir(a[1], rom)
    if rom_path and not erros:
        erros += ["trecho da ROM dentro do pacote: " + x for x in varrer(a[1], rom_path)]
    for e in erros:
        print("PROBLEMA:", e)
    if info:
        print("mods: %s; arquivos: %d; bytes: %d" % (", ".join(info["mods"]) or "-", info["arquivos"], info["bytes"]))
    print("PACOTE OK" if not erros else "PACOTE RECUSADO (%d problemas)" % len(erros))
    return 0 if not erros else 1


if __name__ == "__main__":
    sys.exit(main())
