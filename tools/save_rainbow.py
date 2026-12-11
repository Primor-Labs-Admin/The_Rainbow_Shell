#!/usr/bin/env python3
"""save_rainbow: importa os saves antigos (.srm do SNES) para o save nativo do The Rainbow Shell.

Uso (rode sempre com python3 -I):
  python3 -I tools/save_rainbow.py importar [--saida PASTA] [--refazer] arquivo.srm [...]
  python3 -I tools/save_rainbow.py conferir [--saida PASTA] arquivo.srm [...]
  python3 -I tools/save_rainbow.py ler arquivo.rsave
  python3 -I tools/save_rainbow.py listar arquivo.srm                         (JSON, para a interface)
  python3 -I tools/save_rainbow.py converter arquivo.srm SLOT [--saida PASTA] [--substituir]   (JSON)

O formato esta descrito em docs/SAVE_RAINBOW.md. Resumo:
  - um arquivo JSON por slot (extensao .rsave), com "formato", "versao", campos com nome e "conferencia" (SHA-256);
  - nenhum byte do slot se perde: o que ainda nao tem nome fica guardado como bytes brutos, com o endereco de origem;
  - a pasta de saida guarda tambem importacao.json (o que veio de cada .srm), para provar o caminho de volta.

Regras:
  - o .srm so e aberto para leitura ('rb'); a ferramenta nunca escreve nele;
  - a saida nao pode ficar dentro do repositorio (saves sao do usuario);
  - a importacao e unica: se importacao.json ja existe, recusa (use --refazer para importar de novo).
"""
import sys, os, json, hashlib, importlib.util

FORMATO = "rainbow-shell-save"
VERSAO = 1
SLOT = 0xA00
CARGA = 0x834                  # bytes que o jogo grava no slot (tabela FF:FA7B, 8 registros)
SRAM = 0x2000
ASSINATURA = 0xE41B            # FF/F9D8: palavra em 0x1FF8 + slot*2 quando o slot esta em uso
PERSONAGENS = ["Crono", "Marle", "Lucca", "Robo", "Frog", "Ayla", "Magus"]
NOMES_REGISTROS = PERSONAGENS + ["Epoch"]
PASTA_PADRAO = os.path.join(os.environ.get("XDG_DATA_HOME") or os.path.expanduser("~/.local/share"), "godot/app_userdata/The Rainbow Shell/saves_rainbow")

def migrar_pasta_padrao(saida):
    if os.path.abspath(os.path.expanduser(saida)) != PASTA_PADRAO:
        return
    p = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "abalone", "project", "migrar_saves.py")
    spec = importlib.util.spec_from_file_location("trs_migrar_saves", p)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    mod.migrar()


# ---------------------------------------------------------------- campos com nome
# (deslocamento, tamanho, nome, tipo). Tipos: u8, u16, u24 (little-endian), lista8 (lista de bytes), hex.
# O que nao esta numa tabela vira byte bruto, guardado com o endereco de WRAM de origem.

FICHA = [   # ficha de personagem, 0x50 bytes ($7E:2600 + id*0x50); fonte: motor/src/menu.h e menu.c (SH_*)
    (0x00, 1, "id_nome", "u8"),
    (0x01, 1, "id_personagem", "u8"),
    (0x03, 2, "hp", "u16"),
    (0x05, 2, "hp_max", "u16"),
    (0x07, 2, "mp", "u16"),
    (0x09, 2, "mp_max", "u16"),
    (0x0B, 7, "atributos_base", "lista8"),        # forca, vigor, velocidade, magia, precisao, esquiva, defesa magica
    (0x12, 1, "nivel", "u8"),
    (0x13, 3, "experiencia", "u24"),
    (0x27, 1, "elmo", "u8"),
    (0x28, 1, "armadura", "u8"),
    (0x29, 1, "arma", "u8"),
    (0x2A, 1, "acessorio", "u8"),
    (0x2B, 2, "experiencia_para_proximo", "u16"),
    (0x36, 7, "atributos_efetivos", "lista8"),    # base + equipamento (C2/916E)
    (0x3D, 1, "ataque", "u8"),
    (0x3E, 1, "defesa", "u8"),
    (0x3F, 2, "hp_max_efetivo", "u16"),
]

