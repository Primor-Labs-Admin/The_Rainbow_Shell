#!/usr/bin/env python3
"""Prova do "cursor vai para quem ficou pronto" (TRS_CURSOR_SEGUE=1) na luta de dentro do Lavos (1999 d.C.).

Roda o cartucho (oráculo build/ct.exe) e o motor (build/TheRainbowShell) do MESMO estado, com o MESMO controle, e lê
quadro a quadro a fila de quem está pronto ($A6D9..$A6DF), quem escolhe ($95D5) e onde a mão está desenhada (a faixa de
$0CC0, ladrilhos 60-63). Cenários:

  1. controle (opção desligada, A apertado o tempo todo): motor = cartucho, evento por evento.
  2. parado (opção desligada): regra do original, a mão fica com Crono quando Marle e Lucca ficam prontas.
  3. parado (opção ligada): a mão vai para Marle (quadro 3448) e depois para Lucca (3480).
  4. card mexido (ligada, Baixo no card de Crono antes de Marle ficar pronta): a mão fica com Crono.
  5. troca à mão (ligada, a mão foi para Marle e o jogador apertou Direita para Crono): Lucca pronta não rouba.
  6. A apertado o tempo todo (ligada): a mesma sequência de eventos da opção desligada (nada muda para quem joga rápido).

Precisa de uma cópia de motor/ já montada (python3 tools/setup.py --rom ROM), FORA do repositório: o estado de partida é
feito do save 16 do autor e nada dele pode ir para o Git.

    python3 tests/rainbow/cursor_segue_prova.py --motor /caminho/da/copia/motor --save saves/2026-11-26_ctsave16_lavos.srm

Sai 0 com todos os itens OK; 1 se algum falhar. Cada execução do cartucho fica no cache do playthrough.
"""
import argparse, json, os, shutil, subprocess, sys

RECEITA = 'zz_user_lavos16'
ENTRADA = '(10:200,110:2,10:20,1:2,0:6,(100:2,0:10)*8)*8,10:200,110:2,10:20'   # entra na luta e fica 8 voltas no A
PADS = {
    'a_sempre': '(10:200,110:2,10:20,1:2,0:6,(100:2,0:10)*8)*30',
    'parado':   ENTRADA + ',0:1800,(20:2,0:30)*2,0:600',
    'mexido':   ENTRADA + ',0:170,20:2,0:1628,0:600',                 # Baixo no card de Crono por volta do quadro 3000
    'troca':    ENTRADA + ',0:626,80:2,0:1172,0:600',                 # Direita por volta do quadro 3456 (Marle -> Crono)
}
MON = [('loc', '7E0100', '0100', 2), ('cur', '7E95D5', '95D5', 1), ('q', '7EA6D9', 'A6D9', 7),
       ('tsel', '7E9609', '9609', 1), ('sub', '7E95DB', '95DB', 1), ('rdy', '7EB03A', 'B03A', 3),
       ('a013', '7EA013', 'A013', 1), ('strip', '7E0CC0', '0CC0', 384)]
MAO = {0: '0,1', 1: '6,7', 2: '12,13'}   # colunas da mão na faixa: Crono, Marle, Lucca


def quadros(tl):
    tl = sorted(tl, key=lambda x: x[0])
    st, i, out = {}, 0, []
    for f in range(max(f for f, _ in tl) + 1):
        while i < len(tl) and tl[i][0] <= f:
            st = dict(tl[i][1]); i += 1
        out.append(st)
    return out


def mao(strip):
    b = bytes.fromhex(strip)
    cols = {c for r in range(6) for c in range(32) if r * 0x40 + c * 2 < len(b) and 0x60 <= b[r * 0x40 + c * 2] <= 0x63}
    return ','.join(map(str, sorted(cols)))


def eventos(tl):
    prev, ev = None, []
    for f, st in enumerate(quadros(tl)):
        if not st:
            continue
        q = bytes.fromhex(st['q'])
        key = ('campo',) if q[0] == 0x80 else (st['cur'], q[:3].hex(), '%02X' % q[4], q[5], st['sub'], st['tsel'],
                                                 mao(st['strip']), st['rdy'], st['a013'])
        if key != prev:
            ev.append((f, key)); prev = key
    return ev


