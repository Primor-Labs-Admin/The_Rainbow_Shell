# Efeitos sonoros novos (Vozes R14.11-EFEITOS)

- 197 efeitos recriados por síntese em código (`tools/efeitos_sintetiza.py`): 179 de campo e menus e 18 de batalha que ainda tocavam o som original, mais o soco da Ayla (batalha E7, gerado e aprovado por ouvido). Cada um foi aprovado ou refeito pelo produtor, um a um.
- O sintetizador só usa números medidos do som original (altura, brilho, envelope); nenhuma amostra do jogo é copiada. Os originais saem da ROM do próprio jogador e nunca entram no repositório nem nos pacotes.
- Entram no módulo `golpes_novos` do `Vozes.trsmod` (linhas `F` e `B` do `audio/mapa.txt`). Efeitos que repetem (vento, chuva, máquinas) viram um laço curto de 0,5 s com emenda suave; os longos são cortados em 2,4 s com fade para caber no teto de 64 MiB de PCM do motor.
- Conferido: `trsmod.py conferir --rom` OK, o motor carrega o perfil (controle negativo: sem um arquivo, "invalid profile"). Não conferido: som real em jogo; aprovação final depende de ouvir no jogo.

## R14.13-EFEITOS-SUAVES (22/12/2026): os 203 efeitos sintetizados, refeitos

A primeira versão (acima) normalizava todo efeito ao mesmo pico (0,85), então tocava em média 2,4 vezes mais forte que o original (pico 2,8 vezes), com muito ruído e brilho. Comparando faixa a faixa com os 379 originais extraídos da ROM (espectrogramas e medidas), o sintetizador foi refeito (`tools/efeitos_sintetiza.py`):

- Volume igual ao do original instante a instante (razão média 0,96; antes 2,4); pico 1,2 vezes o original (antes 2,8), com limitador suave.
- Altura medida por autocorrelação (35 Hz a 2,4 kHz, com correção de saltos de oitava): onde há tom, soma de harmônicos com as amplitudes lidas do original (mantém o timbre de onda quadrada, os glissandos e os trinados); onde não há, ruído com o espectro suavizado do original.
- Curva de timbre que tira o "ardido" (cai de 2,5 a 9 kHz), com força menor nos sons que são brilhantes por natureza, para continuarem reconhecíveis (centroide em 0,72 do original, no mínimo).
- Estéreo leve (harmônicos com ±1,5 centésimo de desafinação, ruído parcialmente correlacionado) e sala curta só nos sons longos; grave sozinho ganha harmônicos suaves para tocar em alto-falante pequeno.
- Medidas nos 203: correlação de envelope 0,99 (antes 0,70), distância espectral ponderada 1,5 dB (antes 4,5 dB), energia acima de 4,5 kHz menor que a do original.
- Mesmo mapa, mesmo comprimento de cada arquivo (o teto de 64 MiB de PCM continua em 62,7 MiB); `trsmod.py conferir --rom` OK; o motor aceita o perfil (`CtPlaybackLoad`), controle negativo recusa.

Para refazer: extraia os originais (`CT_EFEITOS_EXTRAI`), depois `python3 -I tools/efeitos_sintetiza.py ORIGINAIS AUDIO_ATUAL SAIDA`.

## R14.14-LACOS (22/12/2026): laços de campo no ciclo real

Todos os 62 efeitos que repetem já tinham linha de laço no mapa (14 de batalha com o ciclo inteiro desde o R14.8; 48 de campo). Os de campo, porém, eram janelas de 0,5 s cortadas sem olhar o ritmo do som, então quem tem ciclo próprio (0,75 s, 1 s, 2 s) soava quebrado a cada volta. Agora `tools/efeitos_sintetiza.py` mede o ciclo do original (autocorrelação do espectro por bandas) e usa um número inteiro de ciclos perto de 0,5 s, ou o ciclo todo até 2,1 s (campo_50 0,75 s, A1 0,72, A7 1,0, D0 1,06, DB 1,37, BB, C0 e FE 2,0 s, E1 0,75 s...). 34 arquivos mudaram de tamanho; sem ciclo claro, ficam em 0,5 s. PCM: 63,6 MiB de 64. A emenda é contínua por construção (fusão de 60 ms).

## R14.15-BATALHA-SUAVE e Inimigos suaves (24/12/2026)

Relato do produtor: os sons de batalha novos estavam ruins; a cada golpe num inimigo saía um "som de robô" horrível. Causas medidas:

- **Som de robô:** `Inimigos.trsmod`, grupo "robos" (`familia_robos_dor`, também `voz_robo_r_dor`, `voz_gato_dor`, `voz_mae_cerebro_dor`, `chefe_dragon_tank_dor`) tocando a cada golpe recebido: bipes de onda quadrada, centroide de 5 kHz e RMS 0,38, mais de 2 vezes o dos outros sons. `tools/inimigos_sintetiza.py` agora faz a dor das máquinas como pancada metálica abafada (`tink`), blips de seno macios, corta agudos (3,2 a 5,2 kHz conforme a família, queda suave) e iguala o volume por RMS (0,085, pico no máximo 0,5). Insetos e aves (hf 47% e 26%) e répteis também perderam os guinchos e chiados agudos.
- **Efeitos de batalha:** os 175 efeitos de batalha que ainda eram do ElevenLabs (e não da síntese) pouco lembravam o original (correlação de envelope 0,18; volume 0,65x; timbre 7,4 dB longe). Foram refeitos com o sintetizador v2 a partir dos originais (envelope 0,99, volume 0,95x, 1,7 dB): `tools/efeitos_sintetiza.py ORIGINAIS AUDIO_ATUAL SAIDA batalha_XX ...` (laços mantêm o tamanho do ciclo; os demais ficam com o comprimento do original + 0,05 s para o motor calar o chip). Ficou de fora o soco da Ayla (batalha_E7), aprovado por ouvido. PCM: 61,6 MiB de 64.
