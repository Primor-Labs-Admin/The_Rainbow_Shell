#!/usr/bin/env python3
"""ctmodmotor: a ponte de mods do The Rainbow Shell para o motor nativo, caminho 2 (etapa B4, docs/MODS_MOTOR.md).

O motor nativo não lê a ROM em execução: ele lê o ct_assets.dat que a primeira execução monta da ROM do jogador. Muita
coisa lá dentro (janelas, telas de menu, fontes) já vem desenhada pela montagem. Então um mod de bytes da ROM só aparece
no motor nativo se os dados forem montados de novo com o mod. Esta ferramenta faz isso UMA vez por mod, na máquina do
jogador, e guarda só a DIFERENÇA:

  1. lê a ROM do jogador e confere o SHA-1 (o de sempre);
  2. aplica a opção do mod numa cópia EM MEMÓRIA (tools/ctmodapply.py: hash dos bytes originais, opção inteira ou nada);
  3. monta os dados dessa imagem com o setup do motor (o mesmo da primeira execução), numa pasta de trabalho;
  4. compara entrada por entrada com o ct_assets.dat puro e grava em <dados>/mods/<id>=<opcao>.ctmd só as entradas que
     mudaram, cada uma com o hash da entrada pura (o motor recusa se o ct_assets.dat do jogador for outro).

Tudo fica na pasta do jogador (padrão ~/.local/share/the-rainbow-shell/motor), nunca no repositório: o .ctmd tem bytes desenhados
a partir do jogo. O repositório guarda só o mod.json (bytes novos) e o sombra.json.

  python3 -I tools/ctmodmotor.py montar ID=OPCAO [--rom rom/ct_usa.sfc] [--base DIR] [--mods-dir DIR] [--manter] [--sem-reaproveitar]
        (B5: reaproveita os estados puros das receitas que não leem os bytes do mod; --sem-reaproveitar refaz tudo)
  python3 -I tools/ctmodmotor.py montar ID=OPCAO ID2=OPCAO2 ... [--paralelo N]
        (B5: várias montagens lado a lado, N de cada vez; padrão: metade dos núcleos)
  python3 -I tools/ctmodmotor.py montar A=x+B=y
        (B5: mods montados JUNTOS numa diferença só, A=x+B=y.ctmd: para dois mods que mudam a mesma entrada dos dados)
  python3 -I tools/ctmodmotor.py diferenca PURO.dat MOD.dat SAIDA.ctmd     (só o passo 4)
  python3 -I tools/ctmodmotor.py ver ARQ.ctmd                             (lista o que um .ctmd muda: tipo, id, bytes)
  python3 -I tools/ctmodmotor.py sombra ID [--descricao TEXTO]             (escreve mods/ID/sombra.json: as faixas que
                                                                           as opções do mod trocam, para o modo sombra)

Formato .ctmd (little-endian): "CTMD", versão u32 = 1, quantidade u32; por entrada:
  tipo u32, id u32, tamanho_puro u32 (0xFFFFFFFF = entrada nova), sha256_puro[32], tamanho_novo u32,
  quantidade_de_trechos u32, trechos {pos u32, n u32, bytes[n]} aplicados sobre a cópia da entrada pura.
"""
import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import time

AQUI = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(AQUI, 'tools'))
import ctmodapply  # noqa: E402

ROM_SHA1 = 'de5822f4f2f7a55acb8926d4c0eaa63d5d989312'
NOVA = 0xFFFFFFFF


def le_conteiner(caminho):
    d = open(caminho, 'rb').read()
    if d[:4] != b'CTAS':
        sys.exit('não é um ct_assets.dat: %s' % caminho)
    n = struct.unpack_from('<I', d, 8)[0]
    ent = {}
    for k in range(n):
        t, i, o, ln = struct.unpack_from('<4I', d, 12 + 16 * k)
        ent[(t, i)] = d[o:o + ln]
    return ent


def trechos(a, b):
    """Trechos de b que diferem de a (mesmo tamanho), juntando diferenças a menos de 8 bytes."""
    out, i, n = [], 0, len(b)
    while i < n:
        if a[i] == b[i]:
            i += 1
            continue
        j = i
        k = i
        while k < n and k - j <= 8:
            if a[k] != b[k]:
                j = k
            k += 1
        out.append((i, b[i:j + 1]))
        i = j + 1
    return out


