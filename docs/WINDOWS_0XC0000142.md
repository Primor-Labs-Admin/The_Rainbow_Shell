# Erro 0xC0000142 na preparação da ROM (Windows, 1.1.9)

**Relato (01/01/2027, comentário de um seguidor):** a preparação para no passo 9 e o Windows mostra o erro 0xC0000142.

**O que o código diz:** 0xC0000142 é "uma DLL não conseguiu iniciar": o programa nem chega a abrir. O passo 1 da barra é o
oráculo; os passos 2 a 9 são as 8 primeiras receitas, que não dependem de nenhuma outra. A 1.1.9 abria uma receita por
núcleo do processador, sem limite e sem nova tentativa: uma recusa do Windows derrubava a preparação inteira e deixava
uma janela de erro na tela.

**O que mudou:**
- `motor/tools/recipes.py`: no Windows, no máximo 4 receitas juntas (`jobs_padrao`). Um programa que não abre por falta
  passageira de recursos é tentado de novo assim que outro terminar; se está sozinho, até 6 vezes, com espera crescente
  (`insiste`).
- `motor/tools/gen/xlat_all.py`: o segundo ponto que abria um programa por núcleo; passa pelas mesmas duas regras.
- `motor/tools/setup.py`: os geradores também são tentados de novo no Windows, até 2 vezes.
- `tools/primeira_execucao.py`: a janela de erro do Windows não aparece mais durante a preparação; fica no registro.

**Contorno na 1.1.9, sem baixar nada:** no Prompt de Comando, dentro da pasta do jogo, `set PYTHON_CPU_COUNT=2` e depois
`JOGAR.exe`.

**Testado em 01/01/2027 (Wine 11, com a ROM do produtor, só nesta máquina):** um programa de teste recusa abrir, com o mesmo código,
quando há cópias demais. O kit publicado para com 0xC0000142. O corrigido vai até 111/111 com limite de 5 cópias (0 recusas) e
com limite de 2 (954 recusas), e os dados saem idênticos aos do Linux.

**O que não está provado:** a causa exata no computador de quem relatou. Nenhum teste foi feito num Windows de verdade;
se o erro continuar, peça o `%APPDATA%\the-rainbow-shell\extracao-falhou.log`.
