#!/usr/bin/env python3
"""The Rainbow Shell, Laboratório de sprites: troque um sprite oficial do banco do jogo por um sprite seu.

    python3 -I tools/sprite_lab.py servir  --dados DADOS [--mods DADOS/mods] [--porta 8765]
    python3 -I tools/sprite_lab.py folhas  --dados DADOS
    python3 -I tools/sprite_lab.py usar    --dados DADOS --folha crono --png MEU.png [--regiao X Y L A] [--modo caber|esticar|exato]
    python3 -I tools/sprite_lab.py trocas  --dados DADOS
    python3 -I tools/sprite_lab.py desfazer --dados DADOS --id ID

Fluxo da tela (servir abre http://127.0.0.1:PORTA/ no seu computador, nada sai dele):
  1. escolha uma imagem oficial do banco (as folhas que o importador extraiu da SUA ROM para a pasta de dados);
  2. arraste sobre a folha a região que será trocada (blocos de 8x8; sem arrastar = a folha toda);
  3. envie o seu sprite (PNG com ou sem transparência): a prévia mostra antes/depois já com as cores ajustadas;
  4. clique em "Usar novo sprite": a troca é registrada (DADOS/sprites_lab/trocas.json) e o mod "meus_sprites" é
     regravado em DADOS/mods/meus_sprites. Ligue o mod (opção "Ligado") na aba Mods; desligado, o jogo fica como estava.

O sprite enviado é convertido para a paleta da folha (16 cores, a cor 0 é transparente): pixels com menos de 50% de
opacidade viram transparentes e os demais vão para a cor mais próxima da paleta oficial. A arte enviada fica só na
pasta de dados do jogador; nada do jogo vai para o repositório. Usa o mesmo formato de mod de tools/ctsprites.py.
Precisa de Pillow (pip install pillow). Códigos de saída: 0 ok; 1 erro; 5 uso errado ou recusado.
"""
import argparse
import base64
import hashlib
import importlib.util
import io
import json
import os
import secrets
import sys
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlparse

from PIL import Image

AQUI = os.path.dirname(os.path.abspath(__file__))
_spec = importlib.util.spec_from_file_location('ctsprites_lab_base', os.path.join(AQUI, 'ctsprites.py'))
cs = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(cs)

MOD_ID = 'meus_sprites'
MAX_BYTES = 8 * 1024 * 1024
MAX_PIXELS = 4096 * 4096
MODOS = ('caber', 'esticar', 'exato')


class Recusa(ValueError):
    """Erro de uso: a mensagem é mostrada ao jogador como está."""


# ---- pastas e registro --------------------------------------------------------------------------------------------

def pasta_lab(dados):
    return os.path.join(dados, 'sprites_lab')


def pasta_mod(dados, mods=None):
    return os.path.join(mods or os.path.join(dados, 'mods'), MOD_ID)


def nomes_folhas(dados):
    d = os.path.join(dados, 'sprites', 'folhas')
    if not os.path.isdir(d):
        raise Recusa('faltam os sprites extraídos (%s): importe a ROM antes.' % d)
    return sorted(f[:-4] for f in os.listdir(d) if f.endswith('.png'))


def carrega_folha(dados, nome):
    if nome not in nomes_folhas(dados):
        raise Recusa('a folha "%s" não existe no banco do jogo.' % nome)
    return cs.png_le(os.path.join(dados, 'sprites', 'folhas', nome + '.png'))


def le_registro(dados):
    p = os.path.join(pasta_lab(dados), 'trocas.json')
    if not os.path.isfile(p):
        return {'versao': 1, 'trocas': []}
    with open(p, encoding='utf-8') as fh:
        r = json.load(fh)
    if r.get('versao') != 1 or not isinstance(r.get('trocas'), list):
        raise Recusa('trocas.json inválido: %s' % p)
    return r


