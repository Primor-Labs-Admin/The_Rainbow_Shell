#!/usr/bin/env python3
"""The Rainbow Shell, primeira execução (fatia P1): da ROM do próprio usuário aos dados na pasta dele.

    python3 -I tools/primeira_execucao.py --rom CAMINHO.sfc     # confere a ROM, extrai, confere o hash, instala
    python3 -I tools/primeira_execucao.py --conferir            # os dados instalados estão inteiros? (0 = sim)
    python3 -I tools/primeira_execucao.py --copia-sombra --rom CAMINHO.sfc   # guarda cópia conferida p/ o modo sombra
    python3 -I tools/primeira_execucao.py --so-sprites          # (re)gera só os sprites PNG dos dados já instalados

O que faz, em ordem (desenho completo em docs/PRIMEIRA_EXECUCAO.md):
  1. confere a ROM SÓ LENDO: tamanho 4.194.304 B (ou +512 de cabeçalho de copiadora, descartado), CRC32 2D206BF7 e
     SHA-1 de5822f4...9312 (Chrono Trigger USA). Qualquer outra é recusada antes de copiar ou extrair qualquer coisa;
  2. copia o código do motor (motor/) para uma pasta de trabalho temporária e roda o setup do próprio motor
     (motor/tools/setup.py --no-build --no-steam --out), que compila o oráculo e monta ct_assets.dat;
  3. confere o SHA-256 do ct_assets.dat gerado contra o registrado em tools/primeira_execucao_esperado.json;
  4. só se conferir: instala em DADOS/ct_assets.dat (troca atômica) e grava DADOS/estado.json;
  5. extrai os sprites para PNG editável em DADOS/sprites/ (tools/ctsprites.py, etapa D2, docs/D2_SPRITES.md) e
     confere a ida e volta (PNG -> os mesmos bytes) e o índice contra o registrado; se já estão lá e conferem, não refaz;
  6. apaga a pasta de trabalho INTEIRA (ela tem uma cópia da ROM que o setup faz) e confere que nenhuma cópia da ROM
     ficou nela. A ROM ORIGINAL do usuário nunca é tocada: oferecer apagá-la é da tela, com confirmação (etapa P3).

--copia-sombra (opcional, escolha do usuário na tela): copia a ROM conferida para ROMSOMBRA/ct_usa.sfc, a pasta
irmã de DADOS (padrão ~/.local/share/the-rainbow-shell/rom/), e confere o SHA-1 da cópia. Só o modo sombra usa.
Nunca apaga nada: apagar a ROM original é da tela, com confirmação dupla (etapa P3).

Pastas (padrão XDG; mudam por opção ou variável):
  DADOS     --dados     ou $TRS_DADOS     padrão $XDG_DATA_HOME/the-rainbow-shell/dados  (~/.local/share/...)
  TRABALHO  --trabalho  ou $TRS_TRABALHO  padrão $XDG_CACHE_HOME/the-rainbow-shell/extrator (~/.cache/...)

Códigos de saída: 0 ok; 1 ROM recusada; 2 extração falhou; 3 hash dos dados diferente (nada instalado);
4 (--conferir) dados ausentes ou estragados: a tela volta a pedir a ROM; 5 uso errado ou pasta proibida;
6 os sprites PNG não conferiram (os dados ficam instalados e o jogo roda com os sprites originais).
Importar de novo com os dados já instalados e conferidos pula a extração (2 a 4); --refazer força tudo.
Linhas "progresso: K/N" saem da barra do setup, para a tela mostrar.
"""
import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys
import time
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import trs_base_receipt as recibos

if os.name == 'nt':
    # Windows: o Abalone lê estas linhas como UTF-8 (execute_with_pipe); o padrão do Python seria cp1252.
    for _f in (sys.stdout, sys.stderr):
        try:
            _f.reconfigure(encoding='utf-8', errors='replace')
        except (AttributeError, ValueError):
            pass

AQUI = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ESPERADO = os.path.join(AQUI, 'tools', 'primeira_execucao_esperado.json')

