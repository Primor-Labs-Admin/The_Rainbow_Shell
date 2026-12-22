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
