"""Canonical ROM pointers shared by extraction tools and mod preparation.

C0-FF = first 4 MiB; 40-7D = expanded area in an 8 MiB image.
Reject WRAM banks and noncanonical aliases; do not change legacy HiROM mirrors.
"""
BASE_SIZE = 0x400000
EXPANDED_SIZE = 0x800000

def canonical_offset(addr, size):
    if not isinstance(addr, int) or not 0 <= addr <= 0xFFFFFF:
        return None
    bank, low = addr >> 16, addr & 0xFFFF
    if 0xC0 <= bank <= 0xFF:
        off = ((bank - 0xC0) << 16) | low
    elif 0x40 <= bank <= 0x7D and size == EXPANDED_SIZE:
        off = ((bank - 0x40) << 16) | BASE_SIZE | low
    else:
        return None
    return off if off < size else None


def code_pointer(rom, low_operand, bank_operand):
    """Read a 24-bit SNES ROM pointer split across 16-bit and 8-bit code operands.

    Operand locations are file offsets, not SNES addresses. Return the canonical
    file offset for the current 4/8 MiB image.
    """
    if low_operand < 0 or low_operand + 1 >= len(rom) or bank_operand < 0 or bank_operand >= len(rom):
        raise ValueError("operando de ponteiro fora da imagem")
    addr = (rom[bank_operand] << 16) | rom[low_operand] | (rom[low_operand + 1] << 8)
    off = canonical_offset(addr, len(rom))
    if off is None:
        raise ValueError("ponteiro SNES não canônico ou fora da imagem: $%06X" % addr)
    return off


def code_pointer_consensus(rom, sites):
    """Resolve redundant code references and reject disagreement instead of falling back."""
    if not sites:
        raise ValueError("nenhum operando de ponteiro informado")
    offsets = [code_pointer(rom, low, bank) for low, bank in sites]
    if any(off != offsets[0] for off in offsets[1:]):
        raise ValueError("referências de código discordam sobre a tabela: %s"
                         % ", ".join("$%06X" % off for off in offsets))
    return offsets[0]