RELOGIO = [  # $7E:0400, 16 bytes no slot +0x5E3 (C2/85AE)
    (0x0, 1, "quadros", "u8"),
    (0x1, 1, "segundos", "u8"),
    (0x2, 2, "minutos_digitos", "lista8"),        # unidade, dezena
    (0x4, 2, "horas_digitos", "lista8"),          # unidade, dezena
    (0x6, 1, "estouro_99h59", "u8"),
    (0x7, 1, "parado", "u8"),
]

LOCAL = [    # $00:0100, 16 bytes no slot +0x5F3 (FF:FA7B registro 3; C2/D22C le local & 0x1FF)
    (0x0, 2, "local", "u16"),
    (0x2, 1, "x", "u8"),
    (0x3, 1, "y", "u8"),
    (0x4, 1, "bits", "u8"),
]

# Blocos do slot: (deslocamento no slot, tamanho, nome, endereco de origem na WRAM)
BLOCOS = [   # tabela FF:FA7B (motor/src/menu.c, CT_SAVE_RECS)
    (0x000, 0x5B0, "bloco_7E2400", 0x7E2400),
    (0x5B0, 0x033, "bloco_7E2C23", 0x7E2C23),
    (0x5E3, 0x010, "bloco_7E0400", 0x7E0400),
    (0x5F3, 0x010, "bloco_000100", 0x000100),
    (0x603, 0x200, "bloco_7F0000", 0x7F0000),
    (0x803, 0x002, "bloco_00027E", 0x00027E),
    (0x805, 0x011, "bloco_000290", 0x000290),
    (0x816, 0x01E, "bloco_7E2C7C", 0x7E2C7C),
]


def wram_de(off):
    """Endereco de WRAM de onde veio o byte `off` do slot."""
    for b, n, _, w in BLOCOS:
        if b <= off < b + n:
            return w + (off - b)
    return None


def ler_campos(buf, tabela):
    d, usados = {}, set()
    for off, n, nome, tipo in tabela:
        v = buf[off:off + n]
        if tipo == "u8": d[nome] = v[0]
        elif tipo == "u16": d[nome] = v[0] | v[1] << 8
        elif tipo == "u24": d[nome] = v[0] | v[1] << 8 | v[2] << 16
        elif tipo == "lista8": d[nome] = list(v)
        elif tipo == "hex": d[nome] = v.hex()
        usados.update(range(off, off + n))
    return d, usados


def gravar_campos(buf, base, d, tabela):
    for off, n, nome, tipo in tabela:
        v = d[nome]
        if tipo in ("u8", "u16", "u24"):
            if not (0 <= v < 1 << (8 * n)):
                raise ValueError("%s=%r nao cabe em %d byte(s) no formato SNES" % (nome, v, n))
            bs = bytes((v >> (8 * i)) & 0xFF for i in range(n))
        elif tipo == "lista8": bs = bytes(v)
        else: bs = bytes.fromhex(v)
        if len(bs) != n:
            raise ValueError("%s: tamanho %d, esperado %d" % (nome, len(bs), n))
        buf[base + off:base + off + n] = bs


def brutos(slot, usados, ini, fim):
    """Trechos contiguos de bytes sem nome em [ini, fim): {'7E2489': 'hex', ...} (chave = endereco de WRAM)."""
    out, i = {}, ini
    while i < fim:
        if i in usados:
            i += 1; continue
        j = i
        while j < fim and j not in usados:
            # nao junta bytes de blocos diferentes (enderecos de WRAM nao contiguos)
            if j > i and wram_de(j) != wram_de(j - 1) + 1:
                break
            j += 1
        out["%06X" % wram_de(i)] = slot[i:j].hex()
        i = j
    return out


def texto_nome(codigos):
    s = []
    for c in codigos:
        if c in (0x00, 0xFF): break
        if 0xA0 <= c <= 0xB9: s.append(chr(65 + c - 0xA0))
        elif 0xBA <= c <= 0xD3: s.append(chr(97 + c - 0xBA))
        elif c == 0xEF: s.append(" ")
        else: s.append("{%02X}" % c)
    return "".join(s)


