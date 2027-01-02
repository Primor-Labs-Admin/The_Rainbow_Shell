# AGENTS.md — The Rainbow Shell

## Regra obrigatória para todos os agentes (29/12/2026)

Leia primeiro [docs/CONTINUIDADE_OFICIAL.md](docs/CONTINUIDADE_OFICIAL.md). O único repositório autorizado para desenvolvimento, documentação e distribuição é `Primor-Labs-Admin/The_Rainbow_Shell`. O repositório ctport está descontinuado: **não ler como dependência operacional, não enviar nada, não sincronizar, não abrir PRs, não criar branches nem publicar releases nele** (única exceção, de 02/01/2027: guardar arte no ctport privado, como diz a continuidade oficial). Valide URLs de fetch e push antes de qualquer envio. Preserve branches, saves, versões e modo Original; não altere main, tags ou releases sem autorização expressa do produtor.

## Economia de recursos (obrigatório desde 01/01/2027)

Por decisão do produtor, leia e siga [docs/ECONOMIA_DE_RECURSOS.md](docs/ECONOMIA_DE_RECURSOS.md) ao criar ou mudar arte, salas 3D, sons ou pacote: a sala é feita em 3D e entregue como imagem pronta, a arte entra compactada, a fonte é guardada fora do Git, e tudo é medido e comparado antes de entregar.

## Trabalho experimental OpenCode (escopo específico, histórico R01)

Leia docs/ROADMAP_OPENCODE_R01.md, docs/OPENCODE_MISSAO_R01.md e docs/MADREPEROLA_GLOBAL_UI_FIX.md antes de editar. Trabalhe exclusivamente em test/roadmap-opencode. Nunca altere main, tags, versões, releases ou outras branches; não faça merge, force push ou reset destrutivo. Nenhuma alteração fora do clone experimental. Preserve a versão e o baseline autorizados para o lote (1.0.9 era a base histórica R01), modo Original, interfaces, saves e mods. Nunca envie ROM, CTAS, dumps, credenciais, saves, traces brutos, arte comercial ou capturas de jogo ao GitHub. Dados legítimos locais só em diretório privado fora do Git. Não baixe ROMs. Prove cada afirmação com código e comandos; diferencie teste sintético, compilação, gameplay e aprovação humana. Não use serviços pagos. Não instale dependências sem necessidade. Não habilite snapshot/rewind sem equivalência. Use apenas textos do Crono aprovados e âncoras provadas, sem inventar aprovação. Novas decisões criativas ficam em propostas para o produtor. Reutilize testes e sistemas existentes.

Cada lote deve terminar com commit local identificável, testes registrados em docs/opencode/RELATORIO.md, atualização de docs/opencode/STATUS.json e próximo lote. Sem processos infinitos ou automação de publicação por conta própria. Se bloqueado, registre causa, continue tarefa independente segura. O script de supervisão faz push somente da branch experimental após verificar alterações; nunca coloque arquivos privados nos commits. Não declare o agente ativo antes de uma execução real.
