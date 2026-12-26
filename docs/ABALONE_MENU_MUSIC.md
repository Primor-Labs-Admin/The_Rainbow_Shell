# Música do launcher Abalone — Maré de Cristal (1.0.8)

- Composição procedural original: 8 compassos, 16 s, PCM mono 16-bit 22.050 Hz; timbres sintetizados de sino, harpa, pad e baixo. Sem ROM, samples ou melodia comercial.
- Configurações > Som > Música do menu Abalone. Padrão ligado, opção persistida em .choices.json (chave .menu_music); efeito imediato. Independe do perfil de jogo e da instrumentação SPC/orquestrada. PT-BR/EN.
- Volume fixo discreto (-12 dB). Repetição contínua com caudas de notas e ecos circulares. O player só toca com o launcher visível, sem partida ou preparação em andamento. Para antes de iniciar o motor e volta quando o launcher reaparece; pausa e menus dentro da partida não tocam a trilha.
- Em ambiente headless o launcher não inicia música automaticamente. Se a faixa estiver ausente/inválida, o launcher continua sem música.
- Os empacotadores Linux e Windows já copiam abalone/project integralmente e incluem os arquivos no SHA256SUMS. Não requer mod, alteração do C, save ou dependência adicional.
- Teste: `godot --headless --path abalone/project --script res://test_menu_music.gd` (sem ROM). Verificar também persistência, áudio real, alternância e transição launcher/jogo/pausa/retorno em Linux e Windows. A validação executável e a geração de novos pacotes não foram realizadas neste commit; preservar os assets da release v1.08 até homologação.

## Verificação complementar — 2026-12-14

- Runtime Linux Godot 4.4.1.stable.official.49a5bc7b6 recuperado do pacote privado p21 no Drive: sete partes e arquivo completo conferidos pelos hashes do acervo. SHA-256 do runtime `820f3fec74869f088dc4509737a5d30a8b54208a75d148ec26da9e0e839d9d9a`, igual ao documentado em COMPILAR.md.
- Em projeto Godot isolado, script menu_music.gd idêntico ao blob `3b68b2f8fc8aabc3bb76ebee56144d4ab953253e` e WAV reconstruído idêntico ao blob `35d761da4514db7369fb668ad735a8010b138d60`: teste headless retornou 0, verificou formato, duração, modo e fim do loop, ligar, desligar, religar e não recriar stream enquanto ativo. Houve aviso de objeto retido ao encerrar o primeiro teste isolado e ausência de cache de classes do projeto mínimo.
- Teste negativo sem WAV retornou 0 e emitiu o aviso esperado, sem iniciar playback.
- Não é homologação de áudio audível, persistência na UI, catálogo completo de idiomas, launcher completo ou gameplay. O teste integral test_menu_music.gd não foi executado. Não há MinGW/Wine neste ambiente, nem pacote atualizado. A release permanece intacta. Versão 1.0.8.

## Integração do launcher — 2026-12-14

Base e76f0d15a39f5e2f356f675125d761ca8a0bd668. Projeto de produção reconstruído com 31/31 blobs verificados contra a árvore Git, sem alterar os arquivos de produção. Godot 4.4.1 oficial (modelo release recuperado), Linux Xvfb/Mesa llvmpipe, driver de áudio Dummy.

- Teste integral de música: 0 falhas. Catálogo de idioma: 24 verificações, 0 falhas. Modo de jogo e persistência: 0 falhas.
- Novo teste `test_menu_music_launcher.gd`: 21 verificações, 0 falhas. Mixer avança e atravessa a fronteira do loop; opção única em ambos os perfis, persistência liga/desliga, menu oculto, preparação/conversão, processo filho sintético e retorno ao menu. O processo filho não é o motor. Dados temporários independentes do usuário.
- Avisos anteriores de AudioStreamPlaybackWAV no encerramento do teste desapareceram depois de permitir que o mixer processasse o stop antes de liberar o player. Apenas aviso de VSync em Xvfb. Não houve alteração no player de produção.
- `GODOT=/caminho/godot bash tests/menu_music_prova.sh` é o novo comando reproduzível (Linux com Xvfb). O script é novo; os comandos equivalentes foram executados sobre a cópia com recursos de marca já importados.
- Ainda não é audição física, partida com ROM, execução em Windows ou reconstrução de pacotes. Sem alteração de versão, tag, release, mods ou saves.

## Trilha própria do Time Egg — 2026-12-26

- O tema Time Egg deixa de usar a faixa Abalone. A nova trilha (`abalone/project/audio/timeegg_menu.ogg`) tem 80 s, estéreo, mi menor, 96 BPM: tapete, arpejo, baixo, batida suave, sino de vidro e tique de relógio.
- Composição procedural original, feita por `tools/timeegg_musica.py`; sem amostras nem melodia comercial. Repetição sem emenda. Madrepérola e os demais temas continuam com a faixa de antes.
