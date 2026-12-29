## Consolidação R40C2B — horizonte parametrizado (08/12/2026)
R40C2A: ambos os CI de compilação 48082135760/48082297298 concluídos success. R40C2B: motor 70bb7d8/082a5c4, mods 3515e42. Compositor de horizonte agora usa 12 parâmetros externos (CTWD, planos, registros, intervalo de brilho, faixa sem repetição, deslocamento de tiles, remapeamento de cores, delta de página); sem valores específicos históricos de seleção, mapa e paleta na implementação. Primitiva ainda restrita a duas camadas 4bpp, simetria e mistura de cor; não é linguagem arbitrária de composição, nem certificação da limpeza de todo o motor. Perfil antigo tipo 1 sem parâmetros recusado, atualizar conjuntamente; preview RACEPICCMP_ART/STEAM exige seleção CT_SEQ_MOD/CT_SEQ_RULES e RACEPICCMP_SEQ_STAGE. CI mods 48083089151 success (44 controles de sequência, pacote DEV 12 extensões), Abalone 48083580112 success, ponte 48083580127 success (249 controles). CI motor 48083580020: regras C e comparação sintética de callbacks contra referência imutável 710a4ad aprovadas (1.122.246 comparações calculadas pelos loops, incluindo coordenadas remapeadas, com/sem CTWD sintético; outro perfil e invalidação). Compilação integral nova ainda em andamento na conferência. Não há prova visual com dados reais. Próximo: R40D auditar PR43, integrar HD real sem alterar simulação, depois R41 inventário estrutural/negativos e R42 distribuição; R39D exige dados locais. Main intacta.

## R40B — retirada de arte compilada vazia (08/12/2026)
R40A: CI mods 48076366369 success; controle CTME nativo do CI motor 48076562367 success, compilação integral a conferir. R40B: header `motor/src/art/entry3_sides.h` (blob 921da30e) tem 36.864 pixels transparentes, sem stamp ativo; confirmado por leitura do recurso integral. Removidos do motor header, gerador específico `motor/tools/scene_art_entry3.py` e canvas/stamps/RLE compilados. Arquivos exatos seguem na frente mods 94688eb (gerador blob 2ca7d865), sem incluí-los no pacote DEV. O argumento `own` da API de preview permanece por compatibilidade, sem arte compilada; comportamento esperado dessa área é transparência. CI verifica blobs/ausência/neutralidade estática e recompila. As regras especiais de composição das sequências 3/6 permanecem no C; não confundir remoção de placeholder vazio com externalização da implementação ou renderização HD. CI pendente, sem ROM nem comparação visual. Próximo: contrato declarativo para regras de sequência e renderer HD; R39D exige dados locais autorizados. Main intacta.

# MOTOR-R02A — Matriz de separação (inventário inicial)
Base auditada: 0fe05863cfa4f3beef9da1a10f98b9c32e77cebf. Main consultada: 4eac42cd593eb667d1d683f9b9ff7c14284900f8 (PR57). Árvore Git: 874 blobs em motor/, sem truncamento. Inspeção dirigida das fontes/headers e CMake; NÃO é auditoria linha a linha de todos os 874 arquivos. Classificação mista exige extração seletiva, não remoção de arquivo inteiro.