ROM_TAMANHO = 4 * 1024 * 1024
ROM_CRC32 = 0x2D206BF7
ROM_SHA1 = 'de5822f4f2f7a55acb8926d4c0eaa63d5d989312'
VERSAO_ESTADO = 1


def diga(msg):
    print('primeira: ' + msg, flush=True)


def pasta_padrao(var_xdg, sub, var_propria):
    if os.environ.get(var_propria):
        return os.environ[var_propria]
    if os.name == 'nt':                                   # Windows: %APPDATA% (dados) e %LOCALAPPDATA% (temporária)
        base = os.environ.get('APPDATA' if 'DATA' in var_xdg else 'LOCALAPPDATA') or os.path.expanduser('~')
        return os.path.join(base, 'the-rainbow-shell', sub)
    base = os.environ.get(var_xdg) or os.path.join(os.path.expanduser('~'), '.local/share' if 'DATA' in var_xdg else '.cache')
    return os.path.join(base, 'the-rainbow-shell', sub)


def sha256_arquivo(caminho):
    h = hashlib.sha256()
    with open(caminho, 'rb') as f:
        for bloco in iter(lambda: f.read(1 << 20), b''):
            h.update(bloco)
    return h.hexdigest()


def confere_rom(caminho):
    """Devolve (ok, mensagem). Só lê o arquivo."""
    if not os.path.isfile(caminho):
        return False, 'não achei o arquivo %s' % caminho
    tam = os.path.getsize(caminho)
    if tam not in (ROM_TAMANHO, ROM_TAMANHO + 512):
        return False, 'tamanho %d B; a ROM certa tem %d B (ou %d com cabeçalho)' % (tam, ROM_TAMANHO, ROM_TAMANHO + 512)
    with open(caminho, 'rb') as f:
        d = f.read()
    if tam == ROM_TAMANHO + 512:
        d = d[512:]
    crc = zlib.crc32(d) & 0xFFFFFFFF
    if crc != ROM_CRC32:
        return False, 'CRC32 %08X; a ROM certa (Chrono Trigger USA) tem %08X' % (crc, ROM_CRC32)
    sha1 = hashlib.sha1(d).hexdigest()
    if sha1 != ROM_SHA1:
        return False, 'SHA-1 %s; a ROM certa tem %s' % (sha1, ROM_SHA1)
    return True, 'ROM certa: %d B%s, CRC32 %08X, SHA-1 %s…%s' % (
        len(d), ' (cabeçalho de 512 B descartado)' if tam != ROM_TAMANHO else '', crc, sha1[:8], sha1[-4:])


def esperado():
    with open(ESPERADO, encoding='utf-8') as f:
        return json.load(f)


def conferir(dados):
    """0 se DADOS tem ct_assets.dat inteiro (hash igual ao esperado e ao do estado.json); 4 se não."""
    alvo = os.path.join(dados, 'ct_assets.dat')
    est = os.path.join(dados, 'estado.json')
    if not os.path.isfile(alvo) or not os.path.isfile(est):
        diga('dados ausentes em %s: pedir a ROM de novo' % dados)
        return 4
    real = sha256_arquivo(alvo)
    try:
        registrado = json.load(open(est, encoding='utf-8')).get('sha256')
    except (OSError, ValueError):
        registrado = None
    if real != esperado()['ct_assets.dat']['sha256'] or real != registrado:
        diga('dados estragados em %s (sha256 %s…): pedir a ROM de novo' % (dados, real[:12]))
        return 4
    diga('dados inteiros: %s, %d B, sha256 %s…%s' % (alvo, os.path.getsize(alvo), real[:8], real[-4:]))
    diga('sprites PNG: %s' % estado_sprites(dados))
    diga('modo sombra: %s' % ('disponível (cópia da ROM conferida)' if sombra_disponivel(dados)
                               else 'indisponível (sem cópia da ROM; o jogo roda normal)'))
    return 0


SOMBRA = None                                              # --sombra; sem ela, a pasta irmã de DADOS chamada rom/