def mao_em(ev, f):
    k = None
    for g, key in ev:
        if g > f:
            break
        k = key
    return k[6] if k and len(k) > 1 else None


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--motor', required=True, help='cópia de motor/ montada com tools/setup.py --rom (fora do Git)')
    ap.add_argument('--save', required=True, help='saves/2026-11-26_ctsave16_lavos.srm (do repositório privado)')
    a = ap.parse_args()
    motor = os.path.abspath(a.motor)
    if os.path.realpath(motor).startswith(os.path.realpath(os.path.dirname(os.path.dirname(os.path.dirname(__file__))))):
        sys.exit('A cópia do motor precisa ficar fora do repositório (o estado de partida vem de um save).')
    os.makedirs(os.path.join(motor, 'saves', 'user'), exist_ok=True)
    shutil.copyfile(a.save, os.path.join(motor, 'saves', 'user', os.path.basename(a.save)))
    rec = {'name': RECEITA, 'doc': 'SÓ LOCAL (nunca no Git): save 16 do autor, entrada 1 (dentro do Lavos, 1DA).',
           'steps': [['sram_file', 'saves/user/' + os.path.basename(a.save)], ['power_on', 133],
                     ['pad', '0:300,8:2,0:120,100:2,0:300']], 'expect': {'loc': '0x1DA'}}
    with open(os.path.join(motor, 'tools', 'recipes', RECEITA + '.json'), 'w') as f:
        json.dump(rec, f, indent=2)
    subprocess.run([sys.executable, 'tools/recipes.py', 'make', RECEITA], cwd=motor, check=True)
    inicio = os.path.join(motor, 'build', 'recipes', RECEITA + '.state')

    sys.path.insert(0, os.path.join(motor, 'tools'))
    os.chdir(motor)
    import playthrough as pt
    pt.MON = MON
    pt.SHOTS = range(0, 1)

    def porto(pad, liga):
        if liga:
            os.environ['TRS_CURSOR_SEGUE'] = '1'
        else:
            os.environ.pop('TRS_CURSOR_SEGUE', None)
        tl, _ = pt.port_timeline(inicio, pt.expand(PADS[pad]))
        return eventos(tl)

    res = []

    def item(nome, ok, detalhe):
        res.append(ok)
        print('%s  %s  (%s)' % ('OK  ' if ok else 'FALHA', nome, detalhe))

    cart = eventos(pt.oracle_timeline(inicio, pt.expand(PADS['a_sempre'])))
    off = porto('a_sempre', False)
    # (o motor abre a luta 15 quadros antes do cartucho, já conhecido: compara-se da luta montada em diante)
    c2, o2 = [e for e in cart if e[0] >= 2800], [e for e in off if e[0] >= 2800]
    item('1 controle: desligada = cartucho', c2 == o2 and len(c2) > 50, '%d eventos do cartucho, %d do motor' % (len(c2), len(o2)))

    p_off = porto('parado', False)
    item('2 parado, desligada: mão fica com Crono', mao_em(p_off, 3460) == MAO[0] and mao_em(p_off, 3500) == MAO[0],
         'mão em 3460 = %s, em 3500 = %s' % (mao_em(p_off, 3460), mao_em(p_off, 3500)))
    p_on = porto('parado', True)
    item('3 parado, ligada: mão vai para Marle e depois Lucca',
         mao_em(p_on, 3447) == MAO[0] and mao_em(p_on, 3460) == MAO[1] and mao_em(p_on, 3500) == MAO[2],
         'mão em 3447 = %s, 3460 = %s, 3500 = %s' % (mao_em(p_on, 3447), mao_em(p_on, 3460), mao_em(p_on, 3500)))
    m_on = porto('mexido', True)
    item('4 card mexido, ligada: mão fica com Crono', mao_em(m_on, 3460) == MAO[0] and mao_em(m_on, 3500) == MAO[0],
         'mão em 3460 = %s, 3500 = %s' % (mao_em(m_on, 3460), mao_em(m_on, 3500)))
    t_on = porto('troca', True)
    item('5 troca à mão, ligada: Lucca não rouba', mao_em(t_on, 3450) == MAO[1] and mao_em(t_on, 3500) == MAO[0],
         'mão em 3450 = %s, 3500 = %s' % (mao_em(t_on, 3450), mao_em(t_on, 3500)))
    on = porto('a_sempre', True)
    item('6 A o tempo todo, ligada = desligada', on == off and len(on) > 50, '%d eventos ligada, %d desligada' % (len(on), len(off)))

    print('\n%d de %d itens OK' % (sum(res), len(res)))
    sys.exit(0 if all(res) else 1)


if __name__ == '__main__':
    main()
