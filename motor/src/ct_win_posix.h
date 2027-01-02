/* ct_win_posix.h -- The Rainbow Shell no Windows (MinGW-w64): as chamadas POSIX que o código das extensões usa para
 * arquivos (saves, sessão com o Abalone, mapas, estados), sobre a API Win32. Code written for this project.
 *
 * Incluído à força em todo arquivo do motor pela compilação MinGW (CMakeLists.txt: -include ct_win_posix.h). Define
 * CT_WIN_POSIX: os trechos "#if !defined(_WIN32) || defined(CT_WIN_POSIX)" compilam então no Windows também. No Linux
 * e no macOS este arquivo nunca entra e nada muda.
 *
 * O que muda de sentido no Windows (e por quê):
 *  - open() abre SEMPRE em modo binário (sem tradução de fim de linha) e com compartilhamento de leitura, escrita e
 *    exclusão: o Abalone (Godot) apaga e troca arquivos da sessão enquanto o motor lê, como no Linux;
 *  - O_NOFOLLOW recusa ponto de nova análise (link simbólico, junção) com ELOOP, como o Linux recusa o link;
 *  - rename() substitui o destino que já existe (MoveFileEx), como no POSIX; tenta de novo por alguns milissegundos
 *    quando o Abalone está lendo o destino;
 *  - lstat() diz S_IFLNK para ponto de nova análise e dá permissão só do dono (0700 pasta, 0600 arquivo): no Windows
 *    a proteção é a pasta do próprio usuário (%APPDATA%, %LOCALAPPDATA%), não bits de modo; o dono é sempre 0, igual
 *    a geteuid();
 *  - fsync() de pasta não existe no Windows: aceito sem fazer nada (o NTFS registra a troca de nome no diário);
 *  - flock() vira LockFileEx; kill(pid, 0) só pergunta se o processo existe.
 * Caminhos: UTF-8 com o manifesto do executável (activeCodePage UTF-8, Windows 10 1903+), "C:/..." como o Godot passa.
 */
#ifndef CT_WIN_POSIX_H
#define CT_WIN_POSIX_H
#if defined(_WIN32) && defined(__MINGW32__)
#define CT_WIN_POSIX 1
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <io.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <direct.h>
#include <process.h>
#include <signal.h>
#include "ct_path_abs.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Bandeiras POSIX que o CRT do Windows não tem: bits altos, fora dos _O_* do CRT; ct_win_open as interpreta e tira. */
#ifndef O_NOFOLLOW
#define O_NOFOLLOW  0x01000000
#endif
#ifndef O_CLOEXEC
#define O_CLOEXEC   0x02000000
#endif
#ifndef O_NONBLOCK
#define O_NONBLOCK  0x04000000
#endif
#ifndef O_DIRECTORY
#define O_DIRECTORY 0x08000000
#endif
/* Arquivo de passagem (o quadro e os avisos da sessão com o Abalone): FILE_ATTRIBUTE_TEMPORARY, o Windows o deixa no
 * cache de memória em vez de levar ao disco. Nunca em saves. */
#define O_CT_PASSAGEM 0x10000000
#ifndef S_IFLNK
#define S_IFLNK 0xA000
#endif
#ifndef S_ISLNK
#define S_ISLNK(m) (((m) & 0xF000) == S_IFLNK)
#endif
#ifndef ELOOP
#define ELOOP 114
#endif

int ct_win_open(const char* path, int flags, ...);
int ct_win_lstat(const char* path, struct stat* st);
int ct_win_rename(const char* from, const char* to);
extern double ct_win_espera_ms;   /* quanto as trocas de nome já esperaram outro programa largar o arquivo (painel de recursos) */
int ct_win_rename_passagem(const char* from, const char* to);   /* sem esperar o disco: só para O_CT_PASSAGEM */
int ct_win_fsync(int fd);
int ct_win_kill(long pid, int sig);
int ct_win_mkstemp(char* tmpl);
int ct_win_setenv(const char* name, const char* value, int overwrite);
int ct_win_unsetenv(const char* name);
long ct_win_readlink(const char* path, char* buf, size_t n);
int ct_win_symlink(const char* target, const char* link);
int ct_win_flock(int fd, int op);
/* Há um arquivo `nome` na pasta? 1 sim, 0 não, -1 não sei (pergunte do jeito comum). Uma listagem da pasta serve a todas as
 * perguntas dos `vale` ms seguintes (os avisos do Abalone são uma dúzia por quadro); o que este processo cria ou renomeia já conta na
 * pergunta seguinte. marca: a hora da última escrita, ou 0 se ela é recente demais para se confiar que não mude com a mesma hora. */
int ct_win_pasta_tem(const char* pasta, const char* nome, int vale, uint64_t* marca);
#define CT_PASTA_JA 4          /* avisos e botões: a lista deste quadro */
#define CT_PASTA_LOGO 100      /* preferências (tema, formato da janela): a do quadro anterior também serve */
/* O arquivo aberto em fd, com n bytes, como memória (o que se escreve nela é o que os outros leem do arquivo). NULL = não deu. */
void* ct_win_mapeia(int fd, int64_t n);
void ct_win_solta(void* memoria);

#define open(...)            ct_win_open(__VA_ARGS__)
#define lstat(p, s)          ct_win_lstat((p), (s))
#define rename(a, b)         ct_win_rename((a), (b))
#define fsync(fd)            ct_win_fsync(fd)
#define kill(pid, sig)       ct_win_kill((long)(pid), (sig))
#define mkstemp(t)           ct_win_mkstemp(t)
#define setenv(n, v, o)      ct_win_setenv((n), (v), (o))
#define unsetenv(n)          ct_win_unsetenv(n)
#define readlink(p, b, n)    ct_win_readlink((p), (b), (n))
#define symlink(t, l)        ct_win_symlink((t), (l))
#define geteuid()            0
#define getuid()             0
#ifndef SIGKILL
#define SIGKILL 9
#endif

#ifdef __cplusplus
}
#endif
#endif
#endif
