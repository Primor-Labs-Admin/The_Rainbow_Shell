# Música do launcher Abalone — Maré de Cristal (1.0.8)

- Composição procedural original: 8 compassos, 16 s, PCM mono 16-bit 22.050 Hz; timbres sintetizados de sino, harpa, pad e baixo. Sem ROM, samples ou melodia comercial.
- Configurações > Som > Música do menu Abalone. Padrão ligado, opção persistida em .choices.json (chave .menu_music); efeito imediato. Independe do perfil de jogo e da instrumentação SPC/orquestrada. PT-BR/EN.
- Volume fixo discreto (-12 dB). Repetição contínua com caudas de notas e ecos circulares. O player só toca com o launcher visível, sem partida ou preparação em andamento. Para antes de iniciar o motor e volta quando o launcher reaparece; pausa e menus dentro da partida não tocam a trilha.
- Em ambiente headless o launcher não inicia música automaticamente. Se a faixa estiver ausente/inválida, o launcher continua sem música.
- Os empacotadores Linux e Windows já copiam abalone/project integralmente e incluem os arquivos no SHA256SUMS. Não requer mod, alteração do C, save ou dependência adicional.
- Teste: `godot --headless --path abalone/project --script res://test_menu_music.gd` (sem ROM). Verificar também persistência, áudio real, alternância e transição launcher/jogo/pausa/retorno em Linux e Windows. A validação executável e a geração de novos pacotes não foram realizadas neste commit; preservar os assets da release v1.08 até homologação.
