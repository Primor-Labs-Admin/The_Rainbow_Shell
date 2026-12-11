#!/usr/bin/env python3
"""ctmodapply: aplica um mod (mod.json) a uma COPIA da ROM, com as mesmas regras do godot/project/mods.gd
(SHA-1 da ROM, SHA-256 dos bytes trocados, stride, limites da ROM, opcao inteira ou nada).
Serve para testar mods com o nucleo em C, sem o Godot. Nunca altera a ROM de entrada.
Uso: python3 -I tools/ctmodapply.py ROM.sfc SAIDA.sfc MOD.json OPCAO [MOD2.json OPCAO2 ...]
Sai com codigo 1 (e nao grava) se alguma regra for violada."""
import sys, json, hashlib

def offset_of(addr):
    p = addr.strip().split(':')
    if len(p) != 2: return -1
    bank, a = int(p[0], 16), int(p[1], 16)
    if a < 0 or a > 0xFFFF: return -1
    if 0x40 <= bank <= 0x7D: return 0x400000 + (((bank - 0x40) << 16) | a)   # ROM ampliada (so com "rom_tamanho" na opcao)
    if bank < 0xC0 or bank > 0xFF: return -1
    return ((bank & 0x3F) << 16) | a

def apply(rom, mod, opt_id, sha1=None, original=None):
    original = rom if original is None else original
    out = bytearray(rom)
    opt = next((o for o in mod['options'] if o['id'] == opt_id), mod['options'][0])
    if not opt['patches']: return out, None
    novo_tam = int(opt.get('rom_tamanho', 0))          # ROM ampliada: acrescenta zeros ate este tamanho (so 8 MB por enquanto)
    if novo_tam:
        if novo_tam != 0x800000 or len(rom) not in (0x400000, 0x800000): return None, "rom_tamanho invalido (so 8388608, sobre a ROM de 4 MB ou ja ampliada)"
        out += bytes(novo_tam - len(out))     # varios mods podem ampliar: se ja tem 8 MB, nao acrescenta nada
    if 'rom_sha1' in mod and mod['rom_sha1'].lower() != (sha1 or hashlib.sha1(rom).hexdigest()): return None, "ROM diferente"
    for p in opt['patches']:
        off = offset_of(p['addr'])
        if 'copiar' in p:
            src = offset_of(p['copiar']); n = p.get('tamanho', 0)
            if not isinstance(n, int) or n < 1 or src < 0 or src + n > min(len(original), 0x400000):
                return None, 'copiar fora da ROM original'
            nb = bytes(original[src:src+n])
        else:
            nb = bytes(int(t, 16) for t in p['bytes'].replace(',', ' ').split())
        st = int(p.get('stride', 1))
        if off < 0: return None, "endereco invalido " + p['addr']
        if not nb or st < 1 or off + (len(nb) - 1) * st >= len(out): return None, "fora da ROM " + p['addr']
        old = bytes(rom[x] if x < len(rom) else 0 for x in (off + i * st for i in range(len(nb))))  # ROM de entrada; a parte nova (ROM ampliada) e zeros
        if 'orig_sha256' in p and p['orig_sha256'].lower() != hashlib.sha256(old).hexdigest(): return None, "bytes originais diferentes em " + p['addr']
        for i, b in enumerate(nb): out[off + i * st] = b
    return out, None

if __name__ == '__main__':
    rom = open(sys.argv[1], 'rb').read(); cur = rom; sha1 = hashlib.sha1(rom).hexdigest()  # o SHA-1 vale para a ROM de entrada, nao para a ja modificada
    args = sys.argv[3:]
    for i in range(0, len(args), 2):
        mod = json.load(open(args[i])); res, why = apply(bytes(cur), mod, args[i + 1], sha1, original=rom)
        if res is None: print("RECUSADO:", mod['id'], why); sys.exit(1)
        cur = bytes(res)
    open(sys.argv[2], 'wb').write(cur); print("ok:", sum(a != b for a, b in zip(rom, cur)), "bytes diferentes")
