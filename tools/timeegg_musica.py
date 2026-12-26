#!/usr/bin/env python3
"""timeegg_musica.py -- trilha do menu Time Egg: composição procedural original, sem amostras nem melodia do jogo.

Uso: python3 -I tools/timeegg_musica.py SAIDA.wav     (precisa de numpy; 80 s, estéreo, 44100 Hz, 16 bits)
Para o lançador: ffmpeg -i SAIDA.wav -af volume=-4.5dB -c:a libvorbis -q:a 5 abalone/project/audio/timeegg_menu.ogg

Mi menor, 96 BPM, 32 compassos em quatro partes de oito: abertura, pulso, tema e respiro. Tudo é somado em círculo (as
caudas do fim entram no começo), então a repetição não tem emenda.
"""
import sys, wave
import numpy as np
SR = 44100; BPM = 96; T16 = SR * 60 / BPM / 4; BAR = T16 * 16; N = int(BAR * 32); rng = np.random.default_rng(1112)
hz = lambda m: 440 * 2 ** ((m - 69) / 12)
novo = lambda: np.zeros((N, 2))
def poe(b, s, x, vol=1.0, pan=0.0):
    """soma x (mono ou estéreo) a partir da amostra s, dando a volta no fim"""
    if x.ndim == 1: x = np.stack([x * np.cos((pan + 1) * np.pi / 4), x * np.sin((pan + 1) * np.pi / 4)], 1)
    i = (int(s) + np.arange(len(x))) % N; np.add.at(b, i, x * vol)
def filtro(b, f):
    """filtro circular: f recebe as frequências e devolve o ganho"""
    return np.fft.irfft(np.fft.rfft(b, axis=0) * f(np.fft.rfftfreq(N, 1 / SR))[:, None], N, axis=0)
baixa = lambda c, o=2: lambda f: 1 / np.sqrt(1 + (f / c) ** (2 * o))
alta = lambda c, o=2: lambda f: 1 - 1 / np.sqrt(1 + (f / c) ** (2 * o))
def serra(f, n, k):
    t = np.arange(n) / SR; x = np.zeros(n)
    for h in range(1, k + 1):
        if f * h > 15000: break
        x += np.sin(2 * np.pi * f * h * t + h * .7) / h
    return x
def env(n, a, r):
    e = np.ones(n); a = max(1, int(a * SR)); r = int(r * SR); e[:a] = np.sin(np.linspace(0, np.pi / 2, a)) ** 2; e[-r:] *= np.cos(np.linspace(0, np.pi / 2, r)) ** 2; return e
def eco(b, passos, volta, vezes=6):
    """eco pingue-pongue no tempo da música"""
    o = b.copy(); d = b[:, ::-1]
    for k in range(1, vezes + 1): o += np.roll(d if k % 2 else b, int(passos * T16 * k), axis=0) * volta ** k
    return o
def sala(b, seg, claro):
    """reverberação por convolução circular com ruído que decai"""
    n = int(seg * 1.6 * SR); t = np.arange(n) / SR; r = rng.standard_normal((n, 2)) * np.exp(-6.9 * t / seg)[:, None]; ir = np.zeros((N, 2)); ir[:n] = r; ir = filtro(ir, baixa(claro, 1)); ir /= np.sqrt((ir ** 2).sum(0))
    return np.fft.irfft(np.fft.rfft(b, axis=0) * np.fft.rfft(ir, axis=0), N, axis=0)