def pasta_sombra(dados):
    return SOMBRA or os.path.join(os.path.dirname(dados), 'rom')


def sombra_disponivel(dados):
    alvo = os.path.join(pasta_sombra(dados), 'ct_usa.sfc')
    return os.path.isfile(alvo) and confere_rom(alvo)[0]


def copia_sombra(rom, dados):
    ok, msg = confere_rom(rom)
    if not ok:
        diga('ROM RECUSADA: ' + msg)
        return 1
    destino_dir = pasta_sombra(dados)
    os.makedirs(destino_dir, exist_ok=True)
    destino = os.path.join(destino_dir, 'ct_usa.sfc')
    tmp = destino + '.novo'
    with open(rom, 'rb') as f:
        d = f.read()
    if len(d) == ROM_TAMANHO + 512:
        d = d[512:]
    with open(tmp, 'wb') as f:
        f.write(d)
    if not confere_rom(tmp)[0]:
        os.remove(tmp)
        diga('a cópia saiu diferente: nada guardado')
        return 2
    os.replace(tmp, destino)
    diga('cópia para o modo sombra: %s (%d B, SHA-1 conferido). A sua ROM original não foi tocada.' % (destino, len(d)))
    return 0


def dados_inteiros(dados):
    """Os dados instalados batem com o esperado e com o estado.json (sem mensagens)."""
    alvo, est = os.path.join(dados, 'ct_assets.dat'), os.path.join(dados, 'estado.json')
    if not os.path.isfile(alvo) or not os.path.isfile(est):
        return False
    try:
        registrado = json.load(open(est, encoding='utf-8')).get('sha256')
    except (OSError, ValueError):
        return False
    real = sha256_arquivo(alvo)
    return real == registrado == esperado()['ct_assets.dat']['sha256']


def estado_sprites(dados):
    """'ok' se DADOS/sprites tem o índice registrado e os PNG do manifesto; senão o motivo."""
    pasta = os.path.join(dados, 'sprites')
    esp = esperado().get('sprites')
    ind = os.path.join(pasta, 'indice.txt')
    if not os.path.isfile(ind):
        return 'ausentes'
    if esp and sha256_arquivo(ind) != esp['indice_sha256']:
        return 'índice diferente do registrado'
    try:
        man = json.load(open(os.path.join(pasta, 'manifesto.json'), encoding='utf-8'))
    except (OSError, ValueError):
        return 'manifesto ausente'
    for f in man.get('folhas', []):
        c = os.path.join(pasta, 'folhas', f['nome'] + '.png')
        if not os.path.isfile(c) or sha256_arquivo(c) != f['png_sha256']:
            return 'PNG ausente ou mudado: %s' % f['nome']
    if esp and (len(man['folhas']) != esp['folhas'] or len(man['sprites']) != esp['sprites']):
        return 'contagem diferente da registrada'
    return 'ok'