# ---------------------------------------------------------------- slot -> documento

def slot_para_doc(slot):
    assert len(slot) == SLOT
    usados = set()
    doc = {}
    # inventario: 256 posicoes; tipo em +000, quantidade em +100. Guarda a ordem; tira os pares (0,0) do fim.
    itens = [{"id": slot[i], "qtd": slot[0x100 + i]} for i in range(256)]
    while itens and itens[-1]["id"] == 0 and itens[-1]["qtd"] == 0:
        itens.pop()
    doc["inventario"] = itens
    usados.update(range(0x000, 0x200))
    # personagens: 7 fichas de 0x50 em +200 e os nomes (8 registros de 6 bytes) em +5B0
    pers = []
    for i, nome in enumerate(PERSONAGENS):
        base = 0x200 + 0x50 * i
        f, u = ler_campos(slot[base:base + 0x50], FICHA)
        usados.update(base + x for x in u)
        f["bytes_sem_nome"] = brutos(slot, usados, base, base + 0x50)
        usados.update(range(base, base + 0x50))
        pers.append({"personagem": nome, "nome_codigos": slot[0x5B0 + 6 * i:0x5B6 + 6 * i].hex(),
                     "nome_texto": texto_nome(slot[0x5B0 + 6 * i:0x5B6 + 6 * i]), "ficha": f})
    doc["personagens"] = pers
    doc["epoch"] = {"nome_codigos": slot[0x5DA:0x5E0].hex(), "nome_texto": texto_nome(slot[0x5DA:0x5E0])}
    usados.update(range(0x5B0, 0x5E0))
    # Techs: grupos em $7E:2837 (37 bytes de bits; 0-6 sozinhos, 7-36 duplas e triplas; motor/src/menu.c CtMenuTechBits)
    doc["tecnicas_grupos"] = list(slot[0x437:0x437 + 37]); usados.update(range(0x437, 0x437 + 37))
    # equipe: $7E:2980, 9 lugares (3 ativos + 6 reserva; bit 7 = vazio)
    doc["equipe_ativa"] = list(slot[0x580:0x583])
    doc["equipe_reserva"] = list(slot[0x583:0x589]); usados.update(range(0x580, 0x589))
    doc["config_compactada"] = list(slot[0x590:0x593]); usados.update(range(0x590, 0x593))   # $2990-92 (C2/8133)
    doc["contador_saves"] = slot[0x59C] | slot[0x59D] << 8; usados.update((0x59C, 0x59D))   # $299C (FF/FA05)
    doc["marca_jornada"] = slot[0x59E]; usados.add(0x59E)                                     # $299E (FF/FA6B)
    doc["ouro"] = slot[0x5E0] | slot[0x5E1] << 8 | slot[0x5E2] << 16; usados.update(range(0x5E0, 0x5E3))
    r, u = ler_campos(slot[0x5E3:0x5F3], RELOGIO); usados.update(0x5E3 + x for x in u)
    doc["relogio"] = r
    lc, u = ler_campos(slot[0x5F3:0x603], LOCAL); usados.update(0x5F3 + x for x in u)
    doc["posicao"] = lc
    # flags de historia: $7F:0000, 512 bytes ($7F:0000 = contador de historia)
    doc["contador_historia"] = slot[0x603]
    doc["flags_historia"] = slot[0x604:0x803].hex(); usados.update(range(0x603, 0x803))
    doc["bytes_sem_nome"] = brutos(slot, usados, 0, CARGA)
    cauda = set(slot[CARGA:])
    if len(cauda) != 1:
        raise ValueError("cauda do slot (0x834-0x9FF) nao e uniforme: formato desconhecido")
    doc["preenchimento_cauda"] = slot[CARGA]
    return doc