# harmonia: um acorde a cada dois compassos (baixo, notas do tapete)
A = [(40, (59, 62, 66, 67, 71)), (36, (59, 62, 64, 67, 71)), (43, (59, 62, 66, 69, 74)), (38, (57, 62, 64, 66, 69))]          # Em9  Cmaj9  Gmaj9  Dadd9
B = [(45, (57, 60, 64, 67, 71)), (36, (59, 62, 64, 67, 71)), (40, (59, 62, 66, 67, 71)), (47, (57, 62, 64, 66, 69))]          # Am9  Cmaj9  Em9  Bm11
H = A + A + B + A
tapete, arp, baixo, sino, bat, tic = (novo() for _ in range(6))
for i, (r, ns) in enumerate(H):                                      # tapete largo, três osciladores levemente desafinados
    n = int(BAR * 2 + .9 * SR); e = env(n, .7, 1.1)
    for j, m in enumerate(ns):
        for c, p in ((-.06, -.8), (0, 0), (.07, .8)): poe(tapete, i * 2 * BAR - .25 * SR, serra(hz(m + c), n, 14) * e, .05, p * (.5 + .1 * j))
    poe(tapete, i * 2 * BAR - .1 * SR, np.sin(2 * np.pi * hz(r + 12) * np.arange(n) / SR) * e, .10)