def tabelas_da_imagem(a, b, img):
    """As tabelas da ROM (tipo 37) saem da IMAGEM com o mod, nunca do recorte da montagem: a montagem com o mod pode
    recortar as tabelas de outro jeito (mais curtas), e um byte que deixasse de ser coberto viraria 0 no motor sem ROM
    (medido: o fundo do menu X mudou assim). Cada tabela pura fica com o mesmo tamanho e os bytes da imagem; uma tabela
    que só a montagem com o mod tem entra inteira, também da imagem."""
    for k in list(b):
        if k[0] == 37:
            del b[k]
    for k, v in a.items():
        if k[0] == 37:
            b[k] = img[k[1]:k[1] + len(v)]
    return b


def diferenca(puro, mod, saida, img=None):
    a, b = le_conteiner(puro), le_conteiner(mod)
    if img is not None:
        novas = {k: v for k, v in b.items() if k[0] == 37 and k not in a}
        b = tabelas_da_imagem(a, b, img)
        for k, v in novas.items():
            b[k] = img[k[1]:k[1] + len(v)]
    sumiram = [k for k in a if k not in b]
    outras = [k for k in sumiram if k[0] != 37]
    if outras:
        sys.exit('RECUSADO: o mod tira %d entrada(s) dos dados (ex.: tipo %d id %d); a ponte só sabe tirar tabelas da ROM'
                 % (len(outras), outras[0][0], outras[0][1]))
    for k in sumiram:            # tabela da ROM (tipo 37) que a montagem com o mod recortou de outro jeito: fica vazia
        b[k] = b''               # (o romview ignora tabela de tamanho 0; as novas tabelas cobrem os mesmos bytes)
    regs, total = [], 0
    for chave in sorted(b):
        nb = b[chave]
        if chave in a and a[chave] == nb:
            continue
        pa = a.get(chave)
        if pa is not None and len(pa) == len(nb) and nb:
            tr = trechos(pa, nb)
        else:
            tr = [(0, nb)] if nb else []
        total += sum(len(x) for _, x in tr)
        regs.append((chave, pa, nb, tr))
    with open(saida, 'wb') as f:
        f.write(b'CTMD' + struct.pack('<II', 1, len(regs)))
        for (t, i), pa, nb, tr in regs:
            f.write(struct.pack('<III', t, i, NOVA if pa is None else len(pa)))
            f.write(hashlib.sha256(pa or b'').digest())
            f.write(struct.pack('<II', len(nb), len(tr)))
            for pos, x in tr:
                f.write(struct.pack('<II', pos, len(x)) + x)
    tipos = {}
    for (t, _), _, _, tr in regs:
        tipos[t] = tipos.get(t, 0) + 1
    print('diferença: %d entrada(s) mudaram, %d byte(s) novos; por tipo: %s'
          % (len(regs), total, ', '.join('%d:%d' % kv for kv in sorted(tipos.items())) or '-'))
    print('gravado: %s (%d bytes)' % (saida, os.path.getsize(saida)))
    return len(regs)


def ver(caminho):
    d = open(caminho, 'rb').read()
    if d[:4] != b'CTMD':
        sys.exit('não é um .ctmd')
    n = struct.unpack_from('<I', d, 8)[0]
    p = 12
    for _ in range(n):
        t, i, lp = struct.unpack_from('<III', d, p); p += 12 + 32
        ln, nt = struct.unpack_from('<II', d, p); p += 8
        tot = 0
        for _ in range(nt):
            _, c = struct.unpack_from('<II', d, p); p += 8 + c; tot += c
        print('tipo %3d id %6d  %s -> %d bytes, %d trecho(s), %d byte(s) novos'
              % (t, i, 'nova' if lp == NOVA else '%d' % lp, ln, nt, tot))
    print('%d entrada(s)' % n)


