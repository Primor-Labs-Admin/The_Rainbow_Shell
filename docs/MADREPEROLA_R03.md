# Madrepérola R03 — launcher e menu principal (15/12/2026)

Base R02: 38c9f8f7004db4eb5a0dca110c81c18d7a560223; código caa1c40b, CI 49525847058 success. Branch design/madreperola-r03, distribuição pública 1.0.8. Main, Jerky e ctport não alterados. Nenhuma ROM, save ou dado comercial incluído.

## Mudanças
- Configurações > Vídeo > Tema do launcher: Abalone (padrão) / Madrepérola. Um controle, disponível nos dois modos de jogo. Preferência em interface-tema.json na pasta local de dados, gravação atômica existente, validação de tamanho, versão e valor, fallback Abalone; erro de gravação não troca tema. Independente de .choices.json, saves e mods. Mudança imediata, sem reconstruir o menu ou alterar comando. Bloqueada durante conversão/preparação.
- Integração em menu.gd real: reutiliza DS R02 (paleta, fonte de título, ícones gerados, moldura), gradiente escuro estático, astrolábio procedural, realce dourado. Mantém controles e geometria atuais. Estilos e materiais originais guardados/restaurados; nenhuma mudança nas funções estáticas chamadas por outras interfaces. Redução de efeitos e escala existentes preservadas. PT/EN para seletor.
- Escopo R03: launcher e configurações; TUI1, HUD, modais específicos e diálogos internos não recebem Madrepérola nesta fase. Não mudar modo de jogo para trocar visual. A fonte ainda depende do sistema.
- Teste real do launcher, sem ROM, perfil isolado: seletor/navegação, troca/reversão, persistência em host novo, estados dos dois modos, tradução, preservação de mod choices, fallback inválido; oito comparativos lado a lado (Abalone esquerda, Madrepérola direita), menu principal e configurações em quatro resoluções, teste de retorno pixel a pixel com efeitos reduzidos. CI também repete R02 e regressões de launcher existentes. Consultar resultado pelo SHA, não presumir aprovação. Sem gameplay, Windows ou release.

Próximo R04: portar tema para menus internos TUI1 usando a mesma preferência, separar estilos da lógica, respeitar brilho, escala, opacidade e idioma; testar fixtures sintéticas e preservar Abalone. R05 combate/HUD; R06 diálogos/exploração; R07 acabamento; R08 homologação/distribuição.

## Evidência R03 recuperada na R04
CI 49531397262 success, código 8ecf6a30, R03 57/57, R02 38/38, idioma 24/24, música/launcher 21/21, game mode sem falhas. Oito comparativos: artefato 16871739969 (https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/actions/runs/49531397262/artifacts/16871739969). Reversão pixel a pixel com efeitos reduzidos no mesmo binário. Avisos VSync indisponível e ObjectDB instances leaked at exit; causa não isolada. Sem gameplay, Windows ou inspeção visual humana. Registro recuperado na descendente R04, R03 original preservada.