def doc_para_slot(doc):
    s = bytearray(SLOT)
    s[CARGA:] = bytes([doc["preenchimento_cauda"]]) * (SLOT - CARGA)
    # bytes brutos primeiro; campos com nome por cima (nao se sobrepoem)
    def por_brutos(tab):
        for k, h in tab.items():
            w = int(k, 16)
            for b, n, _, wb in BLOCOS:
                if wb <= w < wb + n:
                    o = b + (w - wb); bs = bytes.fromhex(h)
                    s[o:o + len(bs)] = bs; break
            else:
                raise ValueError("endereco bruto fora dos blocos: " + k)
    por_brutos(doc["bytes_sem_nome"])
    for i, it in enumerate(doc["inventario"]):
        s[i] = it["id"]; s[0x100 + i] = it["qtd"]
    for i, p in enumerate(doc["personagens"]):
        base = 0x200 + 0x50 * i
        por_brutos(p["ficha"]["bytes_sem_nome"])
        gravar_campos(s, base, p["ficha"], FICHA)
        s[0x5B0 + 6 * i:0x5B6 + 6 * i] = bytes.fromhex(p["nome_codigos"])
    s[0x5DA:0x5E0] = bytes.fromhex(doc["epoch"]["nome_codigos"])
    s[0x437:0x437 + 37] = bytes(doc["tecnicas_grupos"])
    s[0x580:0x583] = bytes(doc["equipe_ativa"]); s[0x583:0x589] = bytes(doc["equipe_reserva"])
    s[0x590:0x593] = bytes(doc["config_compactada"])
    s[0x59C] = doc["contador_saves"] & 0xFF; s[0x59D] = doc["contador_saves"] >> 8
    s[0x59E] = doc["marca_jornada"]
    s[0x5E0:0x5E3] = bytes((doc["ouro"] >> (8 * i)) & 0xFF for i in range(3))
    gravar_campos(s, 0x5E3, doc["relogio"], RELOGIO)
    gravar_campos(s, 0x5F3, doc["posicao"], LOCAL)
    s[0x603] = doc["contador_historia"]
    s[0x604:0x803] = bytes.fromhex(doc["flags_historia"])
    return bytes(s)


def checksum_snes(slot):
    """FF/FBE7: soma ADC das palavras de 0x9FE ate 0x000, carry passando adiante."""
    a = c = 0
    for y in range(SLOT - 2, -1, -2):
        v = a + (slot[y] | slot[y + 1] << 8) + c
        c = 1 if v > 0xFFFF else 0
        a = v & 0xFFFF
    return a


def selo(doc):
    corpo = {k: v for k, v in doc.items() if k != "conferencia"}
    return hashlib.sha256(json.dumps(corpo, sort_keys=True, separators=(",", ":"), ensure_ascii=False).encode()).hexdigest()


def montar_save(slot_doc, origem):
    doc = {
        "formato": FORMATO,
        "versao": VERSAO,
        "jogo": "The Rainbow Shell",
        "origem": origem,
        "jogo_salvo": slot_doc,
        # Espaco para o que o SNES nao tinha. Vazio na importacao; o jogo nativo preenche.
        "rainbow": {"nomes_longos": {}, "textos": {}, "limites": {}, "extras": {}},
    }
    doc["conferencia"] = {"algoritmo": "sha256-json-canonico", "valor": selo(doc)}
    return doc


def validar(doc):
    """Confere formato, versao e selo. Devolve lista de problemas (vazia = ok)."""
    erros = []
    if doc.get("formato") != FORMATO: erros.append("formato desconhecido: %r" % doc.get("formato"))
    if doc.get("versao") != VERSAO: erros.append("versao %r (esta ferramenta le a %d)" % (doc.get("versao"), VERSAO))
    c = doc.get("conferencia", {})
    if c.get("valor") != selo(doc): erros.append("selo SHA-256 nao confere (arquivo alterado ou corrompido)")
    return erros


# ---------------------------------------------------------------- srm

def slot_em_uso(d, n):
    sig = d[0x1FF8 + 2 * n] | d[0x1FF9 + 2 * n] << 8
    guardado = d[0x1FF0 + 2 * n] | d[0x1FF1 + 2 * n] << 8
    calc = checksum_snes(d[n * SLOT:(n + 1) * SLOT])
    return sig == ASSINATURA, guardado, calc


def ler_srm(caminho):
    with open(caminho, "rb") as f:        # somente leitura
        d = f.read()
    if len(d) != SRAM:
        raise ValueError("%s: tamanho %d (esperado 8192)" % (caminho, len(d)))
    return d


