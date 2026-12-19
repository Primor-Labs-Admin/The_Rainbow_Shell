#!/usr/bin/env python3
"""ipsimport: aplica, LOCALMENTE, um patch IPS de hack de fa (Schala Edition, CT+, Prophet's Guile...) a uma COPIA
da ROM do proprio jogador. Nada do hack nem do jogo entra no repositorio: o jogador traz o .ips e a ROM.
Uso:
  python3 -I tools/ipsimport.py info PATCH.ips
  python3 -I tools/ipsimport.py aplicar ROM.sfc PATCH.ips SAIDA.sfc [--esperado SHA1] [--com-cabecalho]
Regras: nunca altera a ROM de entrada; ROM com cabecalho de copiador (512 B) e detectada e o cabecalho e
tirado (a menos que o patch seja o 'Headered'); recusa sobrescrever a entrada; confere o SHA-1 final se dado."""
import sys, hashlib, os

CONHECIDOS = {  # SHA-1 da ROM depois do patch, publicados pelos proprios autores
    'schala-2.2': '8c2fecdc40d088f2860b694160a130d344cbaaef',
}
TAM_US = 0x400000

def ler_ips(d):
    if d[:5] != b'PATCH': raise ValueError('nao e IPS (falta PATCH)')
    p, regs, trunc = 5, [], None
    while True:
        if p + 3 > len(d): raise ValueError('IPS truncado (sem EOF)')
        if d[p:p+3] == b'EOF':
            if len(d) - (p + 3) == 3: trunc = int.from_bytes(d[p+3:p+6], 'big')
            break
        o = int.from_bytes(d[p:p+3], 'big'); s = int.from_bytes(d[p+3:p+5], 'big'); p += 5
        if s == 0:
            n = int.from_bytes(d[p:p+2], 'big'); v = d[p+2:p+3]; p += 3
            if len(v) != 1: raise ValueError('IPS RLE truncado')
            regs.append((o, v * n))
        else:
            b = d[p:p+s]
            if len(b) != s: raise ValueError('IPS registro truncado')
            regs.append((o, b)); p += s
    return regs, trunc

def tirar_cabecalho(rom, patch_com_cabecalho=False):
    if len(rom) % 0x8000 == 0x200 and not patch_com_cabecalho: return rom[0x200:], True
    return rom, False

def aplicar(rom, regs, trunc=None):
    fim = max([o + len(b) for o, b in regs] + [len(rom)])
    out = bytearray(rom) + bytes(fim - len(rom))
    for o, b in regs: out[o:o+len(b)] = b
    if trunc is not None: out = out[:trunc]
    return bytes(out)

def main(a):
    if len(a) >= 2 and a[0] == 'info':
        regs, tr = ler_ips(open(a[1], 'rb').read())
        print('registros', len(regs), 'bytes', sum(len(b) for _, b in regs), 'fim 0x%X' % max(o + len(b) for o, b in regs), 'trunc', tr)
        return 0
    if len(a) >= 4 and a[0] == 'aplicar':
        rom_p, ips_p, out_p = a[1:4]
        esp = a[a.index('--esperado') + 1].lower() if '--esperado' in a else None
        if esp in CONHECIDOS: esp = CONHECIDOS[esp]
        if os.path.abspath(out_p) in (os.path.abspath(rom_p), os.path.abspath(ips_p)): print('RECUSADO: saida igual a entrada'); return 1
        rom = open(rom_p, 'rb').read(); rom, tirou = tirar_cabecalho(rom, '--com-cabecalho' in a)
        if len(rom) not in (TAM_US, 0x600000, 0x800000): print('RECUSADO: tamanho de ROM inesperado', len(rom)); return 1
        regs, tr = ler_ips(open(ips_p, 'rb').read())
        out = aplicar(rom, regs, tr); h = hashlib.sha1(out).hexdigest()
        if esp and h != esp: print('RECUSADO: SHA-1 final', h, 'diferente do esperado', esp, '(ROM base errada?)'); return 1
        open(out_p, 'wb').write(out)
        print('ok: %d bytes, SHA-1 %s%s' % (len(out), h, ' (cabecalho de copiador removido)' if tirou else '')); return 0
    print(__doc__); return 2

if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
