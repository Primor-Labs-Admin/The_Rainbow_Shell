# TE-20 — relatório de entrega para revisão

Base exata: 37b44680336b839df13bfa814559a48fd45ca12f. Ramo chatgpt/te20-cinematicas.
Implementação preliminar: tocador Theora externo, validação do arquivo Ogg e manifesto, seleção de módulo, overlay, pular, volume, fallback, opção persistente desligada por padrão, exclusão de recuperação/original e uma tentativa por sessão. Python e Abalone aceitam ogv declarado e recusam ogv solto, caminho impróprio e symlink no pacote. Extensões ctme/ctix/rgba alinhadas no Python com as restrições de caminho do Abalone; a equivalência completa de validadores HD não foi homologada. Os quatro pacotes oficiais não foram alterados.

## Provas executadas neste ambiente

```
$ git ls-remote https://github.com/Primor-Labs-Admin/ctport.git refs/heads/claude/project-thread-ivcna6
fatal: unable to access 'https://github.com/Primor-Labs-Admin/ctport.git/': Could not resolve host: github.com
$ command -v godot
[sem saída]
$ command -v godot4
[sem saída]
```

A conexão autenticada com o GitHub permitiu ler o código e enviar commits ao ramo isolado, não clonar para o ambiente de compilação. Foram gerados dois vídeos com ffmpeg (testsrc + seno, 2 s, Theora/Vorbis); ffprobe retornou:

```
stream|codec_name=theora|width=256|height=224
stream|codec_name=vorbis
format|duration=2.000000
stream|codec_name=theora|width=1920|height=1080
stream|codec_name=vorbis
format|duration=2.000000
```

2 vídeos sintéticos verificados, **não** é prova de reprodução no Abalone. Os vídeos foram temporários e não foram enviados. A prova nova foi escrita, mas não executada; não há resultado numérico Godot desta entrega.

## Critérios de aceite

| Critério | Estado |
|---|---|
| 1 vídeo válido e ambiente idêntico do motor | Implementado parcialmente; prova de reprodução escrita; falta comparação do ambiente do motor falso e execução |
| 2 cinco comandos de pular, menos de 1s | Implementado; teste escrito, não executado |
| 3 desligado/ausente | Implementado; teste escrito, não executado |
| 4 inválido/truncado/caminho | Implementado; teste escrito, não executado; falta prova integral de lançamento do motor |
| 5 recuperação/original e uma tentativa | Implementado; falta prova de integração |
| 6 validação dos dois instaladores | Implementado; 9 controles Python e controles Godot escritos, não executados |
| 7 regressão 150/111 sem falhas | Bloqueado: Godot indisponível; não declarar aprovação |
| 8 sem dados comerciais, escopo | Alterações somente em arquivos textuais permitidos; git ls-files/diff local não executados |

Decisões técnicas: limite total mantido em 256 MiB, nomes ASCII estritos, 1080p máximo, 15 min máximo de reprodução e watchdog de 5 s. Mais de uma abertura ativa causa fallback em vez de escolher arbitrariamente. Não houve criação de vídeo artístico nem mudança de licença.

## Antes de integrar

Rodar a prova nova com Xvfb e sem DISPLAY, validar parsing GDScript, repetir suite 150/111, testes sintéticos do motor, saves e mods. Completar comparação de ambiente e teste com motor falso no launcher para critérios 1, 4 e 5. Conferir diff e arquivo rastreado; rodar regressão real 16/16 e auditoria de publicação apenas pelo Claude. Não juntar automaticamente. 