def dentro_do_repo(pasta):
    raiz = os.path.realpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
    p = os.path.realpath(pasta)
    return p == raiz or p.startswith(raiz + os.sep)


def nome_base(caminho):
    b = os.path.basename(caminho)
    return b[:-4] if b.lower().endswith(".srm") else b


def cmd_importar(args):
    saida, refazer, arqs = PASTA_PADRAO, False, []
    i = 0
    while i < len(args):
        if args[i] == "--saida": saida = args[i + 1]; i += 2; continue
        if args[i] == "--refazer": refazer = True; i += 1; continue
        arqs.append(args[i]); i += 1
    if not arqs: print("importar: nenhum .srm"); return 2
    if dentro_do_repo(saida):
        print("importar: RECUSADO, a saida %s fica dentro do repositorio (saves sao do usuario)" % saida); return 2
    migrar_pasta_padrao(saida)
    manifesto = os.path.join(saida, "importacao.json")
    if os.path.exists(manifesto) and not refazer:
        print("importar: RECUSADO, ja importado (%s). Os .srm ficam de lado; use --refazer so se precisar." % manifesto)
        return 3
    os.makedirs(saida, exist_ok=True)
    man = {"formato": FORMATO + "-importacao", "versao": VERSAO, "arquivos": []}
    total = pulados = 0
    for a in arqs:
        d = ler_srm(a)
        sha = hashlib.sha256(d).hexdigest()
        reg = {"arquivo": os.path.basename(a), "sha256": sha,
               # o que fica fora dos 3 slots, para refazer o .srm byte a byte na conferencia
               "cartucho": {"ultimo_slot": d[0x1FE0], "contador_jornadas": d[0x1FE1],
                            "bytes_1FE0_1FEF": d[0x1FE0:0x1FF0].hex(),
                            "preenchimento": d[0x1E00], "fora_dos_slots_uniforme": len(set(d[0x1E00:0x1FE0])) == 1},
               "slots": []}
        for n in range(3):
            assinado, guardado, calc = slot_em_uso(d, n)
            s = d[n * SLOT:(n + 1) * SLOT]
            info = {"slot": n + 1, "assinado": assinado, "checksum_snes": guardado, "checksum_ok": guardado == calc}
            if not assinado:
                info["situacao"] = "vazio"
                info["preenchimento"] = s[0] if len(set(s)) == 1 else None
                info["checksum_bytes"] = d[0x1FF0 + 2 * n:0x1FF2 + 2 * n].hex()
                info["assinatura_bytes"] = d[0x1FF8 + 2 * n:0x1FFA + 2 * n].hex()
                if info["preenchimento"] is None:
                    info["bruto"] = s.hex()          # slot sem assinatura mas com dados: guarda tudo, nada se perde
                pulados += 1
            elif guardado != calc:
                info["situacao"] = "checksum ruim (nao importado)"
                pulados += 1
            else:
                origem = {"arquivo": os.path.basename(a), "sha256_srm": sha, "slot": n + 1,
                          "checksum_snes": guardado, "importado_por": "importador Rainbow Shell v%d" % VERSAO}
                doc = montar_save(slot_para_doc(s), origem)
                nome = "%s_slot%d.rsave" % (nome_base(a), n + 1)
                with open(os.path.join(saida, nome), "w", encoding="utf-8") as f:
                    json.dump(doc, f, ensure_ascii=False, indent=1)
                info["situacao"] = "importado"; info["save_nativo"] = nome
                total += 1
            reg["slots"].append(info)
        man["arquivos"].append(reg)
    with open(manifesto, "w", encoding="utf-8") as f:
        json.dump(man, f, ensure_ascii=False, indent=1)
    print("importar: %d slots importados, %d vazios ou recusados, de %d arquivo(s) -> %s" % (total, pulados, len(arqs), saida))
    return 0


def carregar_savescan():
    p = os.path.join(os.path.dirname(os.path.abspath(__file__)), "savescan.py")
    spec = importlib.util.spec_from_file_location("savescan", p)
    m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m)
    return m


