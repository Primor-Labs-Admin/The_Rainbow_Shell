# Efeitos sonoros novos (Vozes R14.11-EFEITOS)

- 197 efeitos recriados por síntese em código (`tools/efeitos_sintetiza.py`): 179 de campo e menus e 18 de batalha que ainda tocavam o som original, mais o soco da Ayla (batalha E7, gerado e aprovado por ouvido). Cada um foi aprovado ou refeito pelo produtor, um a um.
- O sintetizador só usa números medidos do som original (altura, brilho, envelope); nenhuma amostra do jogo é copiada. Os originais saem da ROM do próprio jogador e nunca entram no repositório nem nos pacotes.
- Entram no módulo `golpes_novos` do `Vozes.trsmod` (linhas `F` e `B` do `audio/mapa.txt`). Efeitos que repetem (vento, chuva, máquinas) viram um laço curto de 0,5 s com emenda suave; os longos são cortados em 2,4 s com fade para caber no teto de 64 MiB de PCM do motor.
- Conferido: `trsmod.py conferir --rom` OK, o motor carrega o perfil (controle negativo: sem um arquivo, "invalid profile"). Não conferido: som real em jogo; aprovação final depende de ouvir no jogo.