| Componente / evidência | Classe | Destino e ação | Prova necessária |
|---|---|---|---|
| CMake CT_FIELD_SRC / CT_SRC_SEQ / CT_SRC_ENGINE / CT_SRC_SOUND, LakeSnes | Base, misto | Preservar execução original; auditar inclusão transitiva e dados gerados | Build datafree, regressão apropriada ao nativo |
| field.c, battle.c, menu.c, title_intro.c, seq_*.c | Base, misto | Preservar máquina de jogo; localizar desvios opcionais e trocar por pontos de extensão | Original vs referência e seleção externa |
| title_intro_mods.c (incluído por title_intro.c, não unidade independente) | Mod incorporado, misto | Separar composição avançada e interpolação específica; manter primitivas genéricas | Quadro original e extensão externa |
| present.c / present_vk.c | Base + infraestrutura | SDL/OpenGL/Vulkan e amostragem básica; efeitos opcionais vêm de extensões | Render sem extensão e com recurso sintético |
| settings.c/h | Base, misto | Defaults zeram vozes e opções extras, mas INI permite ativar sem mod. Manter controles/volume/resolução; opções específicas somente de extensão instalada | INI legado não ativa mod ausente |
| overlay.cpp | Base, misto | F1 tem seletores Steam margins, scene adjustments, fill bottom lines, vozes e idioma. Expor funcionalidades específicas somente via manifesto validado | UI limpa, seleção confirmada |
| launcher.c / launcher_ui.cpp | Base, misto | Importação e preparação local; auditar extração e localização; nenhuma descoberta implícita de extras | Sem dados, dados válidos, erros explícitos |
| idioma.c/h | Mod incorporado + infraestrutura | PARES[] inglês/PT compilado; exportar catálogo para mod Português; loader genérico com validação de placeholders de formato antes de usar tradução | Sem catálogo retorna chave original; teste com catálogo externo, formato inválido recusado |
| voz.c/h + dr_mp3.h | Infraestrutura, misto | Leitura CT_VOZ_MAPA/CT_VOZ_RAIZ, decodificação e mistura são infraestrutura; regras específicas de personagem/ação devem ficar no manifesto externo | Eventos e PCM sintéticos, ausência de mapa = silêncio adicional |
| widext.c/h | Infraestrutura, misto | Leitura de ct_wide.dat local, atualmente específica de margens Steam; generalizar recurso externo e manter dados de origem somente locais | Ausência de mod preserva original; recurso sintético |
| scene_art.c/h + src/art | Mod incorporado | Funções de cena e tabelas de arte próprias geradas; preservar no histórico e converter para extensão declarativa | Comparação de cena e ausência de arte no binário |
| sprite_png.c/h | Infraestrutura | Substituição externa; validar CT_SPRITES_MODS e índices, não empacotar folhas comerciais | Sprite sintético ativado/desativado |
| ct_mods.c/h, datapack.c/h, assets.c, romview.c | Base + infraestrutura | Overlay CTMD local e fallback tabelas; seleção atual aceita nomes sem validação suficiente; fallback depende de ROM view e não suporta tudo. Validar seleção e diagnóstico | Entrada válida, conflito, hash errado, caminho inseguro, ausência de CTMD |
| Godot main.gd, menu.gd, mods.gd, importar_rom.gd | Interface oficial, misto | Abalone preservada. scan padrão busca res://mods e pasta do executável, autoativa novas vozes; grupos por ID, shaders internos; extração apaga atualização anterior antes de gravar; jogar() só passa --assets. Corrigir importação e separar extras | Importação desativada, atualização transacional, comunicação real |
| tools, tests, disasm, scripts, assets/*.py | Desenvolvimento/extração | Só importadores indispensáveis entram na distribuição; notas e testes não entram por padrão | Lista branca, auditoria recursiva |
| src/data, src/xlat gerados, ROMs, ct_assets.dat, ct_tables.dat, CTMD, saves, conteúdo comercial | Não distribuível | Nunca no pacote ou CI; geração apenas no ambiente autorizado | Auditoria de bytes e direitos local |
| PRs39/43/50/52/53/54/55 | Implementações opcionais históricas | Não mesclar no motor; recuperar seletivamente na frente mods conforme contrato | Evidências individuais e combinadas |

O artefato 47787247404 é compilado, mas não certificado limpo. Defaults desligados não são prova. A classificação acima não autoriza remover componentes mistos sem preservar suas funcionalidades e criar testes de regressão. Ainda faltam auditoria detalhada dos call sites, headers transitivos, arte e direitos, e prova de gameplay. Próximo: externalizar catálogo de idioma (primeira fatia verificável), e seguir com apresentação, áudio, opções específicas. Nenhuma alteração na main.

## Atualização — fatia 02
A tabela de 111 pares de idioma.c foi externalizada para a frente mods (d050f67). Carregador TRSCAT/1 e 8 controles aprovados, ausência de catálogo retorna inglês; seletor condicionado à disponibilidade. A API e enums legados ainda precisam de revisão para generalização. Os demais componentes opcionais da matriz continuam pendentes. Ver LOTE01_FATIA02.md.

## Fatia 03
Catálogo de interface importável em trsmod, testado com pacote real em Godot isolado (25/25). Proveniência CTMD verificada no núcleo em modo estrito (11/11 controles sintéticos). Restantes funcionalidades opcionais compiladas ainda pendentes. Ver LOTE01_FATIA03.md.

## Fatia 04
Mapas de eventos de áudio ficam exclusivamente na frente mods; C valida mapa/raiz e reproduz WAV/MP3 sintéticos, 12/12 controles; overlay sem checkbox específico de voz. API histórica de eventos do jogo preservada. Não há homologação de voz em gameplay; outros comportamentos incorporados ainda pendentes. Ver LOTE01_FATIA04.md.

## Fatia 05
Infraestrutura genérica de endereçamento de diálogos expandidos, sem tradução no código: três rotas da VM atualizadas, 10/10 controles C e 4/4 testes de extração artificial. Setup/replay e tabelas relocadas continuam pendentes. Ver LOTE01_FATIA05.md.


## Atualização 2026-12-07 — ponte ExHiROM e extração relocada

- `ctlib.expanded.py`, `assets/text.py`, `tools/gen/menu_desc.py` e `tools/gen/menu_techrom.py`: infraestrutura genérica de leitura de ponteiros e extração de dados a partir da ROM local; não carregam manifesto, regra ou payload específico de mod.
- `rom_verify.c` e `ctlib/rom.py`: aceitam 8 MiB somente com SHA-1 exato fornecido pela ponte local; a imagem base de 4 MiB permanece imutável e canônica.
- `snes_other.c`/ `cart.c`: leitor ExHiROM é exercitado por teste sintético de integração; nenhum dado de tradução ou áudio é adicionado ao motor.
- O trabalho não certifica a limpeza integral do motor: os componentes mistos já identificados na matriz original continuam pendentes de auditoria/externalização seletiva.