def cmd_conferir(args):
    """Prova: (1) selo de cada save; (2) save -> slot igual ao .srm, byte a byte; (3) .srm inteiro refeito;
    (4) campos lidos por um leitor independente (tools/savescan.py) iguais aos do save nativo."""
    saida, arqs, i = PASTA_PADRAO, [], 0
    while i < len(args):
        if args[i] == "--saida": saida = args[i + 1]; i += 2; continue
        arqs.append(args[i]); i += 1
    migrar_pasta_padrao(saida)
    man = json.load(open(os.path.join(saida, "importacao.json"), encoding="utf-8"))
    por_nome = {r["arquivo"]: r for r in man["arquivos"]}
    sc = carregar_savescan()
    falhas = slots_ok = bytes_conf = campos_conf = srm_ok = 0
    for a in arqs:
        d = ler_srm(a)
        reg = por_nome.get(os.path.basename(a))
        if not reg: print("FALHA %s: nao esta na importacao" % a); falhas += 1; continue
        if hashlib.sha256(d).hexdigest() != reg["sha256"]:
            print("FALHA %s: o .srm mudou desde a importacao (SHA-256 diferente)" % a); falhas += 1
        refeito = bytearray([reg["cartucho"]["preenchimento"]]) * SRAM
        refeito[0x1FE0:0x1FF0] = bytes.fromhex(reg["cartucho"]["bytes_1FE0_1FEF"])
        scan = sc.scan(a)
        for info in reg["slots"]:
            n = info["slot"] - 1
            if info["situacao"] != "importado":
                if "bruto" in info: refeito[n * SLOT:(n + 1) * SLOT] = bytes.fromhex(info["bruto"])
                elif info["preenchimento"] is not None: refeito[n * SLOT:(n + 1) * SLOT] = bytes([info["preenchimento"]]) * SLOT
                refeito[0x1FF0 + 2 * n:0x1FF2 + 2 * n] = bytes.fromhex(info["checksum_bytes"])
                refeito[0x1FF8 + 2 * n:0x1FFA + 2 * n] = bytes.fromhex(info["assinatura_bytes"])
                continue
            doc = json.load(open(os.path.join(saida, info["save_nativo"]), encoding="utf-8"))
            erros = validar(doc)
            if erros:
                print("FALHA %s: %s" % (info["save_nativo"], "; ".join(erros))); falhas += 1; continue
            s = doc_para_slot(doc["jogo_salvo"])
            orig = d[n * SLOT:(n + 1) * SLOT]
            dif = [k for k in range(SLOT) if s[k] != orig[k]]
            bytes_conf += SLOT
            if dif:
                print("FALHA %s slot %d: %d byte(s) diferentes, primeiro em +%03X (WRAM %s)" % (
                    os.path.basename(a), n + 1, len(dif), dif[0], ("%06X" % wram_de(dif[0])) if wram_de(dif[0]) is not None else "cauda"))
                falhas += 1; continue
            cs = checksum_snes(s)
            refeito[n * SLOT:(n + 1) * SLOT] = s
            refeito[0x1FF0 + 2 * n] = cs & 0xFF; refeito[0x1FF1 + 2 * n] = cs >> 8
            refeito[0x1FF8 + 2 * n] = ASSINATURA & 0xFF; refeito[0x1FF9 + 2 * n] = ASSINATURA >> 8
            # (4) leitor independente
            si = scan["slots"][n]; js = doc["jogo_salvo"]
            pares = [("equipe", si["equipe_ids"], js["equipe_ativa"]),
                     ("contador_saves", si["contador_saves"], js["contador_saves"] & 0xFF),
                     ("ouro", si["ouro"], js["ouro"]),
                     ("local", si["mundo_local"], js["posicao"]["local"]),
                     ("x", si["x"], js["posicao"]["x"]), ("y", si["y"], js["posicao"]["y"]),
                     ("itens_distintos", si["itens_distintos"], sum(1 for it in js["inventario"] if it["qtd"]))]
            fichas = {p["personagem"]: p["ficha"] for p in js["personagens"]}
            for c in si["personagens"]:
                f = fichas[c["nome"]]
                pares += [(c["nome"] + ".nivel", c["nivel"], f["nivel"]), (c["nome"] + ".hp", c["hp"], f["hp"]),
                          (c["nome"] + ".hp_max", c["hp_max"], f["hp_max"]), (c["nome"] + ".mp", c["mp"], f["mp"]),
                          (c["nome"] + ".equip", c["equip"], [f["elmo"], f["armadura"], f["arma"], f["acessorio"]])]
            ruins = [p for p in pares if p[1] != p[2]]
            campos_conf += len(pares)
            if ruins:
                print("FALHA %s slot %d: campos diferentes do leitor independente: %s" % (os.path.basename(a), n + 1, ruins))
                falhas += 1; continue
            slots_ok += 1
        # (3) o .srm inteiro, refeito so a partir dos saves nativos e da importacao
        rd = [k for k in range(SRAM) if refeito[k] != d[k]]
        if rd:
            print("FALHA %s: .srm refeito difere em %d byte(s), primeiro em 0x%04X" % (os.path.basename(a), len(rd), rd[0]))
            falhas += 1
        else:
            srm_ok += 1
    print("conferir: %d slot(s) iguais byte a byte (%d bytes comparados), %d campo(s) iguais ao leitor independente, "
          "%d de %d .srm refeitos identicos, %d falha(s)" % (slots_ok, bytes_conf, campos_conf, srm_ok, len(arqs), falhas))
    return 1 if falhas else 0


