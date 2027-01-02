/* A conversa com o launcher (src/ct_abalone_embed.h) com um temporário que sobrou: a gravação seguinte tem de passar.
 *   cc -std=gnu11 -I motor/src motor/tests/ct_embed_tmp_test.c -o t && ./t PASTA_VAZIA_0700 */
#include "ct_abalone_embed.h"
static int falhas, feitos;
#define OK(c) do { feitos++; if (!(c)) { falhas++; printf("FALHOU linha %d: %s\n", __LINE__, #c); } } while (0)
static int le(const char* nome, char* out, int max) { char p[4096]; if (!CtEmbedPath(nome, p)) return -1; FILE* f = fopen(p, "rb"); if (!f) return -1; const int n = (int)fread(out, 1, (size_t)max, f); fclose(f); return n; }
static int existe(const char* nome) { char p[4096]; struct stat st; return CtEmbedPath(nome, p) && !lstat(p, &st); }
int main(int argc, char** argv) {
  char b[64], p[4096];
  if (argc != 2) return 2;
#ifdef _WIN32
  _putenv_s("TRS_SESSION_DIR", argv[1]);
#else
  setenv("TRS_SESSION_DIR", argv[1], 1);
#endif
  OK(CtEmbedWrite("frame", "frame.tmp", "um", 2, NULL, 0) && le("frame", b, 64) == 2 && !existe("frame.tmp"));
  /* sobrou um temporário de uma troca que falhou */
  OK(CtEmbedPath("frame.tmp", p)); FILE* f = fopen(p, "wb"); OK(f != NULL); if (f) { fputs("velho", f); fclose(f); }
  OK(CtEmbedWrite("frame", "frame.tmp", "do", 2, "is!", 3));
  OK(le("frame", b, 64) == 5 && !memcmp(b, "dois!", 5) && !existe("frame.tmp"));
  for (int i = 0; i < 50; i++) if (!CtEmbedWrite("frame", "frame.tmp", "x", 1, NULL, 0)) { falhas++; break; }
  /* uma PASTA com o nome do temporário não é coisa nossa: não apaga, só recusa */
#ifdef _WIN32
  _mkdir(p);
#else
  mkdir(p, 0700);
#endif
  OK(!CtEmbedWrite("frame", "frame.tmp", "y", 1, NULL, 0) && existe("frame.tmp") && le("frame", b, 64) == 1 && b[0] == 'x');
  rmdir(p); OK(CtEmbedTake("frame") && !CtEmbedTake("frame"));
  printf("temporario preso: %d conferencias, %d falhas\n", feitos, falhas);
  return falhas != 0;
}
