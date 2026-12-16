# Madrepérola R14 — homologação final e distribuição candidata
15/12/2026 · versão 1.0.8 · branch isolada design/madreperola-r14.
Base documental 5292618b251dd12904c2f637a7f2ead55d58d94c, base funcional aa6ba2b286c683543a84b4961f6bb7d1048e7394, CI 49641570886 9/9 success. R13 preservada. Main 747b983c8b39c30310dab41d758bf27ef72ce1ad, tag v1.08 0aa177e4d83bad3a0a8ed7ed5904beef5f65a9d1.
## Alterações
- fe6158f7: sprite_png.c deixa de truncar caminhos. joinPath retorna sucesso/falha, valida capacidade antes de copiar, caminhos de base/edição/lista com limite explícito; modo estrito recusa configuração excessiva ou recurso com caminho inválido; modo legado pode ignorar camada inválida. Não alterar formato dos sprites.
- a9cff3df: battle.c amplia buffers de trace da vitória (não altera estados de combate).
- 8f5821c1: ct_ui_b.c amplia buffer decimal de itens (não altera limites, layout ou contagens válidas).
- 14359e75: fixture recovery amplia caminho de .lock.
- 5459625e: derivador R14 verifica checksum do mesmo commit, remove quatro .trsmod, modifica somente VERSAO.txt e SHA256SUMS.txt, compara arquivos reextraídos.
- a82414fb: teste do JOGAR.exe efetivamente empacotado, seis manifestos, duas inicializações headless nativas, configuração pré-semeada preservada, corrupção de BUILD.txt rejeitada e restauração do arquivo original. Perfis descartáveis APPDATA/LOCALAPPDATA/USERPROFILE/TRS_DADOS; sem ROM. Não prova a escolha manual de preferências na interface do Windows nem preparação de dados reais.
- 1e580f34: teste de ciclo de vida com API do launcher real e quatro .trsmod publicados, verificação de recibos e manifestos, duplicata, retirada temporária da origem e fallback do catálogo, restauração, confirmação/remoção pela lixeira, reimportação, coexistência, conflitos de patches e modo neutro sobre buffer sintético. Atualização segue política existente de remoção explícita e reimportação; teste usa a mesma versão do módulo, não prova migração entre duas versões diferentes. Não recriar sistema existente.
- bb350abd97d38b7d0af738fbfeac2d720b3f63aa: workflow R14 conserva os 9 jobs R13, inclui gate de módulos, JOGAR completo combinado/limpo Windows, JOGAR Linux limpo, flags de diagnósticos estritos e checks de avisos nos quatro arquivos. Compilações dependem dos quatro gates anteriores. Não promover release.
## Evidências confirmadas na CI 49646198501
URL https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/actions/runs/49646198501
- mod-lifecycle 152906232491 success: quatro hashes originais e Godot conferidos; 120 checks, 0 failures. Log artefato 16929032614 SHA256 ZIP externo a723611dfebe9d0ed5da57e482c63bad26ec5cc5af63236b28c939085ac3a2aa.
- windows-audit-compile 152906232458 success; windows-save-audit 152906740795 success, seis grupos WIN PASS: bloqueio/liberação entre processos, compartilhamento impeditivo preserva ativo/backup, recusa de junção, checkpoint independente e backup corrompido, datas e sync, ausência de temporários em falhas tratadas. Log 16929721513.
- local-validation 152906232528 success: ferramenta completa 560/560 (14 data/boot, 315 escala com 96 diferenças, 53 pausa, 22 recuperação, 47 navegação, 23 importação, 86 display); 185 codec; recuperação e falha de escrita R12/R13. Interrupção controlada agora executada na CI: 3/3 fases, primeiro caso um temporário órfão esperado, bytes ativo/backup intactos. Não equivale a queda de energia.
- Demais jobs em andamento na consulta; não alegar aprovação integral R14 ou oferecer artefatos novos antes de verificar a CI. As 1506 verificações e 16384 Start são baseline R13, reexecução integral R14 pendente de confirmação.
## Matriz H01–H13 (evidência automatizada parcial, não aprovação do produtor)
| ID | Evidência atual | Ainda necessário |
|---|---|---|
| H01 | R13 startup limpo Linux/Windows; R14 JOGAR nativo programado | verificar CI R14, primeira preparação autorizada e reinício |
| H02 | R13 PT/EN, reversão e preferências; R14 ferramenta display/escala | interface real, reabertura JOGAR Windows |
| H03 | R13 registros/sintéticos de exploração | diálogos, escolhas, eras e tradução real |
| H04 | R13 menus sintéticos | regras e operações de inventário/loja/equipamento em jogo |
| H05 | R13 16384 Start e combate data-free | combate real, todos comandos/alvos |
| H06 | R13 minimapa data-free; R14 recovery PASS | história real, localização e persistência |
| H07 | R14 gates POSIX/Windows aprovados, interrupção 3/3 | saves autorizados, energia/armazenamento físico |
| H08 | R14 navegação e exibição sintéticas | teclado/mouse/gamepad físicos e reconexão |
| H09 | R13 regressões música/idioma | áudio SPC700, vozes, volumes em gameplay |
| H10 | R14 ferramenta 315 escala/96 diferenças | inspeção final das capturas e proporções em gameplay |
| H11 | R09 benchmark software OpenGL somente launcher, não FPS de jogo | hardware modesto e sessão prolongada |
| H12 | R13 comparativos sintéticos preservados | parecer artístico do produtor |
| H13 | R14 120 checks de lifecycle e conflitos, pacote limpo R13 | CI R14 deriva e smoke, atualização com versão distinta e recursos reais durante gameplay |
## Parecer provisório
R14 em validação, não promover. Aprovados os gates iniciais de segurança e módulos. Compilação integral, avisos residuais, JOGAR.exe, novos artefatos, comparação visual e checksums ainda exigem verificação da CI final. Nenhum teste em perfil real, nenhuma ROM/dado extraído publicado. O teste de execução local de ciclo de vida não foi executado no container; a evidência é a execução no runner Linux. R13 permanece alternativa estável candidata. H01–H13 não devem receber PASS integral até o produtor validar as partes físicas/legítimas. Não alterar main, release, versão ou distribuições anteriores. Próxima ação: concluir a CI 49646198501, corrigir falhas na mesma branch, validar pacotes finais, publicar documentação de encerramento; só então decidir prontidão técnica e solicitar homologação do produtor.


