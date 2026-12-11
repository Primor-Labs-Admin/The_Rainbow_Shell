#!/usr/bin/env python3
"""Prova com dados sintéticos; nenhuma ROM nem save real."""
import hashlib
import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'abalone/project'))
import migrar_saves as m


def arvore(p):
    return {str(f.relative_to(p)): hashlib.sha256(f.read_bytes()).hexdigest()
            for f in p.rglob('*') if f.is_file()}


class Migracao(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        env = patch.dict(os.environ, {'HOME': self.tmp.name, 'XDG_DATA_HOME': str(Path(self.tmp.name) / 'dados')})
        env.start()
        self.addCleanup(env.stop)
        self.velha = m.pasta_dados() / 'ctport' / 'saves_rainbow'
        self.nova = m.pasta_oficial()

    def preencher(self):
        (self.velha / 'backup').mkdir(parents=True)
        (self.velha / 'a.rsave').write_bytes(bytes(range(256)))
        (self.velha / 'backup' / 'b.rsave').write_bytes('fixture sintética'.encode())

    def test_copia_sha256_e_origem_intacta(self):
        self.preencher()
        antes = arvore(self.velha)
        self.assertEqual(len(antes), 2)
        self.assertEqual(m.migrar(), 2)
        self.assertEqual(arvore(self.nova), antes)
        self.assertEqual(arvore(self.velha), antes)

    def test_negativo_sem_origem(self):
        self.assertEqual(m.migrar(), 0)
        self.assertFalse(self.velha.exists())
        self.assertEqual(list(self.nova.parent.iterdir()), [self.nova])
        self.assertEqual(list(self.nova.iterdir()), [])

    def test_conflito_nao_sobrescreve(self):
        self.preencher()
        self.nova.mkdir(parents=True)
        (self.nova / 'a.rsave').write_bytes(b'novo')
        antes = arvore(self.velha)
        with self.assertRaises(ValueError):
            m.migrar()
        self.assertEqual((self.nova / 'a.rsave').read_bytes(), b'novo')
        self.assertEqual(arvore(self.velha), antes)
        self.assertFalse((self.nova.parent / '.trs-migracao-saves-rainbow-v1').exists())

    def test_segunda_execucao_preserva_progresso(self):
        self.preencher()
        m.migrar()
        (self.nova / 'a.rsave').write_bytes(b'progresso novo')
        self.assertEqual(m.migrar(), 0)
        self.assertEqual((self.nova / 'a.rsave').read_bytes(), b'progresso novo')

    def test_link_recusado(self):
        self.preencher()
        (self.velha / 'link').symlink_to(self.velha / 'a.rsave')
        with self.assertRaises(ValueError):
            m.migrar()
        self.assertFalse((self.nova / 'link').exists())

    # 11/12/2026: o Abalone deixou de se chamar "The Rainbow Shell — Time Egg"; a pasta dele é copiada também.
    def test_pasta_time_egg_copiada_com_importar_srm(self):
        antiga = m.pasta_dados() / 'The Rainbow Shell — Time Egg'
        (antiga / 'saves_rainbow').mkdir(parents=True)
        (antiga / 'importar_srm').mkdir()
        (antiga / 'saves_rainbow' / 'c.rsave').write_bytes(b'fixture time egg')
        (antiga / 'importar_srm' / 'x.srm').write_bytes(bytes(8192))
        (antiga / 'logs').mkdir()
        (antiga / 'logs' / 'godot.log').write_text('nao copiar')
        antes = arvore(antiga)
        self.assertEqual(m.migrar(), 2)
        self.assertEqual(arvore(self.nova), {'c.rsave': antes['saves_rainbow/c.rsave']})
        self.assertEqual(arvore(self.nova.parent / 'importar_srm'), {'x.srm': antes['importar_srm/x.srm']})
        self.assertFalse((self.nova.parent / 'logs').exists())
        self.assertEqual(arvore(antiga), antes)
        self.assertEqual(m.migrar(), 0)

    def test_falha_numa_origem_nao_impede_a_outra(self):
        self.preencher()
        self.nova.mkdir(parents=True)
        (self.nova / 'a.rsave').write_bytes(b'novo')
        antiga = m.pasta_dados() / 'The Rainbow Shell — Time Egg' / 'importar_srm'
        antiga.mkdir(parents=True)
        (antiga / 'y.srm').write_bytes(b'y')
        with self.assertRaises(ValueError):
            m.migrar()
        self.assertEqual((self.nova.parent / 'importar_srm' / 'y.srm').read_bytes(), b'y')
        self.assertEqual((self.nova / 'a.rsave').read_bytes(), b'novo')

    def test_nome_igual_ao_do_projeto_godot(self):
        projeto = Path(__file__).resolve().parents[2] / 'abalone/project/project.godot'
        linha = [l for l in projeto.read_text(encoding='utf-8').splitlines() if l.startswith('config/name=')]
        self.assertEqual(linha, ['config/name="%s"' % m.NOME_GODOT])
        self.assertNotIn('Time Egg', m.NOME_GODOT)


if __name__ == '__main__':
    unittest.main(verbosity=2)