def montar_varios(pedido, args):
    """B5: várias opções de mod de uma vez, N montagens lado a lado (cada uma na sua pasta de trabalho, nada em comum
    além da montagem pura, que só é lida). O tempo de uma montagem é quase todo replay e geradores em fila; com
    núcleos sobrando, montar em paralelo é o ganho seguro (o .ctmd de cada uma é o mesmo da montagem sozinha)."""
    import concurrent.futures
    i = args.index('--paralelo') if '--paralelo' in args else -1
    n = int(args[i + 1]) if i >= 0 else max(1, (os.cpu_count() or 2) // 2)
    resto = [a for k, a in enumerate(args) if a not in pedido and not (i >= 0 and k in (i, i + 1))]
    base = os.path.abspath(resto[resto.index('--base') + 1]) if '--base' in resto else os.path.abspath(
        os.environ.get('CT_MOTOR_DIR', os.path.expanduser('~/.local/share/the-rainbow-shell/motor')))
    os.makedirs(os.path.join(base, 'montagem'), exist_ok=True)
    t0 = time.time()

    def um(p):
        log = os.path.join(base, 'montagem', '%s.log' % canonico(p))
        t = time.time()
        with open(log, 'w') as lf:
            rc = subprocess.run([sys.executable, '-I', os.path.abspath(__file__), 'montar', p] + resto,
                                stdout=lf, stderr=subprocess.STDOUT).returncode
        return p, rc, time.time() - t, log

    falhas = 0
    with concurrent.futures.ThreadPoolExecutor(max_workers=n) as ex:
        for p, rc, dt, log in ex.map(um, pedido):
            linha = [x for x in open(log, encoding='utf-8', errors='replace') if x.startswith('diferença:')]
            print('%-24s %s em %d s (medido)%s' % (p, 'OK' if rc == 0 else 'FALHOU (código %d, veja %s)' % (rc, log),
                                                   dt, '; ' + linha[-1].strip() if linha else ''))
            falhas += rc != 0
    print('%d montagem(ns), %d lado a lado: %d s no total (medido)' % (len(pedido), n, time.time() - t0))
    if falhas:
        sys.exit(1)


def montar(args):
    # Valores de opções são caminhos, não pedidos (um diretório pode conter '=')
    pedido = []
    i = 0
    while i < len(args):
        a = args[i]
        if a in ('--rom', '--base', '--mods-dir', '--paralelo'):
            if i + 1 >= len(args):
                sys.exit('RECUSADO: falta valor de ' + a)
            i += 2
            continue
        if a in ('--manter', '--sem-reaproveitar'):
            i += 1
            continue
        if a.startswith('--'):
            sys.exit('RECUSADO: opção desconhecida ' + a)
        canonico(a)  # valida antes de usar como nome de arquivo
        pedido.append(a)
        i += 1
    opt = lambda k, pad=None: args[args.index(k) + 1] if k in args and args.index(k) + 1 < len(args) else pad  # noqa: E731
    if len(pedido) > 1:
        return montar_varios(pedido, args)
    if len(pedido) != 1:
        sys.exit('uso: montar ID=OPCAO [--rom ROM] [--base DIR] [--manter]')
    nome = canonico(pedido[0])
    rom_p = opt('--rom', os.path.join(AQUI, 'rom', 'ct_usa.sfc'))
    base = os.path.abspath(opt('--base', os.environ.get('CT_MOTOR_DIR', os.path.expanduser('~/.local/share/the-rainbow-shell/motor'))))
    if base == AQUI or base.startswith(AQUI + os.sep):
        sys.exit('ERRO: a pasta de dados não pode ficar dentro do repositório')
    puro = os.path.join(base, 'ct_assets.dat')
    oraculo = os.path.join(base, 'arvore', 'build', 'ct')
    for p, o in ((puro, 'ct_assets.dat puro (rode scripts/motor_build.sh)'), (oraculo, 'oráculo build/ct')):
        if not os.path.exists(p):
            sys.exit('ERRO: falta %s: %s' % (o, p))
    mods_dir = opt('--mods-dir', os.environ.get('CT_MODS_DIR'))
    rom, img = imagem_com_mod(rom_p, nome, mods_dir=mods_dir)
    trocados = sum(x != y for x, y in zip(rom, img))
    sha_mod = hashlib.sha1(img).hexdigest()
    print('mod %s: %d byte(s) trocados na cópia em memória (SHA-1 da imagem %s)' % (nome, trocados, sha_mod[:12]))
    trab = os.path.join(base, 'montagem', nome)
    shutil.rmtree(trab, ignore_errors=True)
    arv = os.path.join(trab, 'arvore')
    shutil.copytree(os.path.join(AQUI, 'motor'), arv, symlinks=True)
    rom_mod = os.path.join(trab, 'imagem_com_mod.sfc')
    open(rom_mod, 'wb').write(img)
    if '--sem-reaproveitar' not in args:
        reaproveitar_receitas(os.path.join(base, 'arvore'), arv, rom, img, sha_mod)
    env = dict(os.environ, CT_ROM_PONTE_SHA1=sha_mod, PYTHONDONTWRITEBYTECODE='1')
    t0 = time.time()
    log = os.path.join(trab, 'setup.log')
    with open(log, 'w') as lf:
        rc = subprocess.run([sys.executable, '-I', 'tools/setup.py', '--rom', rom_mod, '--no-build', '--oracle', oraculo,
                             '--out', os.path.join(trab, 'saida'), '--no-steam'], cwd=arv, env=env,
                            stdout=lf, stderr=subprocess.STDOUT).returncode
    print('montagem dos dados com o mod: código %d, %d s (medido); registro em %s' % (rc, time.time() - t0, log))
    novo = os.path.join(trab, 'saida', 'ct_assets.dat')
    if rc != 0 or not os.path.exists(novo):
        completar(trab, base, log)
    terminar(base, puro, novo, nome, trab, '--manter' in args, img)


def reaproveitar_receitas(pura, arv, rom, img, sha_mod):
    """B5, a montagem mais rápida: o setup refaz do zero, com a imagem do mod, os estados das receitas (replays do
    oráculo desde o liga), que são a maior parte do tempo. Uma receita cujos passos NUNCA leram um byte que o mod troca
    (o mapa de leituras da ROM que o oráculo grava na montagem pura: snes/cart.c CT_ORACLE_ROMMAP, tools/recipes.py
    <nome>.rommap), e cuja cadeia (a receita de onde parte, as de onde vem o save) também não, dá o MESMO estado com o
    mod: o estado puro é copiado para a montagem com a chave do mod, e o setup o acha pronto. Sem mapa, chave pura
    diferente da esperada ou qualquer dúvida: refaz (o caminho antigo). Prova: tests/mods_motor_rapido.sh (o .ctmd sai
    byte a byte igual ao da montagem completa)."""
    out_p, out_m = os.path.join(pura, 'build', 'recipes'), os.path.join(arv, 'build', 'recipes')
    if not os.path.isdir(out_p):
        print('reaproveitamento: a montagem pura não tem receitas (%s); tudo será refeito' % out_p)
        return 0
    sys.path.insert(0, os.path.join(pura, 'tools'))
    try:
        import recipes as rl
    finally:
        sys.path.pop(0)
    receitas = rl.load_all()
    raiz = rl.ROOT
    rl.ROOT = arv                      # a etiqueta do oráculo vem das fontes da árvore da montagem (as que vão rodar)
    try:
        tag = rl.oracle_tag()
    finally:
        rl.ROOT = raiz
    trocados = bytearray((len(img) + 7) // 8)
    ntroc = 0
    for i, (x, y) in enumerate(zip(rom, img)):
        if x != y:
            trocados[i >> 3] |= 1 << (i & 7)
            ntroc += 1
    mascara = int.from_bytes(trocados, 'little')
    memo = {}

    def afetada(nome):
        if nome in memo:
            return memo[nome]
        memo[nome] = True                  # (um ciclo, se houvesse, conta como afetada)
        r = receitas[nome]
        mp = os.path.join(out_p, nome + '.rommap')
        chave = os.path.join(out_p, nome + '.key')
        ok = (os.path.exists(mp) and os.path.exists(os.path.join(out_p, nome + '.state')) and os.path.exists(chave)
              and open(chave).read() == rl.key_of(receitas, nome, ROM_SHA1, tag))
        if ok:
            ok = not (int.from_bytes(open(mp, 'rb').read(), 'little') & mascara)
        if ok and r.get('from'):
            ok = not afetada(r['from'])
        for st in r.get('steps', []) if ok else []:
            if st[0] == 'sram' and afetada(st[1]):
                ok = False
        memo[nome] = not ok
        return not ok

    os.makedirs(out_m, exist_ok=True)
    reuso, refaz = 0, 0
    for nome in sorted(receitas):
        if not os.path.exists(os.path.join(out_p, nome + '.state')):
            continue
        if afetada(nome):
            refaz += 1
            continue
        for f in os.listdir(out_p):
            if f.startswith(nome + '.') and f[len(nome) + 1:] in ('state', 'state.srm', 'srm', 'raw.wram', 'raw.vram',
                                                                  'raw.oam', 'rommap'):
                shutil.copyfile(os.path.join(out_p, f), os.path.join(out_m, f))
        open(os.path.join(out_m, nome + '.key'), 'w').write(rl.key_of(receitas, nome, sha_mod, tag))
        reuso += 1
    print('reaproveitamento: %d byte(s) trocados; %d receita(s) reaproveitadas da montagem pura, %d refeitas (contado)'
          % (ntroc, reuso, refaz))
    return reuso


def completar(trab, base, log):
    """Um gerador de tabela que o mod quebra (ex.: atbsel.py procura a palavra ACTIVE desenhada na tela do modo de
    batalha, e com o texto em PT-BR ela não está lá) fica com a tabela PURA, e o resto é empacotado. Só geradores
    de src/data/*.h que falharam; qualquer outra falha continua erro."""
    arv = os.path.join(trab, 'arvore')
    falhos = []
    for linha in open(log, encoding='utf-8', errors='replace'):
        partes = linha.split()
        if len(partes) >= 3 and partes[0] == 'setup:' and partes[1].endswith('.h') and partes[2] == 'exit':
            falhos.append(partes[1])
    if not falhos or not os.path.exists(os.path.join(arv, 'ct_assets.dat')):
        sys.exit('ERRO: a montagem falhou (veja %s)' % log)
    for h in falhos:
        pura = os.path.join(base, 'arvore', 'src', 'data', h)
        if not os.path.exists(pura):
            sys.exit('ERRO: o gerador de %s falhou com o mod e não há a tabela pura em %s' % (h, pura))
        shutil.copy(pura, os.path.join(arv, 'src', 'data', h))
        print('AVISO: o mod quebra o gerador de %s; usada a tabela PURA (o motor fica com o comportamento original nela)' % h)
    py = [sys.executable, '-I']
    for cmd in (py + ['tools/gen/pack_tables.py', 'pack'],
                py + ['tools/gen/pack_tables.py', 'into', '--assets', 'ct_assets.dat', '--pack', 'ct_tables.dat',
                      '--out', os.path.join(trab, 'saida', 'ct_assets.dat')]):
        os.makedirs(os.path.join(trab, 'saida'), exist_ok=True)
        if subprocess.run(cmd, cwd=arv).returncode:
            sys.exit('ERRO: %s falhou' % ' '.join(cmd[2:4]))


def canonico(spec):
    """'ID=OPCAO' ou, para mods montados JUNTOS (B5), 'A=x+B=y' -- o nome do .ctmd, em ordem alfabética."""
    partes = [p.strip() for p in spec.split('+')]
    if not partes or any(not re.fullmatch(r'[a-z0-9_]{1,40}=[a-zA-Z0-9_-]{1,64}', p) for p in partes):
        sys.exit('RECUSADO: pedido inválido %r (use ID=OPCAO, ou A=x+B=y para montar juntos)' % spec)
    ids = [p.split('=', 1)[0] for p in partes]
    if len(ids) != len(set(ids)):
        sys.exit('RECUSADO: id de mod repetido no conjunto')
    return '+'.join(sorted(partes))


def imagem_com_mod(rom_p, nome, mods_dir=None):
    nome = canonico(nome)
    # Caminho explicitamente instalado: nunca recorrer ao checkout se faltar um mod.
    raiz = os.path.realpath(mods_dir or os.environ.get('CT_MODS_DIR') or os.path.join(AQUI, 'mods'))
    with open(rom_p, 'rb') as f:
        rom = f.read()
    if len(rom) % 1024 == 512:
        rom = rom[512:]
    if hashlib.sha1(rom).hexdigest() != ROM_SHA1:
        sys.exit('RECUSADO: a ROM não é a esperada (SHA-1)')
    img = rom
    for parte in nome.split('+'):             # um mod depois do outro, cada um conferindo os bytes que encontra
        mid, oid = parte.split('=', 1)
        caminho = os.path.join(raiz, mid, 'mod.json')
        if os.path.realpath(caminho) != caminho or not os.path.isfile(caminho):
            sys.exit('RECUSADO: manifesto externo ausente ou link: ' + mid)
        with open(caminho, encoding='utf-8') as f:
            mod = json.load(f)
        if mod.get('id') != mid:
            sys.exit('RECUSADO: id do manifesto diverge: ' + mid)
        if not any(o['id'] == oid for o in mod['options']):
            sys.exit('RECUSADO: %s não tem a opção %s' % (mid, oid))
        img, why = ctmodapply.apply(bytes(img), mod, oid, ROM_SHA1, original=rom)
        if img is None:
            sys.exit('RECUSADO: %s=%s: %s' % (mid, oid, why))
    img = bytes(img)
    if len(img) != len(rom):
        sys.exit('RECUSADO: o mod muda o tamanho da ROM; a ponte ainda não monta ROM ampliada')
    return rom, img


def terminar(base, puro, novo, nome, trab, manter, img):
    os.makedirs(os.path.join(base, 'mods'), exist_ok=True)
    saida = os.path.join(base, 'mods', '%s.ctmd' % nome)
    diferenca(puro, novo, saida, img)
    if not manter:
        shutil.rmtree(trab, ignore_errors=True)   # a imagem com o mod e a árvore não ficam (só a diferença)


def faixas_do_mod(mod):
    """Faixas SNES 'BB:AAAA-AAAA' de todos os bytes que alguma opção do mod troca (juntando vizinhos)."""
    ends = set()
    for o in mod['options']:
        for p in o.get('patches', []):
            b, a = (int(x, 16) for x in p['addr'].split(':'))
            st = int(p.get('stride', 1))
            for k in range(len(p['bytes'].replace(',', ' ').split())):
                ends.add((b << 16) | (a + k * st))
    out, ini, ant = [], None, None
    for e in sorted(ends):
        if ini is not None and e == ant + 1 and (e >> 16) == (ini >> 16):
            ant = e
            continue
        if ini is not None:
            out.append((ini, ant))
        ini = ant = e
    if ini is not None:
        out.append((ini, ant))
    return ['%02X:%04X' % (lo >> 16, lo & 0xFFFF) + ('' if lo == hi else '-%04X' % (hi & 0xFFFF)) for lo, hi in out]


def sombra(args):
    mid = args[0]
    desc = args[args.index('--descricao') + 1] if '--descricao' in args else ''
    mod = json.load(open(os.path.join(AQUI, 'mods', mid, 'mod.json'), encoding='utf-8'))
    fx = faixas_do_mod(mod)
    dados = {
        'comentario': 'Cadastro do modo sombra (docs/MODO_SOMBRA.md seção 7, docs/MODS_MOTOR.md): o que este mod muda '
                      'de propósito. Gerado por tools/ctmodmotor.py sombra; vale só com o mod ligado e nunca no Modo Original.',
        'mudancas': [{'id': mid, 'dono': 'mod ' + mid, 'descricao': desc or mod.get('name', mid),
                      'dados': fx, 'rotinas': [], 'memoria': []}]}
    caminho = os.path.join(AQUI, 'mods', mid, 'sombra.json')
    with open(caminho, 'w', encoding='utf-8') as f:
        json.dump(dados, f, ensure_ascii=False, indent=1)
        f.write('\n')
    print('%s: %d faixa(s) de dados declaradas' % (caminho, len(fx)))


def main():
    if len(sys.argv) < 2 or sys.argv[1] not in ('montar', 'completar', 'diferenca', 'ver', 'sombra'):
        sys.exit(__doc__)
    c = sys.argv[1]
    if c == 'montar':
        montar(sys.argv[2:])
    elif c == 'completar':           # retoma uma montagem guardada com --manter que parou num gerador
        nome = canonico(sys.argv[2])
        base = os.path.expanduser(os.environ.get('CT_MOTOR_DIR', '~/.local/share/the-rainbow-shell/motor'))
        trab = os.path.join(base, 'montagem', nome)
        completar(trab, base, os.path.join(trab, 'setup.log'))
        _, img = imagem_com_mod(os.path.join(AQUI, 'rom', 'ct_usa.sfc'), nome)
        terminar(base, os.path.join(base, 'ct_assets.dat'), os.path.join(trab, 'saida', 'ct_assets.dat'), nome,
                 trab, True, img)
    elif c == 'sombra':
        sombra(sys.argv[2:])
    elif c == 'diferenca':
        diferenca(*sys.argv[2:5])
    else:
        ver(sys.argv[2])


if __name__ == '__main__':
    main()