## Encerramento técnico R14 — 15/12/2026
CI 49646198501, checkpoint funcional bb350abd97d38b7d0af738fbfeac2d720b3f63aa: 10/10 jobs success, 17 artefatos, logs de todos os jobs consultados. Menus 1506/1506, Start 16384, escala 315/315 (96 diferenças); mod-lifecycle 120/120; ferramenta 560/560 (subconjunto), codec 185/185, SHA 15 vetores, segurança POSIX/Windows, interrupções 3/3. Sem falhas a corrigir nesta CI. JOGAR.exe limpo e combinado: seis manifestos, duas inicializações headless cada, preferências pré-semeadas preservadas, recusa corrupção e restauração, perfil isolado; logs 16929617769 e 16929772245. Não prova alteração manual da preferência nem instalação de dados comerciais. Linux JOGAR limpo reexecutado localmente rc=0, Godot 4.4.1, zero migrações; ldd sem dependências ausentes. Sem ROM, saves reais, áudio ou hardware físico.
### Distribuição candidata verificada independentemente
| Pacote | Artefato | SHA256 interno | Bytes | Arquivos/manifesto |
|---|---:|---|---:|---:|
| Linux limpo | 16930598007 | 1544097b04aad729a3e741fb8160e3338a9878346388501233e933975c067a5b | 36467028 | 107/106 |
| Windows limpo | 16931257241 | 4489709a9d44203b7d3f18797673ac002d6e9b7b39d0528c8b722e7ee5f884cc | 56296316 | 140/139 |
| Módulos independentes | 16931441787 | b8c9142b64414d30d6fa7021f862968c5f0173ca413da5a962809928e2d30501 | 56315120 | 5/4 |
| Linux combinado | 16931371950 | a28a2375b7a45ccbdf4a2c3975bdd6afd154a9a5218adfa08e3a3d4761ff024b | 92781231 | 111/110 |
| Windows combinado | 16930861183 | 5fc111e225b4f59076181c556255d1808b671b35e1be7161001cb4d58bab5268 | 112365941 | 144/143 |
Os cinco ZIPs externos foram baixados e tiveram SHA256 recalculado e CRC verificado; arquivos internos validados contra seus checksums e manifestos completos, paths relativos seguros, sem entradas symlink, .sfc/.smc/.srm/.state. ZIPs externos na ordem da tabela: 845be79d5f03b2af979ffb0f97ec8ba275b6f8b24eecd3d1b03f2e48e43bff41; dd4e0913eec53751f202496ade44b103c8f813d2f4b18365423d9c4fe09b6bdd; f7264f034827dbec70faff72aa834d7d625874f57810b259432899587db2b8f4; 1411fce5e355ef4f0d696324463612eec9e06cdb34f7f677459e89117d5f3db7; af79d2b2717a54fc59cb9f1b91e02861cd21991eb483500963ce15b9f70323c8. Identidade limpa/combinada: 105 Linux e 138 Windows bytes idênticos; somente 4 módulos removidos e VERSAO.txt/SHA256SUMS.txt alterados. Quatro hashes de módulos iguais nos três pacotes.
### Comparativos
Todos os 140 PNGs R14 baixados e comparados com R13. Escala 48/48 (16928962905), menus 24/24 (16930116127), exploração 28/28 (16929287481), combate 32/32 (16929107924), launcher 7/8 (16929357260) byte idênticos. O único PNG diferente, comparison_settings_960x720.png, apresenta exatamente um pixel RGB diferente (bbox 627,441 a 628,442 em 1920x720). Não houve diferença relevante de layout detectada nessa comparação. Não é inspeção artística de gameplay.
### Avisos
Quatro avisos alvo R14 não reapareceram nos logs de compilação/testes. Log Windows detalhado (16928754064) contém aviso preexistente/fora do escopo inicial em motor/src/sound/coro.c:45, declaração implícita IsThreadAFiber, também no oráculo; investigar alvo Windows/headers, sem suprimir. Actions emitem DEP0040/DEP0169/DEP0005 (punycode/url.parse/Buffer), update-alternatives MinGW também emite avisos não fatais. Não afirmar build universal sem avisos. Branch R15 já existe, head 2b887a058a8cf000ecd56d802d435888f02bdcef na consulta, com atualização de Actions; não recriar, resetar ou sobrescrever, reconciliar apenas documentação necessária em etapa seguinte.
### Matriz H01–H13 atualizada
| ID | Evidência automatizada R14 | Pendente para homologação integral |
|---|---|---|
| H01 | JOGAR Linux/Windows limpo e combinado, manifestos e inicialização sem ROM | primeira preparação legítima e reabertura no hardware do produtor |
| H02 | PT/EN, sincronização, reversão e persistência de preferências sem alteração manual Windows | seleção manual, reabertura e uso em jogo |
| H03 | exploração, título e registros sintéticos | diálogos, traduções, escolhas e eras reais |
| H04 | menus e escala sintética | operações reais de inventário, equipamento, loja, formação |
| H05 | 16384 Start, HUD e alvo, registros TUI1 data-free | combate real, técnicas, combos, itens e cancelamento |
| H06 | minimapa, paletas, limites e descoberta sintéticos | posição e histórico em jogo e após reabertura |
| H07 | 53 pausa, 185 codec, datas/backup, concorrência POSIX/Windows, interrupção 3/3 | saves reais em cópia privada, falta de energia/armazenamento físico |
| H08 | navegação e display | dispositivos físicos, reconexão e foco |
| H09 | 21 música launcher e Dummy | audição SPC700, vozes e volumes reais |
| H10 | 315 escala, 48 PNG idênticos R13, quatro proporções | cenas reais e hardware |
| H11 | R09 benchmark software OpenGL launcher | FPS/frametime/memória em jogo prolongado no hardware modesto |
| H12 | comparação 140 PNG, 139 idênticos e 1 pixel isolado | aprovação artística do produtor |
| H13 | 120 checks módulos reais, 4 hashes, limpeza, conflito sintético, fallback catálogo e reimportação | atualização entre versões distintas, ativação efetiva e fallback em gameplay |
Parecer: R14 tecnicamente encerrada pelo gate automatizado integral, apta para homologação do produtor, não aprovada para promoção pública. Versão 1.0.8, main 747b983c8b39c30310dab41d758bf27ef72ce1ad e tag v1.08 0aa177e4d83bad3a0a8ed7ed5904beef5f65a9d1 preservadas; release e distribuições anteriores não alteradas. R15 deve continuar da branch existente, finalizar avisos de Actions e investigar IsThreadAFiber, preservar testes e candidatos, fornecer roteiro físico interativo H01–H13, sem promoção sem autorização. Este encerramento é somente documental, CI citada corresponde ao checkpoint funcional.

## Registro da frente paralela R15 (histórico)
A anotação preliminar abaixo precedeu a auditoria independente definitiva acima; a afirmação de hashes não recalculados aplica-se somente àquela consulta.

## Encerramento da CI R14
CI 49646198501: 10/10 jobs aprovados, 17 artefatos. JOGAR completo e limpo: seis manifestos, duas inicializações nativas, preferências preservadas, corrupção rejeitada e restauração. Escala 315/315, 96 diferenças; Start 16384 verificações; módulos 120/120. Pacotes completos e limpos Linux/Windows aprovados na extração e smoke. Avisos Node.js 20 e alternativas MinGW permanecem; hashes externos registrados, não recalculados independentemente. Homologação física, gameplay e parecer artístico H01–H13 pendentes. Candidato técnico, não promover. Evidência funcional bb350abd97d38b7d0af738fbfeac2d720b3f63aa.