# ---------------------------------------------------------------- interface para a UI (listar / converter)
# As duas funcoes nunca levantam excecao: devolvem {"ok": False, "erro": codigo, "mensagem": texto} quando algo falha.
# Codigos de erro: arquivo_nao_encontrado, arquivo_ilegivel, tamanho_invalido, slot_invalido, slot_vazio,
# checksum_errado, saida_no_repositorio, ja_existe.

def _erro(codigo, msg):
    return {"ok": False, "erro": codigo, "mensagem": msg}


def _abrir_para_ui(caminho):
    if not os.path.isfile(caminho):
        return None, _erro("arquivo_nao_encontrado", "Arquivo nao encontrado: %s" % caminho)
    try:
        with open(caminho, "rb") as f:
            d = f.read()
    except OSError as e:
        return None, _erro("arquivo_ilegivel", "Nao consegui ler o arquivo: %s" % e)
    if len(d) != SRAM:
        return None, _erro("tamanho_invalido", "Nao parece um save de Chrono Trigger do SNES: tem %d bytes, o esperado e 8192." % len(d))
    return d, None


def listar(caminho):
    """Resumo dos 3 slots de um .srm, para a tela de importacao."""
    d, e = _abrir_para_ui(caminho)
    if e: return e
    slots = []
    for n in range(3):
        assinado, guardado, calc = slot_em_uso(d, n)
        item = {"slot": n + 1}
        if not assinado:
            item["situacao"] = "vazio"
        elif guardado != calc:
            item["situacao"] = "checksum_errado"
        else:
            js = slot_para_doc(d[n * SLOT:(n + 1) * SLOT])
            fichas = js["personagens"]
            eq = [b for b in js["equipe_ativa"] if b < 7]
            r = js["relogio"]
            item.update({
                "situacao": "ok",
                "equipe": [{"personagem": fichas[b]["personagem"], "nome": fichas[b]["nome_texto"],
                            "nivel": fichas[b]["ficha"]["nivel"]} for b in eq],
                "tempo": "%d%d:%d%d" % (r["horas_digitos"][1], r["horas_digitos"][0], r["minutos_digitos"][1], r["minutos_digitos"][0]),
                "ouro": js["ouro"], "local": js["posicao"]["local"], "contador_saves": js["contador_saves"]})
        slots.append(item)
    return {"ok": True, "arquivo": os.path.basename(caminho), "sha256": hashlib.sha256(d).hexdigest(), "slots": slots}