t = np.arange(N) / N
tapete = filtro(tapete, baixa(1500)) * (.5 - .12 * np.cos(2 * np.pi * t * 4))[:, None] + filtro(tapete, baixa(520)) * .6
P = [0, 2, 4, 1, 3, 2, 4, 3]                                         # arpejo de colcheias pontuadas e semicolcheias
for s in range(32 * 16):
    if (s % 16) not in (0, 2, 3, 5, 6, 8, 10, 11, 13, 14): continue
    c, parte = H[s // 32], s // 128; k = [0, 2, 3, 5, 6, 8, 10, 11, 13, 14].index(s % 16) + (s // 16 % 2) * 3
    m = c[1][P[k % 8]] + (12 if k % 5 == 4 or parte == 2 and k % 3 == 0 else 0); n = int(.34 * SR); x = np.arange(n) / SR
    v = (.75 + .25 * (s % 4 == 0)) * (.62, .8, .92, .7)[parte]
    poe(arp, s * T16 + (s % 2) * .012 * SR, (serra(hz(m), n, 9) * np.exp(-x * 16) + .5 * np.sin(2 * np.pi * hz(m) * x) * np.exp(-x * 8)) * env(n, .003, .05), .17 * v, np.sin(s * 1.7) * .5)
arp = eco(filtro(arp, baixa(7000)), 3, .42) * 1.35
for b in range(32):                                                  # baixo redondo; descansa na abertura
    r = H[b // 2][0]; parte = b // 8
    for q, d, o in (((0, 14, 0),) if parte in (0, 3) else ((0, 5, 0), (6, 2, 0), (8, 3, 0), (11, 2, 12), (14, 2, 0))):
        n = int(d * T16 * .96); x = np.arange(n) / SR; f = hz(r + o); g = np.sin(2 * np.pi * f * x) + .35 * np.sin(4 * np.pi * f * x) * np.exp(-x * 5) + .16 * np.sin(6 * np.pi * f * x) * np.exp(-x * 9)
        poe(baixo, (b * 16 + q) * T16, np.tanh(g * 1.3) * env(n, .012, .06), .30 if parte in (1, 2) else .20)
pulso = np.ones(N)
def bumbo(s, v):
    n = int(.34 * SR); x = np.arange(n) / SR; poe(bat, s, np.sin(2 * np.pi * (46 * x + 95 / 34 * (1 - np.exp(-34 * x)))) * np.exp(-x * 11) * env(n, .001, .05), v)
    k = int(.30 * SR); i = (int(s) + np.arange(k)) % N; pulso[i] = np.minimum(pulso[i], 1 - .42 * v / .55 * np.cos(np.linspace(0, np.pi / 2, k)) ** 1.6)
def chiado(s, v, d, grave, agudo, pan=0):
    n = int(d * SR * 5); z = np.fft.rfft(rng.standard_normal(n)); f = np.fft.rfftfreq(n, 1 / SR); z *= alta(grave, 3)(f) * baixa(agudo, 2)(f); y = np.fft.irfft(z, n) * np.exp(-np.arange(n) / SR / d) * env(n, .001, .01); poe(bat, s, y / np.abs(y).max(), v, pan)
for b in range(32):
    parte = b // 8; s = b * 16
    if parte in (1, 2):
        for q in (0, 4, 8, 12): bumbo((s + q) * T16, .55)
        for q in (4, 12): chiado((s + q) * T16, .20, .055, 900, 6500, .05)
        for q in range(16):
            if q % 4 == 2 or parte == 2 and q % 2: chiado((s + q) * T16 + (q % 2) * .012 * SR, .16 if q % 4 == 2 else .07, .022, 7000, 14000, .3 * (-1) ** q)
    elif b in (6, 7, 24, 25, 26, 27): bumbo(s * T16, .34); bumbo((s + 8) * T16, .26)
    for q in (0, 4, 8, 12):                                          # o relógio: tique e taque
        n = int(.05 * SR); x = np.arange(n) / SR; f = 2350 if q % 8 == 0 else 1870; poe(tic, (s + q) * T16, (np.sin(2 * np.pi * f * x) + .5 * np.sin(2 * np.pi * f * 2.71 * x)) * np.exp(-x * 130), .05 if parte in (0, 3) else .03, -.35 if q % 8 == 0 else .35)
def toca(s, m, v):                                                   # sino de vidro (FM)
    n = int(2.4 * SR); x = np.arange(n) / SR; f = hz(m); poe(sino, s * T16, (np.sin(2 * np.pi * f * x + 1.5 * np.exp(-x * 6) * np.sin(2 * np.pi * f * 3.5 * x)) * np.exp(-x * 2.3) + .35 * np.sin(2 * np.pi * f * 2 * x) * np.exp(-x * 4)) * env(n, .003, .2), v, .18 * np.sin(s))
TEMA = [(0, 76), (6, 74), (10, 71), (16, 74), (22, 71), (28, 69), (32, 71), (38, 67), (42, 69), (48, 71), (56, 74), (64, 78), (70, 76), (74, 74), (80, 71), (88, 74), (96, 73 + 1), (102, 71), (108, 69), (112, 66), (120, 69)]
for s, m in TEMA: toca(16 * 16 + s, m, .19); toca(16 * 16 + s, m + 12, .045)
for s, m in ((0, 83), (24, 78), (64, 81), (88, 79)): toca(s, m, .07)
for s, m in ((8 * 16 + 60, 78), (8 * 16 + 92, 81), (8 * 16 + 124, 83), (24 * 16, 76), (24 * 16 + 12, 71), (24 * 16 + 32, 74), (24 * 16 + 44, 71), (24 * 16 + 64, 74), (24 * 16 + 76, 69), (24 * 16 + 96, 69), (24 * 16 + 112, 66)): toca(s, m, .12)
sino = eco(sino, 6, .34, 4)
for b in (7, 15): n = int(BAR); x = np.linspace(0, 1, n); y = filtro(np.pad(rng.standard_normal((n, 2)), ((0, N - n), (0, 0))), lambda f: alta(900, 1)(f) * baixa(6000, 1)(f))[:n]; poe(bat, b * BAR, y * (x ** 3)[:, None], .035)   # sopro que sobe antes da parte nova
p = pulso[:, None]; seco = tapete * p * .72 + arp * (.45 + .55 * p) + baixo * p * .74 + sino * 1.25 + bat + tic
mix = seco + sala(filtro(tapete * .30 + arp * .34 + sino * .60 + tic * .8, alta(220)), 2.6, 5200) * .55 + sala(filtro(bat, alta(400)), .7, 6000) * .10
mix = filtro(mix, lambda f: alta(28)(f) * (1 + 1.1 * alta(2600, 1)(f)));      # corta o que não se ouve e abre o brilho
mix /= np.sqrt((mix ** 2).mean()); mix = np.tanh(mix * .17 * 1.25) / 1.25; mix *= .84 / np.abs(mix).max()
if __name__ == '__main__':
    with wave.open(sys.argv[1], 'wb') as w: w.setparams((2, 2, SR, 0, 'NONE', '')); w.writeframes((mix * 32767).round().astype('<i2').tobytes())
    print('%.3f s, pico %.2f, RMS %.1f dB' % (N / SR, np.abs(mix).max(), 20 * np.log10(np.sqrt((mix ** 2).mean()))))
