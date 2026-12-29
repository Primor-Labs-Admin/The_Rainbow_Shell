# R04 — transição inicial

Faixas externas com pelo menos 640 amostras têm rampa de entrada de 320 amostras (~10 ms em 32040 Hz). A rampa não reinicia no loop. Fades do driver e fallback SPC preservados; não é crossfade entre duas faixas. Teste sintético de rampa adicionado à CI final R05. O empacotador é distribuído no artefato independente de mods. A audição real continua pendente.

# R02 — atualização

O empacotador aceita agora arquivos locais .mp3, .ogg e .flac além de .wav, um arquivo por ID, convertendo por FFmpeg para WAV PCM16. Instale FFmpeg para os formatos comprimidos. As preferências Abalone de música externa, efeitos externos e vozes são independentes, aplicadas na próxima sessão; SPC original permanece combinado. O pacote real de músicas não está incluído. Testes locais sintéticos de conversão e pacote aprovados; importação e reprodução real ainda não homologadas.

# Time Egg — áudio avançado R01

Pacotes externos autorizados, sem trilhas comerciais incluídas. Motor existente lê PCM16 WAV mono/estéreo, 8–192 kHz, máximo 300 s por faixa e 64 MiB decodificados. A ferramenta `python3 tools/te_audio_package.py --source PASTA --output Trilha.trsmod --id trilha_alternativa --name 'Minha trilha'` usa `mapa.txt` TRSAUDIO/1 e arquivos `XX.wav`, `campo_XX.wav`, `batalha_XX.wav`. Linhas M ID_HEX GANHO LOOP (loop em amostras a 32040 Hz), F/B ID_HEX GANHO. IDs precisam ser confirmados localmente; não há catálogo de músicas comerciais neste pacote. Copiar .trsmod para mods e importar no Abalone; selecionar em Extensões > Áudio. Não misturar pacotes de áudio ativos. Desligar retorna ao original. Não inclui trilhas prontas, decodificação MP3/OGG, mix SPC independente ou rebalanceamento de skills. Magias rápidas preservam atributos. Testes sintéticos não homologam audição ou gameplay.
