/* Validação da seleção externa. Sem acesso a arquivos ou estado do jogo. */
#ifndef CT_MOD_SELECTION_H
#define CT_MOD_SELECTION_H
#include <stddef.h>
#include <string.h>

static inline int CtModIdChar(unsigned char c) {
  return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
}
static inline int CtModOptionChar(unsigned char c) {
  return CtModIdChar(c) || (c >= 'A' && c <= 'Z') || c == '-';
}
/* A seleção é inteira ou nada; respeita os buffers do leitor (4096 bytes, 32 opções).
   Nomes de CTMD compostos têm um limite separado do sistema de arquivos. */
static inline int CtModSelectionValid(const char* s) {
  if (!s || !*s) return 1;
  if (strlen(s) > 4095) return 0;
  const char* ids[32]; size_t lens[32], count = 0;
  while (*s) {
    const char* id = s;
    while (CtModIdChar((unsigned char)*s)) ++s;
    size_t n = (size_t)(s - id);
    if (!n || n > 40 || *s != '=' || count == 32) return 0;
    for (size_t i = 0; i < count; ++i)
      if (n == lens[i] && !memcmp(id, ids[i], n)) return 0;
    ids[count] = id; lens[count++] = n;
    const char* opt = ++s;
    while (CtModOptionChar((unsigned char)*s)) ++s;
    n = (size_t)(s - opt);
    if (!n || n > 64) return 0;
    if (!*s) return 1;
    if (*s++ != ',' || !*s) return 0;
  }
  return 0;
}
#endif
