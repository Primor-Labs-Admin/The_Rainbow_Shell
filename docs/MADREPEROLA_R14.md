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

## Encerramento da CI R14
CI 49646198501: 10/10 jobs aprovados, 17 artefatos. JOGAR completo e limpo: seis manifestos, duas inicializações nativas, preferências preservadas, corrupção rejeitada e restauração. Escala 315/315, 96 diferenças; Start 16384 verificações; módulos 120/120. Pacotes completos e limpos Linux/Windows aprovados na extração e smoke. Avisos Node.js 20 e alternativas MinGW permanecem; hashes externos registrados, não recalculados independentemente. Homologação física, gameplay e parecer artístico H01–H13 pendentes. Candidato técnico, não promover. Evidência funcional bb350abd97d38b7d0af738fbfeac2d720b3f63aa.