def passo_sprites(dados):
    """Etapa 5/6: os sprites em PNG editável na pasta de dados. 0 ok; 6 não conferiu (os dados continuam instalados)."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import ctsprites
    dat = os.path.join(dados, 'ct_assets.dat')
    pasta = os.path.join(dados, 'sprites')
    diga('5/6 sprites em PNG editável: %s' % pasta)
    t0 = time.time()
    try:
        refazer = estado_sprites(dados) != 'ok'
        if ctsprites.extrair(dat, pasta, refazer=refazer) != 0:
            raise ValueError('a extração dos sprites parou')
        if ctsprites.conferir(dat, pasta) != 0:
            raise ValueError('a ida e volta dos sprites não conferiu')
        st = estado_sprites(dados)
        if st != 'ok':
            raise ValueError(st)
    except Exception as x:                                # noqa: BLE001 -- qualquer falha vira a mensagem da tela
        if os.path.isdir(pasta):                          # o motor não lê uma pasta que não conferiu
            falhou = pasta + '.falhou'
            shutil.rmtree(falhou, ignore_errors=True)
            os.replace(pasta, falhou)
        diga('ERRO: SPRITES NÃO CONFERIRAM (%s). Os dados ficam instalados; o jogo usa os sprites originais.' % x)
        return 6
    diga('sprites conferidos: %d s (medido). Para editar, copie um PNG para %s e mude a cópia.'
         % (round(time.time() - t0), os.path.join(dados, 'sprites_editados', 'folhas')))
    return 0


def roms_na_pasta(pasta):
    """Arquivos com tamanho de ROM ou extensão .sfc/.smc dentro de `pasta` (para provar que nada ficou)."""
    achados = []
    for raiz, _, nomes in os.walk(pasta):
        for n in nomes:
            p = os.path.join(raiz, n)
            try:
                t = os.path.getsize(p)
            except OSError:
                continue
            if n.lower().endswith(('.sfc', '.smc')) or t in (ROM_TAMANHO, ROM_TAMANHO + 512):
                achados.append(p)
    return achados


def kit_com_fonte(raiz):
    """O kit do pacote traz a fonte do motor em motor-fonte.tar + motor-fonte.json (tools/trs_kit_motor.py)."""
    return (os.path.isfile(os.path.join(raiz, 'motor-fonte.tar'))
            and os.path.isfile(os.path.join(raiz, 'motor-fonte.json')))


def dentro(p, base):
    p, base = os.path.realpath(p), os.path.realpath(base)
    return p == base or p.startswith(base + os.sep)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--rom', help='a ROM do usuário (só lida, nunca alterada nem apagada)')
    ap.add_argument('--conferir', action='store_true', help='só confere os dados instalados')
    ap.add_argument('--copia-sombra', action='store_true', help='guarda uma cópia conferida da ROM para o modo sombra')
    ap.add_argument('--dados', default=pasta_padrao('XDG_DATA_HOME', 'dados', 'TRS_DADOS'))
    ap.add_argument('--trabalho', default=pasta_padrao('XDG_CACHE_HOME', 'extrator', 'TRS_TRABALHO'))
    ap.add_argument('--sombra', help='pasta da cópia para o modo sombra (padrão: DADOS/../rom)')
    ap.add_argument('--motor', default=os.path.join(AQUI, 'motor'), help='o código do motor (padrão: motor/)')
    ap.add_argument('--oraculo', help='um ct.exe já compilado (pula a compilação do oráculo)')
    ap.add_argument('--so-sprites', action='store_true', help='só (re)gera os sprites PNG dos dados instalados')
    ap.add_argument('--refazer', action='store_true', help='extrai tudo de novo mesmo com os dados já instalados')
    ap.add_argument('--manter-trabalho', action='store_true', help='depuração: não apaga a pasta de trabalho')
    a = ap.parse_args()
    global SOMBRA
    SOMBRA = os.path.abspath(a.sombra) if a.sombra else None
    dados = os.path.abspath(a.dados)
    trabalho = os.path.abspath(a.trabalho)

    if a.conferir:
        return conferir(dados)
    if a.so_sprites:
        if not dados_inteiros(dados):
            diga('dados ausentes ou estragados em %s: importe a ROM primeiro' % dados)
            return 4
        return passo_sprites(dados)
    if not a.rom:
        diga('falta --rom CAMINHO (ou use --conferir)')
        return 5
    if a.copia_sombra:
        if dentro(dados, AQUI):
            diga('a pasta de dados não pode ficar dentro do repositório (%s)' % dados)
            return 5
        return copia_sombra(os.path.abspath(a.rom), dados)
    for nome, p in (('dados', dados), ('trabalho', trabalho)):
        if dentro(p, AQUI):
            diga('a pasta de %s não pode ficar dentro do repositório (%s)' % (nome, p))
            return 5
    if dentro(trabalho, dados) or dentro(dados, trabalho):
        diga('as pastas de dados e de trabalho têm que ser separadas')
        return 5

    rom = os.path.abspath(a.rom)
    if dentro(AQUI, trabalho) or dentro(rom, trabalho) or dentro(a.motor, trabalho):
        diga('pasta de trabalho não pode conter o repositório, a ROM ou a fonte do motor')
        return 5
    diga('1/6 conferindo a ROM (só leitura): %s' % rom)
    antes = (os.path.getsize(rom), os.stat(rom).st_mtime_ns) if os.path.isfile(rom) else None
    ok, msg = confere_rom(rom)
    if not ok:
        diga('ROM RECUSADA: ' + msg)
        return 1
    diga(msg)

    inicio = time.time()
    pode_preparar = recibos.fonte_disponivel(AQUI, a.motor, a.oraculo)
    if not a.refazer and dados_inteiros(dados) and (not pode_preparar or recibos.conferir(dados)):
        diga('2/6 dados já instalados e conferidos em %s: extração pulada (use --refazer para refazer)' % dados)
        diga('3/6 hash conferido')
        diga('4/6 nada a instalar')
        rc = passo_sprites(dados)
        if rc:
            return rc
        diga('6/6 limpeza: nada a limpar')
        return conferir(dados)
    rev_fonte = None
    trabalho_motor = os.path.join(trabalho, 'motor')
    saida = os.path.join(trabalho, 'saida')
    try:
        diga('2/6 extraindo com o setup do motor (pasta de trabalho %s). Primeira vez: 10 a 30 min.' % trabalho)
        if os.path.exists(trabalho):
            shutil.rmtree(trabalho)
        os.makedirs(saida)
        if pode_preparar:
            from pathlib import Path
            try:
                rev_fonte = recibos.preparar_fonte(AQUI, trabalho, Path(trabalho_motor))
            except (OSError, ValueError, subprocess.SubprocessError, KeyError) as e:
                diga('ERRO: fonte do motor inválida: ' + str(e))
                return 2
        elif a.oraculo and not os.path.isdir(a.motor) and kit_com_fonte(AQUI):
            # Windows: o pacote traz o oráculo pronto (setup/oraculo/ct.exe) e a fonte do motor no kit
            # (motor-fonte.tar, conferida pelo SHA-256 do motor-fonte.json). Sem recibo trsbase/1: a preparação de
            # mods com o oráculo local é só do Linux.
            from pathlib import Path
            try:
                rev = recibos.preparar_fonte(AQUI, trabalho, Path(trabalho_motor))
            except (OSError, ValueError, subprocess.SubprocessError, KeyError) as e:
                diga('ERRO: fonte do motor inválida: ' + str(e))
                return 2
            diga('fonte do motor do kit (commit %s) com o oráculo do pacote' % rev[:12])
        else:
            shutil.copytree(a.motor, trabalho_motor, symlinks=True,
                            ignore=shutil.ignore_patterns('.git', 'build', '__pycache__', '*.sfc', '*.smc', '*.srm',
                                                          '*.state', 'ct_assets.dat', 'ct_tables.dat'))
            diga('preparação de mods indisponível: fonte/oráculo sem revisão local verificável')
        cmd = [sys.executable, '-I', 'tools/setup.py', '--rom', rom, '--no-build', '--no-steam', '--out', saida]
        if a.oraculo:
            cmd += ['--oracle', os.path.abspath(a.oraculo)]
        env = dict(os.environ, PYTHONDONTWRITEBYTECODE='1')
        if os.name == 'nt':
            # Windows: textos em UTF-8 como no Linux (open() sem encoding seria cp1252); -X vale com -I,
            # PYTHONUTF8 vale para os filhos que o setup chama sem -I.
            cmd[1:1] = ['-X', 'utf8']
            env['PYTHONUTF8'] = '1'
            # Um programa que não abre vira uma nova tentativa (motor/tools/recipes.py), não uma janela de erro do Windows
            # parada na tela: os filhos herdam este modo.
            import ctypes
            ctypes.windll.kernel32.SetErrorMode(0x0001 | 0x0002 | 0x8000)
        env.pop('CT_ROM_PONTE_SHA1', None)  # base original, nunca herdar autorização de imagem derivada
        log = os.path.join(trabalho, 'setup.log')
        with open(log, 'w', encoding='utf-8') as lf:
            p = subprocess.Popen(cmd, cwd=trabalho_motor, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                 text=True, encoding='utf-8', errors='replace')
            for linha in p.stdout:
                lf.write(linha)
                if linha.startswith('setup: progress '):
                    print('progresso: ' + linha.split()[2], flush=True)
            p.wait()
        gerado = os.path.join(saida, 'ct_assets.dat')
        if p.returncode or not os.path.isfile(gerado):
            diga('EXTRAÇÃO FALHOU (setup código %d). Últimas linhas do log:' % p.returncode)
            print(''.join(open(log, encoding='utf-8').readlines()[-15:]), flush=True)
            guarda = os.path.join(os.path.dirname(dados), 'extracao-falhou.log')
            os.makedirs(os.path.dirname(guarda), exist_ok=True)
            shutil.copy2(log, guarda)
            diga('log guardado em %s' % guarda)
            return 2
        diga('extração: %d s (medido)' % round(time.time() - inicio))

        diga('3/6 conferindo o hash dos dados gerados')
        esp = esperado()['ct_assets.dat']
        real = sha256_arquivo(gerado)
        tam = os.path.getsize(gerado)
        diga('gerado: %d B, sha256 %s' % (tam, real))
        if real != esp['sha256'] or tam != esp['bytes']:
            diga('HASH DIFERENTE do registrado (%d B, sha256 %s): nada foi instalado' % (esp['bytes'], esp['sha256']))
            return 3

        diga('4/6 instalando em %s' % dados)
        os.makedirs(dados, exist_ok=True)
        tmp = os.path.join(dados, 'ct_assets.dat.novo')
        shutil.copyfile(gerado, tmp)
        if sha256_arquivo(tmp) != real:
            os.remove(tmp)
            diga('a cópia para a pasta de dados saiu diferente: nada foi instalado')
            return 3
        recibos.invalidar(dados)
        os.replace(tmp, os.path.join(dados, 'ct_assets.dat'))
        estado = {'versao': VERSAO_ESTADO, 'sha256': real, 'bytes': tam, 'rom_sha1': ROM_SHA1,
                  'gerado_em': time.strftime('%Y-%m-%dT%H:%M:%S%z'), 'segundos': round(time.time() - inicio)}
        with open(os.path.join(dados, 'estado.json'), 'w', encoding='utf-8') as f:
            json.dump(estado, f, indent=2)
            f.write('\n')
        if rev_fonte:
            try:
                recibos.instalar_preparo(dados, trabalho, trabalho_motor, rev_fonte, real)
                diga('recibo trsbase/1 criado: fonte e oráculo locais disponíveis para mods')
            except (OSError, ValueError) as e:
                recibos.invalidar(dados)
                diga('preparação de mods indisponível: ' + str(e))
        rc = passo_sprites(dados)
        if rc:
            return rc
    finally:
        if not a.manter_trabalho and os.path.exists(trabalho):
            shutil.rmtree(trabalho, ignore_errors=True)

    diga('6/6 limpeza: pasta de trabalho %s' % ('mantida (--manter-trabalho)' if a.manter_trabalho else 'apagada'))
    sobras = roms_na_pasta(trabalho) if os.path.exists(trabalho) else []
    sobras += [x for x in roms_na_pasta(dados) if not dentro(x, pasta_sombra(dados))]   # a cópia pedida não conta
    if sobras and not a.manter_trabalho:
        diga('ERRO: ficou cópia da ROM: %s' % ', '.join(sobras))
        return 2
    depois = (os.path.getsize(rom), os.stat(rom).st_mtime_ns) if os.path.isfile(rom) else None
    diga('a sua ROM continua onde estava, sem mudança: %s' % ('sim' if antes == depois else 'NÃO (avise!)'))
    diga('pronto: dados em %s (cópias da ROM nas pastas do programa: %d, contado)' % (dados, len(sobras)))
    return conferir(dados)


if __name__ == '__main__':
    sys.exit(main())
