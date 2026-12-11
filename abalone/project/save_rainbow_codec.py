#!/usr/bin/env python3
"""Codec v1 recuperado de tools/save_rainbow.py (ramo antigo de edições, 2ab7b3b).
Apenas as rotinas originais de conversão, sem a CLI antiga.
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