def converter(caminho, slot, saida=PASTA_PADRAO, substituir=False):
    """Converte um slot (1 a 3) para um save nativo .rsave na pasta `saida`. Devolve {"ok": True, "arquivo": caminho}."""
    d, e = _abrir_para_ui(caminho)
    if e: return e
    if slot not in (1, 2, 3):
        return _erro("slot_invalido", "Slot %r nao existe; use 1, 2 ou 3." % (slot,))
    if dentro_do_repo(saida):
        return _erro("saida_no_repositorio", "A pasta de saida fica dentro do repositorio; saves sao do usuario.")
    try:
        migrar_pasta_padrao(saida)
    except (OSError, ValueError) as exc:
        return _erro("migracao_recusada", str(exc))
    n = slot - 1
    assinado, guardado, calc = slot_em_uso(d, n)
    if not assinado:
        return _erro("slot_vazio", "O slot %d esta vazio." % slot)
    if guardado != calc:
        return _erro("checksum_errado", "O slot %d esta corrompido (checksum %04X, calculado %04X)." % (slot, guardado, calc))
    s = d[n * SLOT:(n + 1) * SLOT]
    sha = hashlib.sha256(d).hexdigest()
    origem = {"arquivo": os.path.basename(caminho), "sha256_srm": sha, "slot": slot,
              "checksum_snes": guardado, "importado_por": "importador Rainbow Shell v%d" % VERSAO}
    doc = montar_save(slot_para_doc(s), origem)
    if doc_para_slot(doc["jogo_salvo"]) != s:        # nunca entrega um save que nao volta igual
        return _erro("conversao_divergente", "A conversao nao voltou igual ao original; nada foi gravado.")
    os.makedirs(saida, exist_ok=True)
    destino = os.path.join(saida, "%s_slot%d.rsave" % (nome_base(caminho), slot))
    if os.path.exists(destino) and not substituir:
        return _erro("ja_existe", "Este slot ja foi importado: %s" % destino)
    tmp = destino + ".tmp"
    with open(tmp, "w", encoding="utf-8") as f:
        json.dump(doc, f, ensure_ascii=False, indent=1)
    os.replace(tmp, destino)
    return {"ok": True, "arquivo": destino, "selo": doc["conferencia"]["valor"]}


def cmd_listar(args):
    r = listar(args[0]) if args else _erro("arquivo_nao_encontrado", "Falta o caminho do .srm.")
    print(json.dumps(r, ensure_ascii=False))
    return 0 if r["ok"] else 1


def cmd_converter(args):
    saida, subst, pos, i = PASTA_PADRAO, False, [], 0
    while i < len(args):
        if args[i] == "--saida": saida = args[i + 1]; i += 2; continue
        if args[i] == "--substituir": subst = True; i += 1; continue
        pos.append(args[i]); i += 1
    if len(pos) != 2:
        r = _erro("slot_invalido", "Uso: converter arquivo.srm SLOT [--saida PASTA] [--substituir]")
    else:
        try: sl = int(pos[1])
        except ValueError: sl = pos[1]
        r = converter(pos[0], sl, saida, subst)
    print(json.dumps(r, ensure_ascii=False))
    return 0 if r["ok"] else 1


def cmd_ler(args):
    doc = json.load(open(args[0], encoding="utf-8"))
    erros = validar(doc)
    js = doc["jogo_salvo"]
    eq = "+".join(PERSONAGENS[b] if b < 7 else "-" for b in js["equipe_ativa"])
    niv = ", ".join("%s %d" % (p["personagem"], p["ficha"]["nivel"]) for p in js["personagens"] if 0 < p["ficha"]["nivel"] <= 99)
    r = js["relogio"]
    print("%s v%d | %s slot %d | equipe %s | ouro %d | saves %d | local %03X (%d,%d) | tempo %d%d:%d%d | %s | %s" % (
        doc["formato"], doc["versao"], doc["origem"]["arquivo"], doc["origem"]["slot"], eq, js["ouro"], js["contador_saves"],
        js["posicao"]["local"], js["posicao"]["x"], js["posicao"]["y"], r["horas_digitos"][1], r["horas_digitos"][0],
        r["minutos_digitos"][1], r["minutos_digitos"][0], niv, "selo OK" if not erros else "; ".join(erros)))
    return 1 if erros else 0


def main(argv):
    cmds = {"importar": cmd_importar, "conferir": cmd_conferir, "ler": cmd_ler,
            "listar": cmd_listar, "converter": cmd_converter}
    if not argv or argv[0] not in cmds:
        print(__doc__); return 2
    try:
        return cmds[argv[0]](argv[1:])
    except (OSError, ValueError) as exc:
        print("Operação recusada: " + str(exc), file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