def grava_registro(dados, reg):
    os.makedirs(pasta_lab(dados), exist_ok=True)
    p = os.path.join(pasta_lab(dados), 'trocas.json')
    with open(p + '.novo', 'w', encoding='utf-8', newline='\n') as fh:
        json.dump(reg, fh, ensure_ascii=False, indent=1)
        fh.write('\n')
    os.replace(p + '.novo', p)


# ---- conversão ----------------------------------------------------------------------------------------------------

def abre_envio(dados_png):
    if len(dados_png) > MAX_BYTES:
        raise Recusa('o arquivo passa de 8 MiB.')
    try:
        im = Image.open(io.BytesIO(dados_png))
        if im.format != 'PNG':
            raise Recusa('envie um arquivo PNG.')
        if im.width * im.height > MAX_PIXELS or im.width < 1 or im.height < 1:
            raise Recusa('imagem grande demais (máximo 4096x4096).')
        return im.convert('RGBA')
    except Recusa:
        raise
    except Exception:
        raise Recusa('não consegui ler a imagem: use um PNG válido.')


def regiao_valida(regiao, w, h):
    if regiao is None:
        return (0, 0, w, h)
    x, y, rw, rh = [int(v) for v in regiao]
    if x % 8 or y % 8 or rw % 8 or rh % 8:
        raise Recusa('a região deve estar alinhada a blocos de 8x8 pixels.')
    if rw < 8 or rh < 8 or x < 0 or y < 0 or x + rw > w or y + rh > h:
        raise Recusa('a região sai da folha (%dx%d).' % (w, h))
    return (x, y, rw, rh)


