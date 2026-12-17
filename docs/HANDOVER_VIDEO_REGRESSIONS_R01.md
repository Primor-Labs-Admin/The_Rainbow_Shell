# HANDOVER — Correções de gameplay antes do vídeo RS (R01)

Data: 17/12/2026. Versão **1.0.9**, sem alteração da main, releases, saves ou dados do jogo. 
Branch de trabalho: `fix/1.0.9-video-regressions-r01`.
Base: `c3b9c9b2a05e502e3d1178f7cf3969d3b0224e25` (CI da base: 49923435105 e 49923435137, sucesso).
Código candidato publicado: `4687537ed91bdd18c31fce84cb4f4680376a1a78` (menu), `b61d2586c82f6c40decef297d5fd64dd1783c1c9` (apresentação).

## Escopo
1. #19: travamento temporário ao selecionar Marle > técnicas triplas no menu original, relatado pelo produtor. Não capturado no vídeo.
2. Widescreen: vídeo privado 2026-12-17 06-29-11.mp4 (21,7 s, 1280x720/30 fps). A área de plataformas suspensas ligadas por correntes apresenta cortes verticais visíveis de terreno aproximadamente aos 8–10 s. ID exato da localização não confirmado.
3. Voxel/diorama alterna para 2D quando entra em uma floresta ainda não identificada, segundo usuário. Não confundir fallback temporário com preferência desativada.

## Alterações efetivamente publicadas nesta branch
- menu.c, CtMenuTechList: grupo final (36) termina com sentinel zero; iteração int sem limite podia não terminar normalmente. Limitar grupos a até 8 bits e final a uma entrada; charId válido 0..6; respeitar saídas opcionais NULL e cap.
- field.c: fieldVisualBounds usa máscara ativa da VM somente em exploração estável, sem mudar os limites carregados/reset do motor. Widescreen usa o recorte atualizado na câmera, composição e classificação de fundos; margens estáticas não são usadas com máscara alterada. Cache de fundo inclui limites.
- fieldVoxelPicture/Battle: remover restrição incorrecta w==256 ou w==398; aceitar faixa do renderer e motion (256..544), com checagem de igualdade da largura e demais proteções.
- Normalizar condições de fallback de voxel, manter restrições de segurança. Logs opt-in CT_TE_VOXEL_WHY=1 e CT_WIDE_WHY=1; [voxel-state] identifica estado/loc/width e preferência, [wide-state] identifica mapa/máscara. CT_TE_VOXEL_BENCH não mistura larguras.

## Testes locais realizados (componentes sem ROM, não gameplay)
- Código anterior do iterador final em fixture sintética excedeu timeout de 2 s; candidato terminou.
- 2.509 verificações da listagem (7 personagens, 3 abas, cap, saídas nulas, limites, grupo final), 1.758 verificações dos wrappers voxel e câmera/máscaras; UBSan, sem falhas.
- Renderer existente tests/rainbow/test_voxel_diorama.c: 51 verificações em cada largura 256, 306, 340, 358, 398, 448, 522, 544 (408, sem falhas, UBSan). Em teste sintético.
- O teste temporário extraiu funções exatas de menu.c/field.c e empregou fixture sintética e stub de saída de renderização. Arquivo de teste temporário não foi persistido antes de mudança do ambiente; reconstruir no repositório para garantir regressões permanentes. Não declarar a compilação integral ou homologação de gameplay aprovadas.

## Pendências prioritárias do novo chat
- **Novo achado a implementar e comprovar**: fieldVoxelRoom exige f.W==C.cw*16 e f.H==C.ch*16, mas scene.c compõe canvas com a maior BG (BG2/BG3 podem ser maiores que colisão). Assim falsamente rejeita salas válidas. Permitir dimensões independentes se recorte alinhado couber integralmente em AMBOS; copiar textura/prio pelo stride f.W e shape pelo stride C.cw. Rejeitar bounds inválidos e wraps sem geometria confiável, não fabricar colisão. Este achado não foi publicado/testado conclusivamente.
- Recriar teste persistente e integrar CI; usar a compilação limpa da rotina existente .github/workflows/save-slots-dates-r01.yml (cmake -S motor -B <build> -G Ninja -DCMAKE_BUILD_TYPE=Release -DCT_DATAFREE=ON -DCT_SO_JOGO=ON; ninja -C <build> TheRainbowShell). Preferir workflow isolado sem publicar release, artefato Linux/Windows candidato só após build.
- Identificar o loc do vídeo pela sessão do produtor; validar máscara original versus live, camadas/margens e widescreen 16:9/16:10/21:9. Não afirmar que a falha gráfica está corrigida em jogo; live mask é correção genérica consistente com código, não confirmação de causa da cena gravada.
- Floresta: obter log [voxel-state] sem ROM/save/pixels, motivo específico (mask, ring, bg3row, colour, window, etc.). Não remover proteção de efeitos complexos às cegas; se possível reproduzir em múltiplos cenários e corrigir a causa preservando fidelidade. Confirmar reativação automática após transição segura, sem alterar preferência.
- Manter main/release 1.0.9 estável; CI e revisão antes de promoção autorizada. Não retomar gravação até o produtor homologar.

## Retomada
Abrir chat independente no mesmo projeto, ler este handover e a branch, registrar/atualizar issues, executar próximo lote substancial. Não reiniciar do zero. Vídeo fica em espera; RS-001 a RS-004 preservados.
