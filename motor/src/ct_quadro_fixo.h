#ifndef CT_QUADRO_FIXO_H
#define CT_QUADRO_FIXO_H
/* A imagem do jogo para o Abalone num arquivo só, aberto a partida inteira (TRS_FRAME_FIXO=1). Criar e renomear um arquivo por
 * imagem custa caro no Windows; escrever por cima de um que já está aberto fica no cache de memória. docs/IMAGEM_FIXA.md.
 *
 *   quadros<G>, G = 0, 1, 2...: uma geração por tamanho. Quando a imagem cresce, abre-se a seguinte e a velha aponta para ela.
 *   0     "TAF3" | seq | G seguinte + 1 (0 = é esta) | bytes de cada lugar      (16 bytes: o que há de mais novo)
 *   4096  4 lugares; a imagem seq mora no lugar seq % 4: 32 bytes de cabeçalho (TAF2, com o seq) e os pixels
 *
 * Os dados da interface (TUI1, ct_ui.h) vão do mesmo jeito em textos<G>; o cabeçalho deles é "TUF1" | seq | bytes.
 *
 * Um leitor nunca fica com uma imagem misturada: antes de tocar num lugar o motor apaga o cabeçalho dele, e só o põe de volta depois
 * do último pixel. Quem lê confere o cabeçalho antes e DEPOIS dos pixels; se mudou, a imagem não vale. */
#include "ct_abalone_embed.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
#ifndef O_BINARY
#define O_BINARY 0
#endif
#define CT_QUADRO_INICIO 4096
#define CT_QUADRO_LUGARES 4
#define CT_QUADRO_GERACOES 16
typedef struct { int fd, geracao, desistiu; size_t lugar; const char* nome; uint8_t* mem; } CtQuadroFixo;   /* comece com { -1, 0, 0, 0, NULL, NULL } */
/* No Windows o arquivo é também memória do motor (q->mem): escrever nele é copiar para ela, sem chamar o sistema. Quem lê o arquivo
 * vê a mesma memória. Sem ela (não deu, ou TRS_FRAME_MAPA=0), a escrita comum. */
static inline int CtQuadroEscreve(CtQuadroFixo* q, int64_t onde, const void* p, size_t n) {
  const uint8_t* b = (const uint8_t*)p; const int fd = q->fd;
  if (q->mem) { __sync_synchronize(); memcpy(q->mem + onde, p, n); __sync_synchronize(); return 1; }   /* (a ordem das escritas é a proteção de quem lê) */
#ifdef _WIN32
  if (_lseeki64(fd, onde, SEEK_SET) != onde) return 0;
  while (n) { const int k = _write(fd, b, n > 1u << 30 ? 1u << 30 : (unsigned)n); if (k <= 0) return 0; b += k; n -= (size_t)k; }
#else
  while (n) { const ssize_t k = pwrite(fd, b, n, (off_t)onde); if (k < 0 && errno == EINTR) continue; if (k <= 0) return 0; b += k; onde += k; n -= (size_t)k; }
#endif
  return 1;
}
static inline void CtQuadroTopo(uint8_t t[16], uint32_t seq, uint32_t seguinte, uint32_t lugar) { memcpy(t, "TAF3", 4); CtEmbedLe32(t + 4, seq); CtEmbedLe32(t + 8, seguinte); CtEmbedLe32(t + 12, lugar); }
static inline void CtQuadroFecha(CtQuadroFixo* q) {
#ifdef CT_WIN_POSIX
  ct_win_solta(q->mem);
#endif
  q->mem = NULL; if (q->fd >= 0) close(q->fd);
  q->fd = -1;
}
/* Um arquivo novo em que caibam imagens de n bytes, com folga. */
static inline int CtQuadroAbre(CtQuadroFixo* q, size_t n) {
  char nome[24], p[4096]; const int g = q->fd < 0 ? 0 : q->geracao + 1; uint8_t t[16]; const size_t lugar = (32 + n + 65535) & ~(size_t)65535;
  if (g >= CT_QUADRO_GERACOES || lugar > 0x7fffffffu) return 0;
  snprintf(nome, sizeof nome, "%s%d", q->nome ? q->nome : "quadros", g); if (!CtEmbedPath(nome, p)) return 0;
  const int fd = open(p, O_RDWR | O_CREAT | O_EXCL | O_NOFOLLOW | O_BINARY | CT_EMBED_ABRE, 0600); if (fd < 0) return 0;
  CtQuadroFixo novo = { fd, g, 0, lugar, q->nome, NULL };
#ifdef CT_WIN_POSIX
  { const char* v = getenv("TRS_FRAME_MAPA"); if (!v || strcmp(v, "0")) novo.mem = (uint8_t*)ct_win_mapeia(fd, CT_QUADRO_INICIO + (int64_t)CT_QUADRO_LUGARES * (int64_t)lugar); }
#endif
  CtQuadroTopo(t, 0, 0, (uint32_t)lugar);
  if (!CtQuadroEscreve(&novo, 0, t, 16)) { CtQuadroFecha(&novo); unlink(p); return 0; }
  if (q->fd >= 0) { CtQuadroTopo(t, 0, (uint32_t)g + 1, (uint32_t)q->lugar); CtQuadroEscreve(q, 0, t, 16); CtQuadroFecha(q); }
  *q = novo; return 1;
}
/* Publica uma imagem. 0 = não deu: daqui em diante use o caminho antigo (q->desistiu). */
static inline int CtQuadroPoe(CtQuadroFixo* q, const uint8_t cabecalho[32], const void* pixels, size_t n) {
  static const uint8_t nada[32]; uint8_t t[16]; const uint32_t seq = CtEmbedU32(cabecalho + 4);
  if (q->desistiu) return 0;
  if ((q->fd < 0 || 32 + n > q->lugar) && !CtQuadroAbre(q, n)) goto fim;
  { const int64_t onde = CT_QUADRO_INICIO + (int64_t)(seq % CT_QUADRO_LUGARES) * (int64_t)q->lugar;
    CtQuadroTopo(t, seq, 0, (uint32_t)q->lugar);
    if (CtQuadroEscreve(q, onde, nada, 32) && CtQuadroEscreve(q, onde + 32, pixels, n) && CtQuadroEscreve(q, onde, cabecalho, 32) &&
        CtQuadroEscreve(q, 0, t, 16)) return 1; }
fim:
  CtQuadroFecha(q); q->desistiu = 1; return 0;
}
#endif
#endif
