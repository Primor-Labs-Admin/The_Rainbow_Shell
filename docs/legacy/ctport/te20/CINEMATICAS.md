# Cinemáticas externas — abertura opcional

The Rainbow Shell pode reproduzir uma abertura criada e autorizada pelo jogador, antes de iniciar o motor. Nenhum vídeo acompanha o código. Ative o módulo e a preferência **Cinemáticas externas** (desligada por padrão) em Configurações > Imagem. Z, X, Enter, Esc ou Start pulam a abertura. O modo original e a recuperação não exibem a abertura.

Exemplo de `mod.json` na pasta `abertura_externa`:

```json
{
  "id": "abertura_externa",
  "name": "Abertura externa",
  "options": [
    {"id":"desligado","name":"Desligado","patches":[]},
    {"id":"ligado","name":"Ligado","patches":[],"cinematicas":{"abertura":"abertura.ogv"}}
  ]
}
```

Coloque `abertura.ogv` na mesma pasta. O nome aceita de 1 a 64 caracteres ASCII (letras, algarismos, hífen, sublinhado) mais a extensão minúscula `.ogv`. Não são permitidos subpastas, caminhos absolutos, links simbólicos, vídeos soltos ou outras extensões de vídeo. O limite total descompactado continua 256 MiB; não aumenta a superfície de alocação do instalador. Reprodução Theora/Vorbis, até 1920×1080, com proporção preservada e volume de música. O limite de execução é 15 minutos; 5 segundos sem avanço interrompem o vídeo. Esses limites são decisões técnicas conservadoras, não garantia contra todos os erros de decodificação.

Use `python3 -I tools/trsmod.py empacotar abertura_externa -o Abertura.trsmod` e `python3 -I tools/trsmod.py conferir Abertura.trsmod`. Instale pelo Abalone. Se houver mais de uma abertura ativa, arquivo inválido ou ausente, o launcher informa o motivo e inicia o jogo sem o vídeo. A tentativa acontece no máximo uma vez por sessão do launcher.

Somente vídeos de autoria própria ou com licença que permita seu uso. Não distribua filmes comerciais nem arquivos do jogo.

Prova sem ROM: `GODOT=/caminho/godot bash tests/rainbow/te20_cinematicas_prova.sh`, com e sem DISPLAY. Os vídeos sintéticos são gerados no momento por ffmpeg e removidos ao sair.
