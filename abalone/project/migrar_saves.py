#!/usr/bin/env python3
"""Migração única das pastas do Abalone no Linux: cópia verificada, sem sobrescrever e sem apagar a origem.

A pasta do Abalone (user:// do Godot) segue o config/name de project.godot. Ela já se chamou "ctport" e, até
11/12/2026, "The Rainbow Shell — Time Egg"; agora é "The Rainbow Shell". Cada origem antiga é copiada uma vez,
com marcador próprio; a origem nunca é movida nem apagada.
"""
import hashlib
import os
from pathlib import Path
import shutil
import stat
import tempfile


def pasta_dados():
    base = Path(os.environ.get('XDG_DATA_HOME') or Path.home() / '.local/share')
    return base / 'godot/app_userdata'


NOME_GODOT = 'The Rainbow Shell'   # igual a config/name em project.godot (o teste confere)

# (pasta antiga dentro de app_userdata, pasta nova dentro do user:// atual, marcador). Ordem importa: a origem mais
# recente primeiro; um conflito com uma origem mais antiga preserva os dois arquivos e é avisado.
TRABALHOS = (
    ('The Rainbow Shell — Time Egg/saves_rainbow', 'saves_rainbow', '.trs-migracao-saves-rainbow-time-egg-v1'),
    ('ctport/saves_rainbow', 'saves_rainbow', '.trs-migracao-saves-rainbow-v1'),  # nome legado só para leitura
    ('The Rainbow Shell — Time Egg/importar_srm', 'importar_srm', '.trs-migracao-importar-srm-time-egg-v1'),
)


def pasta_oficial():
    return pasta_dados() / NOME_GODOT / 'saves_rainbow'


def hash_arquivo(path):
    with path.open('rb') as f:
        h = hashlib.sha256()
        for bloco in iter(lambda: f.read(65536), b''):
            h.update(bloco)
        return h.digest()


def pasta_segura(path):
    path.mkdir(parents=True, exist_ok=True)
    if path.is_symlink() or not path.is_dir():
        raise ValueError('Pasta de saves insegura: ' + str(path))


def copiar(origem, destino):
    if origem.is_symlink() or not stat.S_ISREG(origem.stat().st_mode):
        raise ValueError('Origem não é arquivo regular: ' + str(origem))
    digest = hash_arquivo(origem)
    if os.path.lexists(destino):
        if destino.is_symlink() or not destino.is_file() or hash_arquivo(destino) != digest:
            raise ValueError('Conflito de saves; ambos preservados: ' + str(destino))
        return
    fd, temp = tempfile.mkstemp(prefix='.trs-migracao-', dir=destino.parent)
    tmp = Path(temp)
    try:
        with os.fdopen(fd, 'wb') as out, origem.open('rb') as src:
            shutil.copyfileobj(src, out)
            out.flush()
            os.fsync(out.fileno())
        if hash_arquivo(tmp) != digest or hash_arquivo(origem) != digest:
            raise ValueError('Origem mudou durante a cópia: ' + str(origem))
        os.link(tmp, destino)  # publicação exclusiva; nunca sobrescreve
        dfd = os.open(destino.parent, os.O_RDONLY | os.O_DIRECTORY)
        try:
            os.fsync(dfd)
        finally:
            os.close(dfd)
    finally:
        tmp.unlink()


def migrar_um(antiga, nova, marcador):
    if os.path.lexists(marcador):
        if marcador.is_symlink() or not marcador.is_file():
            raise ValueError('Marcador de migração inseguro')
        return 0
    if not os.path.lexists(antiga):
        return 0
    if antiga.is_symlink() or antiga.parent.is_symlink() or not antiga.is_dir():
        raise ValueError('Pasta antiga insegura: ' + str(antiga))
    pasta_segura(nova)
    total = 0
    for item in sorted(antiga.rglob('*')):
        alvo = nova / item.relative_to(antiga)
        if item.is_symlink():
            raise ValueError('Link recusado na pasta antiga: ' + str(item))
        if item.is_dir():
            pasta_segura(alvo)
        else:
            pasta_segura(alvo.parent)
            copiar(item, alvo)
            total += 1
    with marcador.open('x', encoding='utf-8') as f:
        f.write('Migração concluída; origem preservada.\n')
    return total


def migrar():
    """Roda todas as cópias; uma que falha não impede as outras. Erros juntos no fim (ValueError)."""
    raiz = pasta_dados() / NOME_GODOT
    pasta_segura(raiz)
    pasta_segura(pasta_oficial())
    total, erros = 0, []
    for origem, destino, marca in TRABALHOS:
        try:
            total += migrar_um(pasta_dados() / origem, raiz / destino, raiz / marca)
        except (OSError, ValueError) as exc:
            erros.append(str(exc))
    if erros:
        raise ValueError('; '.join(erros))
    return total


if __name__ == '__main__':
    try:
        print('Migração de saves Rainbow: %d arquivo(s) verificado(s).' % migrar())
    except (OSError, ValueError) as exc:
        raise SystemExit('Migração recusada: ' + str(exc))
