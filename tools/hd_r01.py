"""Inventário gráfico local para CTAS v3. Não exporta imagens ou conteúdo bruto."""
import argparse
import csv
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import struct
import tempfile
from collections import Counter

spec = importlib.util.spec_from_file_location("ctsprites", Path(__file__).with_name("ctsprites.py"))
sprites = importlib.util.module_from_spec(spec)
spec.loader.exec_module(sprites)
TYPES = {
    1:"SCENE_PALETTE", 2:"SPRITE_PALETTE", 3:"SCENE_HEADER", 4:"PAL_ANIM",
    5:"TILESET12", 6:"TILESET3", 7:"MAP", 10:"ACTORS", 13:"SPRITEANIM",
    14:"FONT", 15:"SPRITE", 17:"WORLD", 18:"WORLDSPR", 19:"WINDOW",
    22:"PORTRAIT", 23:"NAMESPRITES", 24:"MENUFONT", 25:"NAMEWIN",
    27:"WORLDINTROSEED", 36:"LZ", 37:"TABLE"
}


def validate(data):
    if len(data) < 12 or data[:4] != b'CTAS':
        raise ValueError("Cabeçalho CTAS inválido")
    version, count = struct.unpack_from('<II', data, 4)
    start = 12 + count * 16
    if version != 3 or not 0 < count <= 100000 or start > len(data):
        raise ValueError("Versão ou diretório CTAS inválido")
    spans, keys = [], set()
    for t, i, off, size in struct.iter_unpack('<IIII', data[12:start]):
        if (t,i) in keys or off < start or off + size > len(data):
            raise ValueError("Entrada duplicada ou fora dos limites")
        keys.add((t,i))
        if size:
            spans.append((off, off+size))
    end = start
    for a,b in sorted(spans):
        if a < end:
            raise ValueError("Sobreposição de entradas")
        end = b


def inspect_file(path):
    with path.open('rb') as fh:
        if os.fstat(fh.fileno()).st_size > 512 * 1024**2:
            raise ValueError("CTAS excede 512 MiB")
    ct = sprites.Conteiner(path, validar=validate)
    records, warnings = [], []
    for (t,i), (off,size) in sorted(ct.e.items()):
        if t not in TYPES:
            continue
        blob = memoryview(ct.d)[off:off+size]
        records.append(dict(tipo=TYPES[t], id=i, bytes=size,
                            sha256=hashlib.sha256(blob).hexdigest()))
        if t == 15 and size < 52:
            raise ValueError("Cabeçalho de sprite incompleto")
        if t == 13:
            p = 1
            if not size:
                raise ValueError("Registro de animação vazio")
            for _ in range(blob[0]):
                if p >= size:
                    raise ValueError("Animação incompleta")
                p += 1 + 5*blob[p]
                if p > size:
                    raise ValueError("Passos de animação truncados")
    if not any(t==15 for t,i in ct.e):
        raise ValueError("Sem sprites de campo para inventariar")
    sheets, actors = sprites.mapa(ct)
    seen, blocks, pages = set(), 0, []
    for sheet in sheets:
        n = sheet["nblocos"]
        if n <= 0 or n > 32768 or blocks+n > 1000000:
            raise ValueError("Quantidade de blocos fora do orçamento")
        tiles = sprites.blocos_da_folha(ct, sheet)
        if len(tiles) != n:
            raise ValueError("Folha truncada")
        blocks += n
        seen.update(tiles)
        h = 8*((n+15)//16)
        pages.append(dict(folha=sheet["nome"], fonte=sheet["fonte"], blocos=n,
                          sprites=len(sheet["sprites"]), largura=128, altura=h,
                          largura_4x=512, altura_4x=4*h))
    rows, frames = [], []
    for a in actors:
        sequences = a["animacoes"]
        i = a["id"]
        if (13,i) not in ct.e:
            warnings.append(f"Sprite {i} sem registro tipo 13")
        required = 52 + 64*a["blocos_usados"] + 10*a["unidades_16px"]*a["quadros"]
        if ct.e[(15,i)][1] < required:
            warnings.append(f"Sprite {i} com tamanho inferior ao layout esperado")
        for k in range(a["quadros"]):
            frames.append(dict(sprite=i, folha=a["folha"], quadro=k,
                               paleta=a["paleta"], unidades_16px=a["unidades_16px"]))
        rows.append(dict(id=i, nome=a["nome"], folha=a["folha"], paleta=a["paleta"],
                         quadros=a["quadros"], sequencias=len(sequences),
                         passos=sum(map(len,sequences)), blocos=a["blocos_usados"]))
    summary = dict(sprites=len(rows), folhas=len(pages), blocos=blocks,
                   blocos_distintos=len(seen), repeticoes=blocks-len(seen),
                   folhas_compartilhadas=sum(p["sprites"]>1 for p in pages),
                   quadros_declarados=sum(r["quadros"] for r in rows),
                   sequencias=sum(r["sequencias"] for r in rows))
    return dict(formato="HD-R01/1", ct_assets_sha256=ct.sha256, resumo=summary,
                por_tipo=dict(Counter(r["tipo"] for r in records)), avisos=warnings,
                sprites=rows, quadros=frames, folhas=pages, recursos=records)


def export(report, base):
    base = base.resolve()
    if any((p/'.git').exists() for p in [base,*base.parents]):
        raise ValueError("Escolha uma saída fora do Git")
    base.mkdir(mode=0o700, parents=True, exist_ok=True)
    out = Path(tempfile.mkdtemp(dir=base, prefix="HD-R01-"))
    (out/'inventario.json').write_text(json.dumps(report,ensure_ascii=False,indent=2), encoding='utf8')
    for name in ('sprites','folhas','recursos','quadros'):
        rows = report[name]
        if not rows:
            continue
        with (out/(name+'.csv')).open('w',encoding='utf-8-sig',newline='') as f:
            writer = csv.DictWriter(f,fieldnames=list(rows[0]),delimiter=';')
            writer.writeheader()
            writer.writerows(rows)
    return out


def locate(home):
    found = set()
    for root in (home/'.local/share',home/'Downloads',home/'Documentos',home/'Jogos',
                 home/'.config',home/'.var/app',Path.cwd()):
        if not root.is_dir():
            continue
        for folder, dirs, files in os.walk(root):
            here = Path(folder)
            if '.git' in dirs or len(here.relative_to(root).parts) >= 8:
                dirs.clear()
            else:
                dirs[:] = [x for x in dirs if x not in ('Trash','.git','node_modules','Cache')]
            if 'ct_assets.dat' in files:
                f = here/'ct_assets.dat'
                if f.is_file() and not f.is_symlink():
                    found.add(f.resolve())
    if not found:
        raise ValueError("Abra o jogo uma vez ou indique --dat /caminho/ct_assets.dat")
    return max(found,key=lambda f:(f.stat().st_mtime_ns,str(f)))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--dat',type=Path,help='ct_assets.dat já importado pelo jogo')
    parser.add_argument('--saida',type=Path,default=Path.home()/'Rainbow-HD')
    args = parser.parse_args()
    try:
        path = args.dat or locate(Path.home())
        print("Entrada local", path)
        data = inspect_file(path)
        out = export(data,args.saida)
        print(json.dumps(data["resumo"],indent=2))
        print("Avisos",len(data["avisos"]), "| Relatório privado",out)
    except (OSError, ValueError, KeyError, IndexError, struct.error) as error:
        parser.error(f"Inventário interrompido. Confira a importação do jogo. {error}")


if __name__ == '__main__':
    main()