def ajusta(im, rw, rh, modo):
    """A imagem do jogador no tamanho exato da região (RGBA)."""
    if modo not in MODOS:
        raise Recusa('modo inválido: use %s.' % ', '.join(MODOS))
    if im.size == (rw, rh):
        return im
    if modo == 'exato':
        raise Recusa('a imagem tem %dx%d e a região %dx%d (modo exato não redimensiona).' % (im.width, im.height, rw, rh))
    if modo == 'esticar':
        return im.resize((rw, rh), Image.Resampling.NEAREST)
    k = min(rw / im.width, rh / im.height)
    nw, nh = max(1, round(im.width * k)), max(1, round(im.height * k))
    metodo = Image.Resampling.NEAREST if k >= 1 else Image.Resampling.BOX
    pequeno = im.resize((nw, nh), metodo)
    tela = Image.new('RGBA', (rw, rh), (0, 0, 0, 0))
    tela.paste(pequeno, ((rw - nw) // 2, rh - nh if nh < rh and nw == rw else (rh - nh) // 2))
    return tela


def quantiza(im, pal):
    """(índices, cores aproximadas, erro médio) com a paleta da folha: 0 = transparente, 1..12 = cores do jogo."""
    cores = [(i, tuple(pal[i])) for i in range(1, 13) if i < len(pal)]
    cache, out, aprox, soma, n = {}, bytearray(), set(), 0, 0
    for r, g, b, a in im.getdata():
        if a < 128:
            out.append(0)
            continue
        k = (r, g, b)
        if k not in cache:
            melhor = min(cores, key=lambda ic: (ic[1][0] - r) ** 2 + (ic[1][1] - g) ** 2 + (ic[1][2] - b) ** 2)
            cache[k] = (melhor[0], ((melhor[1][0] - r) ** 2 + (melhor[1][1] - g) ** 2 + (melhor[1][2] - b) ** 2) ** 0.5)
        i, e = cache[k]
        out.append(i)
        n += 1
        soma += e
        if e > 0:
            aprox.add(k)
    return bytes(out), len(aprox), (soma / n if n else 0.0)


def aplica(px, w, regiao, idx):
    x, y, rw, rh = regiao
    for j in range(rh):
        px[(y + j) * w + x:(y + j) * w + x + rw] = idx[j * rw:(j + 1) * rw]


def refaz_folha(dados, nome, trocas, w, h, px0, pal):
    """A folha depois de todas as trocas registradas dela, em ordem (índices)."""
    px = bytearray(px0)
    for t in trocas:
        if t['folha'] != nome:
            continue
        with open(os.path.join(pasta_lab(dados), 'enviados', t['sha256'] + '.png'), 'rb') as fh:
            im = abre_envio(fh.read())
        reg = tuple(t['regiao'])
        idx, _, _ = quantiza(ajusta(im, reg[2], reg[3], t['modo']), pal)
        aplica(px, w, reg, idx)
    return bytes(px)


def previa(dados, nome, dados_png, regiao=None, modo='caber'):
    """Calcula a prévia SEM gravar nada: (png antes, png depois, relatório)."""
    w, h, px0, pal = carrega_folha(dados, nome)
    reg = regiao_valida(regiao, w, h)
    im = ajusta(abre_envio(dados_png), reg[2], reg[3], modo)
    idx, n_aprox, erro = quantiza(im, pal)
    if not any(idx):
        raise Recusa('o sprite enviado ficou todo transparente.')
    atual = refaz_folha(dados, nome, le_registro(dados)['trocas'], w, h, px0, pal)
    depois = bytearray(atual)
    aplica(depois, w, reg, idx)
    rel = {'folha': nome, 'regiao': list(reg), 'modo': modo, 'tamanho_folha': [w, h],
           'pixels_novos': sum(1 for a, b in zip(atual, depois) if a != b),
           'cores_aproximadas': n_aprox, 'erro_medio_cor': round(erro, 1)}
    return rgba_png(w, h, atual, pal), rgba_png(w, h, bytes(depois), pal), rel


def rgba_png(w, h, px, pal):
    im = Image.new('RGBA', (w, h))
    tab = [(0, 0, 0, 0)] + [tuple(pal[i]) + (255,) if i < len(pal) else (0, 0, 0, 255) for i in range(1, 16)]
    im.putdata([tab[v] for v in px])
    b = io.BytesIO()
    im.save(b, 'PNG')
    return b.getvalue()


# ---- registrar e regravar o mod -----------------------------------------------------------------------------------

def regrava_mod(dados, mods=None):
    """Regrava o mod meus_sprites a partir do registro (idempotente). Devolve {folha: pixels trocados}."""
    reg = le_registro(dados)
    pasta = pasta_mod(dados, mods)
    dst = os.path.join(pasta, 'sprites', 'folhas')
    folhas = sorted({t['folha'] for t in reg['trocas']})
    antigos = set(os.listdir(dst)) if os.path.isdir(dst) else set()
    resumo = {}
    cinza = [(0, 0, 0)] + [(17 * i, 17 * i, 17 * i) for i in range(1, 16)] + [(255, 0, 255)]
    for nome in folhas:
        w, h, px0, pal = carrega_folha(dados, nome)
        px = refaz_folha(dados, nome, reg['trocas'], w, h, px0, pal)
        novo = bytes(b if b != a else cs.MANTER for a, b in zip(px0, px))
        os.makedirs(dst, exist_ok=True)
        cs.png_escreve(os.path.join(dst, nome + '.png'), w, h, novo, cinza, transparentes=(0, cs.MANTER))
        antigos.discard(nome + '.png')
        resumo[nome] = sum(1 for v in novo if v != cs.MANTER)
    for velho in antigos:                                   # uma troca desfeita some do mod
        if velho.endswith('.png'):
            os.remove(os.path.join(dst, velho))
    if not folhas:
        if os.path.isdir(pasta):
            for raiz, _, arqs in os.walk(pasta, topdown=False):
                for a in arqs:
                    os.remove(os.path.join(raiz, a))
                os.rmdir(raiz)
        return resumo
    with open(os.path.join(pasta, 'mod.json'), 'w', encoding='utf-8', newline='\n') as fh:
        json.dump({'id': MOD_ID, 'name': 'Meus sprites',
                   'description': 'Sprites trocados no Laboratório de sprites (%d troca(s)).' % len(reg['trocas']),
                   'options': [{'id': 'original', 'name': 'Original', 'patches': []},
                               {'id': 'ligado', 'name': 'Ligado', 'patches': [], 'sprites': 'sprites'}]},
                  fh, ensure_ascii=False, indent=1)
        fh.write('\n')
    return resumo


def usar(dados, nome, dados_png, regiao=None, modo='caber', mods=None):
    """Clique em "Usar novo sprite": registra a troca e regrava o mod. Devolve o registro da troca."""
    antes, depois, rel = previa(dados, nome, dados_png, regiao, modo)
    if rel['pixels_novos'] == 0:
        raise Recusa('nada mudaria: o sprite enviado já é igual ao que está na região.')
    sha = hashlib.sha256(dados_png).hexdigest()
    os.makedirs(os.path.join(pasta_lab(dados), 'enviados'), exist_ok=True)
    arq = os.path.join(pasta_lab(dados), 'enviados', sha + '.png')
    if not os.path.isfile(arq):
        with open(arq, 'wb') as fh:
            fh.write(dados_png)
    reg = le_registro(dados)
    troca = {'id': secrets.token_hex(4), 'folha': nome, 'regiao': rel['regiao'], 'modo': modo, 'sha256': sha,
             'criado': time.strftime('%Y-%m-%dT%H:%M:%S'), 'pixels_novos': rel['pixels_novos']}
    reg['trocas'].append(troca)
    grava_registro(dados, reg)
    try:
        regrava_mod(dados, mods)
    except Exception:
        reg['trocas'].pop()                                  # não deixa registro sem mod
        grava_registro(dados, reg)
        raise
    return troca


def desfazer(dados, tid, mods=None):
    reg = le_registro(dados)
    restantes = [t for t in reg['trocas'] if t['id'] != tid]
    if len(restantes) == len(reg['trocas']):
        raise Recusa('não existe a troca %s.' % tid)
    reg['trocas'] = restantes
    grava_registro(dados, reg)
    regrava_mod(dados, mods)


# ---- a tela (servidor local) --------------------------------------------------------------------------------------

PAGINA = r'''<!doctype html><html lang="pt-BR"><meta charset="utf-8"><title>Laboratório de sprites</title>
<style>body{font:15px system-ui;background:#17202e;color:#e8eef7;margin:0;padding:16px}
h1{font-size:20px;margin:0 0 12px}.linha{display:flex;gap:16px;flex-wrap:wrap}
.painel{background:#222f43;border-radius:8px;padding:12px}select,input,button{font:inherit;margin:2px}
button{background:#3f7bd0;color:#fff;border:0;border-radius:6px;padding:6px 12px;cursor:pointer}
button:disabled{background:#566}canvas,img{image-rendering:pixelated;background:repeating-conic-gradient(#2c3a52 0 25%,#34445f 0 50%) 0 0/16px 16px}
#msg{margin:8px 0;min-height:22px}.erro{color:#ff9a9a}.ok{color:#9affb0}td{padding:2px 8px}</style>
<h1>Laboratório de sprites</h1>
<div class="linha"><div class="painel"><b>1. Imagem oficial do banco</b><br>
<select id="folha"></select> <span id="dim"></span><br>
<div style="position:relative;display:inline-block;margin-top:6px"><canvas id="tela"></canvas></div><br>
<small>Arraste sobre a folha para escolher a região (blocos de 8x8). Sem arrastar = folha toda.</small><br>
Região: <span id="regiao">folha toda</span> <button id="limpar">Folha toda</button></div>
<div class="painel"><b>2. Seu sprite</b><br><input type="file" id="arq" accept="image/png"><br>
Ajuste: <select id="modo"><option value="caber">caber (mantém proporção)</option><option value="esticar">esticar</option>
<option value="exato">exato (só o mesmo tamanho)</option></select><br>
<b>3. Prévia</b><br><small>antes</small><br><img id="antes"><br><small>depois</small><br><img id="depois"><div id="rel"></div>
<button id="usar" disabled>Usar novo sprite</button></div>
<div class="painel"><b>Trocas registradas</b> (valem quando o mod "Meus sprites" estiver ligado)<table id="lista"></table></div></div>
<div id="msg"></div>
<script>
const TOKEN="__TOKEN__",$=id=>document.getElementById(id);let reg=null,dim=[0,0],env=null,ES=4,ini=null;
async function api(u,o={}){o.headers=Object.assign({"X-Token":TOKEN},o.headers||{});const r=await fetch(u,o);return r}
function msg(t,c){$("msg").textContent=t;$("msg").className=c||""}
async function folhas(){const j=await (await api("/api/folhas")).json();const s=$("folha");s.innerHTML="";
 j.folhas.forEach(f=>{const o=document.createElement("option");o.value=f.nome;o.textContent=f.nome+(f.trocas?" ("+f.trocas+" troca"+(f.trocas>1?"s":"")+")":"");s.appendChild(o)});
 if(j.folhas.length)carrega()}
async function carrega(){const n=$("folha").value;const b=await (await api("/folha/"+n+".png")).blob();const im=await createImageBitmap(b);
 dim=[im.width,im.height];$("dim").textContent=im.width+"x"+im.height;const c=$("tela");c.width=im.width*ES;c.height=im.height*ES;desenha(im);window._im=im;reg=null;texto();prev()}
function desenha(im){const c=$("tela"),x=c.getContext("2d");x.imageSmoothingEnabled=false;x.clearRect(0,0,c.width,c.height);x.drawImage(im,0,0,c.width,c.height);
 x.strokeStyle="rgba(255,255,255,.12)";for(let i=0;i<=dim[0];i+=8){x.beginPath();x.moveTo(i*ES,0);x.lineTo(i*ES,c.height);x.stroke()}
 for(let j=0;j<=dim[1];j+=8){x.beginPath();x.moveTo(0,j*ES);x.lineTo(c.width,j*ES);x.stroke()}
 if(reg){x.strokeStyle="#ffcf70";x.lineWidth=2;x.strokeRect(reg[0]*ES,reg[1]*ES,reg[2]*ES,reg[3]*ES);x.lineWidth=1}}
function texto(){$("regiao").textContent=reg?reg.join(", ")+" (x, y, larg., alt.)":"folha toda"}
function pos(e){const r=$("tela").getBoundingClientRect();return[Math.floor((e.clientX-r.left)/ES/8)*8,Math.floor((e.clientY-r.top)/ES/8)*8]}
$("tela").onmousedown=e=>{ini=pos(e)};
$("tela").onmousemove=e=>{if(!ini)return;const p=pos(e);const x=Math.min(ini[0],p[0]),y=Math.min(ini[1],p[1]);
 reg=[x,y,Math.abs(p[0]-ini[0])+8,Math.abs(p[1]-ini[1])+8];desenha(window._im);texto()};
window.onmouseup=()=>{if(ini){ini=null;prev()}};
$("limpar").onclick=()=>{reg=null;desenha(window._im);texto();prev()};
$("folha").onchange=carrega;$("modo").onchange=prev;$("arq").onchange=async()=>{env=$("arq").files[0]?await $("arq").files[0].arrayBuffer():null;prev()};
function q(){return "?folha="+encodeURIComponent($("folha").value)+"&modo="+$("modo").value+(reg?"&regiao="+reg.join(","):"")}
async function prev(){$("usar").disabled=true;$("antes").src="";$("depois").src="";$("rel").textContent="";if(!env){return}
 const r=await api("/api/previa"+q(),{method:"POST",body:env});const j=await r.json();
 if(!r.ok){msg(j.erro,"erro");return}msg("");$("antes").src="data:image/png;base64,"+j.antes;$("depois").src="data:image/png;base64,"+j.depois;
 $("antes").style.width=$("depois").style.width=dim[0]*3+"px";
 $("rel").textContent=j.relatorio.pixels_novos+" pixels mudam; "+j.relatorio.cores_aproximadas+" cor(es) ajustada(s) à paleta (erro médio "+j.relatorio.erro_medio_cor+").";$("usar").disabled=false}
$("usar").onclick=async()=>{$("usar").disabled=true;const r=await api("/api/usar"+q(),{method:"POST",body:env});const j=await r.json();
 if(!r.ok){msg(j.erro,"erro");$("usar").disabled=false;return}msg("Troca registrada. Ligue o mod \"Meus sprites\" (opção Ligado) na aba Mods para ver no jogo.","ok");lista();carrega()};
async function lista(){const j=await (await api("/api/trocas")).json();const t=$("lista");t.innerHTML="";
 j.trocas.forEach(x=>{const tr=document.createElement("tr");tr.innerHTML="<td>"+x.folha+"</td><td>"+x.regiao.join(",")+"</td><td>"+x.pixels_novos+" px</td><td>"+x.criado.replace("T"," ")+"</td>";
 const td=document.createElement("td"),b=document.createElement("button");b.textContent="Desfazer";b.onclick=async()=>{await api("/api/desfazer?id="+x.id,{method:"POST"});lista();folhas()};td.appendChild(b);tr.appendChild(td);t.appendChild(tr)})}
folhas();lista();
</script></html>'''


def faz_handler(dados, mods, token, porta):
    hosts = {'127.0.0.1:%d' % porta, 'localhost:%d' % porta}

    class H(BaseHTTPRequestHandler):
        def log_message(self, *a):
            pass

        def _json(self, cod, obj):
            b = json.dumps(obj, ensure_ascii=False).encode('utf-8')
            self.send_response(cod)
            self.send_header('Content-Type', 'application/json; charset=utf-8')
            self.send_header('Content-Length', str(len(b)))
            self.end_headers()
            self.wfile.write(b)

        def _ok(self):
            if self.headers.get('Host') not in hosts:
                self._json(403, {'erro': 'host não permitido'})
                return False
            return True

        def _auth(self):
            if self.headers.get('X-Token') != token:
                self._json(403, {'erro': 'sessão inválida: abra a página de novo'})
                return False
            return True

        def do_GET(self):
            if not self._ok():
                return
            u = urlparse(self.path)
            try:
                if u.path == '/':
                    b = PAGINA.replace('__TOKEN__', token).encode('utf-8')
                    self.send_response(200)
                    self.send_header('Content-Type', 'text/html; charset=utf-8')
                    self.send_header('Content-Length', str(len(b)))
                    self.end_headers()
                    self.wfile.write(b)
                    return
                if not self._auth():
                    return
                if u.path == '/api/folhas':
                    cont = {}
                    for t in le_registro(dados)['trocas']:
                        cont[t['folha']] = cont.get(t['folha'], 0) + 1
                    self._json(200, {'folhas': [{'nome': n, 'trocas': cont.get(n, 0)} for n in nomes_folhas(dados)]})
                elif u.path == '/api/trocas':
                    self._json(200, {'trocas': le_registro(dados)['trocas']})
                elif u.path.startswith('/folha/') and u.path.endswith('.png'):
                    n = u.path[7:-4]
                    w, h, px0, pal = carrega_folha(dados, n)
                    px = refaz_folha(dados, n, le_registro(dados)['trocas'], w, h, px0, pal)
                    b = rgba_png(w, h, px, pal)
                    self.send_response(200)
                    self.send_header('Content-Type', 'image/png')
                    self.send_header('Content-Length', str(len(b)))
                    self.end_headers()
                    self.wfile.write(b)
                else:
                    self._json(404, {'erro': 'não encontrado'})
            except Recusa as x:
                self._json(400, {'erro': str(x)})
            except Exception as x:
                self._json(500, {'erro': 'erro interno: %s' % x})

        def do_POST(self):
            if not self._ok() or not self._auth():
                return
            u = urlparse(self.path)
            q = {k: v[0] for k, v in parse_qs(u.query).items()}
            try:
                n = int(self.headers.get('Content-Length') or 0)
                if n > MAX_BYTES:
                    raise Recusa('o arquivo passa de 8 MiB.')
                corpo = self.rfile.read(n) if n else b''
                reg = [int(v) for v in q['regiao'].split(',')] if q.get('regiao') else None
                if reg is not None and len(reg) != 4:
                    raise Recusa('região inválida.')
                modo = q.get('modo', 'caber')
                if u.path == '/api/previa':
                    a, d, rel = previa(dados, q.get('folha', ''), corpo, reg, modo)
                    self._json(200, {'antes': base64.b64encode(a).decode(), 'depois': base64.b64encode(d).decode(), 'relatorio': rel})
                elif u.path == '/api/usar':
                    self._json(200, {'troca': usar(dados, q.get('folha', ''), corpo, reg, modo, mods)})
                elif u.path == '/api/desfazer':
                    desfazer(dados, q.get('id', ''), mods)
                    self._json(200, {'ok': True})
                else:
                    self._json(404, {'erro': 'não encontrado'})
            except Recusa as x:
                self._json(400, {'erro': str(x)})
            except ValueError as x:
                self._json(400, {'erro': 'pedido inválido: %s' % x})
            except Exception as x:
                self._json(500, {'erro': 'erro interno: %s' % x})
    return H


def servir(dados, mods, porta):
    nomes_folhas(dados)
    token = secrets.token_urlsafe(16)
    srv = ThreadingHTTPServer(('127.0.0.1', porta), faz_handler(dados, mods, token, porta))
    print('Laboratório de sprites em http://127.0.0.1:%d/ (Ctrl+C para fechar)' % porta, flush=True)
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        pass
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    sub = ap.add_subparsers(dest='cmd', required=True)
    for nome in ('servir', 'folhas', 'usar', 'trocas', 'desfazer'):
        s = sub.add_parser(nome)
        s.add_argument('--dados', required=True)
        s.add_argument('--mods')
        if nome == 'servir':
            s.add_argument('--porta', type=int, default=8765)
        if nome == 'usar':
            s.add_argument('--folha', required=True)
            s.add_argument('--png', required=True)
            s.add_argument('--regiao', type=int, nargs=4, metavar=('X', 'Y', 'L', 'A'))
            s.add_argument('--modo', default='caber', choices=MODOS)
        if nome == 'desfazer':
            s.add_argument('--id', required=True)
    a = ap.parse_args()
    try:
        if a.cmd == 'servir':
            return servir(a.dados, a.mods, a.porta)
        if a.cmd == 'folhas':
            print('\n'.join(nomes_folhas(a.dados)))
        elif a.cmd == 'usar':
            with open(a.png, 'rb') as fh:
                t = usar(a.dados, a.folha, fh.read(), a.regiao, a.modo, a.mods)
            print('troca %s registrada: %s %s, %d pixels novos. Ligue o mod "Meus sprites" na aba Mods.'
                  % (t['id'], t['folha'], t['regiao'], t['pixels_novos']))
        elif a.cmd == 'trocas':
            for t in le_registro(a.dados)['trocas']:
                print(t['id'], t['folha'], t['regiao'], t['modo'], t['pixels_novos'], t['criado'])
        else:
            desfazer(a.dados, a.id, a.mods)
            print('troca desfeita')
        return 0
    except Recusa as x:
        print('sprite-lab: RECUSADO: %s' % x, file=sys.stderr)
        return 5
    except (OSError, KeyError, ValueError) as x:
        print('sprite-lab: ERRO: %s' % x, file=sys.stderr)
        return 1


if __name__ == '__main__':
    sys.exit(main())
