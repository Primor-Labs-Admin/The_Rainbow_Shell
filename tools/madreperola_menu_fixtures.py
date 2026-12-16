"""Original synthetic TUI1 menu layouts; no game data or captured game art."""
import sys
from pathlib import Path
from te_ui_teste import tui1, painel, texto, cursor, barra, icone

out = Path(sys.argv[1])
out.mkdir(parents=True, exist_ok=True)
pages = {
    "inventario": ("Inventário", ["Curativo", "Éter", "Reviver", "Antídoto"], ["12", "4", "2", "8"]),
    "equipamento": ("Equipamentos", ["Arma", "Elmo", "Armadura", "Acessório"], ["12", "8", "24", "+3"]),
    "tecnicas": ("Técnicas", ["Técnica A", "Técnica B", "Técnica C", "Técnica D"], ["2 MP", "4 MP", "6 MP", "8 MP"]),
    "loja": ("Comprar / Vender", ["Poção", "Éter", "Escudo", "Anel"], ["100", "200", "400", "600"]),
    "formacao": ("Formação", ["Herói A", "Herói B", "Herói C", "Reserva"], ["HP 120", "HP 96", "HP 88", "HP 70"]),
    "salvar": ("Salvamentos", ["Slot 1", "Slot 2", "Slot 3", "Voltar"], ["02:15", "04:35", "Vazio", ""]),
}
for n, (name, (heading, labels, values)) in enumerate(pages.items(), 1):
    recs = [painel(5, 5, 246, 33, 5), painel(5, 42, 246, 137, 0),
            painel(5, 183, 246, 36, 3, 180), painel(20, 65, 215, 22, 4),
            texto(20, 14, heading, 16, 4, 0, 26),
            texto(16, 192, "Ação / confirmação", 8, 0, 0, 26),
            texto(16, 204, "Exemplo sintético • sem ROM", 8, 1, 0, 27)]
    for j, (label, value) in enumerate(zip(labels, values)):
        y = 72 + j * 27
        recs.extend([icone(26, y, 0x20+j), texto(40, y, label, 8, 0 if j != 2 else 1, 0, 14),
                     texto(164, y, value, 8, 2 if j == 0 else 0, 1, 8)])
    recs += [cursor(10, 72), cursor(237, 148, 4), barra(130, 51, 60, 20, 100, 0, 3),
             barra(130, 55, 60, 60, 100, 1, 3), barra(130, 59, 60, 100, 100, 2, 3)]
    (out / (name+".ui")).write_bytes(tui1(n,256,224,1,recs))
    if n == 1:
        for kind in [0,2,3]:
            (out / ("scope%d.ui"%kind)).write_bytes(tui1(n,256,224,kind,recs))
        faded = bytearray(tui1(n,256,224,1,recs))
        faded[16] = 1
        (out / "black.ui").write_bytes(faded)
