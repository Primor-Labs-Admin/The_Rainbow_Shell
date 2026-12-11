/* JOGAR — The Rainbow Shell (Capivara Elétrica).
 * Executável de duplo clique: abre iniciar.sh, que fica ao lado deste arquivo, com o bash do sistema.
 * Gerenciadores de arquivos executam binários ELF com dois cliques; scripts muitas vezes abrem no editor.
 * Compilar: cc -O2 -s -o JOGAR tools/te_jogar.c */
#define _GNU_SOURCE
#include <errno.h>
#include <libgen.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char** argv) {
  char exe[PATH_MAX];
  ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
  if (n <= 0) { perror("JOGAR: /proc/self/exe"); return 127; }
  exe[n] = 0;
  if (chdir(dirname(exe)) != 0) { perror("JOGAR: pasta do pacote"); return 127; }
  char* args[64] = {"bash", "./iniciar.sh"};
  int k = 2;
  for (int i = 1; i < argc && k < 63; i++) args[k++] = argv[i];
  args[k] = NULL;
  execv("/bin/bash", args);
  execvp("bash", args);
  fprintf(stderr, "JOGAR: bash não encontrado (%s)\n", strerror(errno));
  return 127;
}
