// ct_texto_jogo_test.c -- DEV09 frente T: prova do carregador TRSTXT/1 (texto_jogo.c) e da troca na publicação TUI1
// (ct_ui.c). Roda com os dados do PRÓPRIO jogador (ct_assets.dat, só leitura) e a lista local de originais que
// tools/te_textos_ptbr.py cobertura grava FORA do repositório: este arquivo não tem nenhum texto do jogo.
//   ct_texto_jogo_test ASSETS TABELA ORIGINAIS SESSAO
// Sai 0 quando tudo confere. Compilado e rodado por tests/texto_jogo_prova.sh.
#include "texto_jogo.h"
#include "ct_ui.h"
#include "assets.h"
#include "datapack.h"
#include "romview.h"
#include "tables/menu_romdata.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static int g_falhas;
#define CONFERE(cond, ...) do { if (!(cond)) { g_falhas++; printf("FALHA %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static int igual(const char* a, const char* b) { return (!a && !b) || (a && b && !strcmp(a, b)); }

typedef struct { int cat, id; char orig[600]; char chave[600]; } Orig;
static Orig g_o[4096]; static int g_no;
static const char* kNome[CT_TXT_N] = { "ITEM", "TECNICA", "INIMIGO", "DESC_ITEM", "DESC_TECNICA", "CAPITULO", "ERA",
                                       "LUGAR", "ROTULO", "BATALHA", "PERSONAGEM", "SISTEMA" };
static void desescapa(char* s) {
  char* w = s;
  for (char* r = s; *r; r++) { if (*r == '\\' && r[1]) { r++; *w++ = *r == 'n' ? '\n' : *r == 't' ? '\t' : *r; } else *w++ = *r; }
  *w = 0;
}
static void chave(const char* s, char* out) {      // a normalização do texto_jogo.c (aspas, espaços, pontas)
  int w = 0, esp = 0;
  for (const unsigned char* p = (const unsigned char*)s; *p;) {
    char o = 0; int adv = 1;
    if (p[0] == 0xE2 && p[1] == 0x80 && p[2] >= 0x9C && p[2] <= 0x9E) { o = '"'; adv = 3; }
    else if (p[0] == 0xE2 && p[1] == 0x80 && (p[2] == 0x98 || p[2] == 0x99)) { o = '\''; adv = 3; }
    if (!o && (*p == ' ' || *p == '\n' || *p == '\t')) { esp = 1; p++; continue; }
    if (esp && w) out[w++] = ' ';
    esp = 0;
    out[w++] = o ? o : (char)*p; p += adv;
  }
  out[w] = 0;
}
static int pontos(const char* s) { int n = 0; for (; *s; s++) if (((unsigned char)*s & 0xC0) != 0x80) n++; return n; }
static int letra(const char* s) { for (const unsigned char* p = (const unsigned char*)s; *p; p++) if ((*p|32) >= 'a' && (*p|32) <= 'z') return 1; else if (*p == 0xC3) return 1; return 0; }
static const Orig* achaOrig(int cat, int id) { for (int i = 0; i < g_no; i++) if (g_o[i].cat == cat && g_o[i].id == id) return &g_o[i]; return NULL; }

// registros TUI1 publicados
typedef struct { int type, size, x, y; char text[700]; } RecL;
static RecL g_r[2048]; static int g_nr, g_brilhoLido;
static int lerUi(const char* sess) {
  char p[4096]; snprintf(p, sizeof p, "%s/ui", sess);
  FILE* f = fopen(p, "rb"); if (!f) return -1;
  static unsigned char b[1 << 20]; size_t n = fread(b, 1, sizeof b, f); fclose(f); remove(p);
  if (n < 24 || memcmp(b, "TUI1", 4)) return -1;
  int nrec = b[14] | b[15] << 8; size_t q = 24; g_nr = 0; g_brilhoLido = b[16];
  for (int i = 0; i < nrec && q + 20 <= n && g_nr < 2048; i++) {
    RecL* r = &g_r[g_nr++]; const unsigned char* e = b + q;
    r->type = e[0]; r->size = e[1]; r->x = (short)(e[4] | e[5] << 8); r->y = (short)(e[6] | e[7] << 8);
    int len = e[16] | e[17] << 8; if (len > 699) len = 699;
    memcpy(r->text, e + 20, (size_t)len); r->text[len] = 0; q += 20 + (size_t)(e[16] | e[17] << 8);
  }
  return g_nr;
}
static const RecL* textoEm(int x, int y) { for (int i = 0; i < g_nr; i++) if (g_r[i].type == 2 && g_r[i].x == x && g_r[i].y == y) return &g_r[i]; return NULL; }

int main(int argc, char** argv) {
  if (argc < 5) { fprintf(stderr, "uso: %s ASSETS TABELA ORIGINAIS SESSAO\n", argv[0]); return 2; }
  const char* assets = argv[1]; const char* tabela = argv[2]; const char* origs = argv[3]; const char* sess = argv[4];
  char tmp[4096];

  // ---- A. carregador
  printf("== A. carregador TRSTXT/1\n");
  CONFERE(CtTextoJogoCarregarArquivo(NULL) == 0, "sem arquivo deveria dar 0");
  CONFERE(!CtTextoJogoAtivo() && !CtTextoJogo(CT_TXT_ITEM, 1) && !CtTextoJogoTrocar("abc def"), "sem tabela deveria responder NULL");
  CONFERE(!strcmp(CtTextoSistema("menu.qualquer", "FB"), "FB"), "sem tabela, SISTEMA deveria dar o fallback");
  snprintf(tmp, sizeof tmp, "%s/nao_existe.txt", sess);
  CONFERE(CtTextoJogoCarregarArquivo(tmp) == -1 && !CtTextoJogoAtivo(), "arquivo ausente deveria dar -1, sem travar");
  printf("arquivo ausente: -1, ativo=%d, ITEM=%d\n", CtTextoJogoAtivo(), CtTextoJogoContagem(CT_TXT_ITEM));
  snprintf(tmp, sizeof tmp, "%s/ruim.txt", sess);
  { FILE* f = fopen(tmp, "wb"); fputs("NAO E TRSTXT\nITEM\t1\tEspada\n", f); fclose(f); }
  CONFERE(CtTextoJogoCarregarArquivo(tmp) == -1 && !CtTextoJogoAtivo(), "cabeçalho errado deveria dar -1");
  { FILE* f = fopen(tmp, "wb");
    fputs("TRSTXT/1\n# comentário\nITEM\t1\tEspada\r\nITEM\t999\tX\nFOO\t1\tX\nITEM\tx\tX\nSISTEMA\tmenu.teste\tTeste\\nLinha\n"
          "SISTEMA\tMenu\tX\nITEM\t2\t=\nITEM\t1\tDup\nTECNICA\t3\t\xC3\x28ruim\nBATALHA\t0x10\tHexa\n", f); fclose(f); }
  int n = CtTextoJogoCarregarArquivo(tmp);
  CONFERE(n == 4, "sintético: esperava 4 entradas boas, veio %d", n);
  CONFERE(igual(CtTextoJogo(CT_TXT_ITEM, 1), "Espada") && !CtTextoJogo(CT_TXT_ITEM, 2) && CtTextoJogoContagem(CT_TXT_ITEM) == 2,
          "sintético: ITEM 1/2 errados");
  CONFERE(igual(CtTextoJogo(CT_TXT_BATALHA, 16), "Hexa"), "sintético: id hexadecimal");
  CONFERE(!strcmp(CtTextoSistema("menu.teste", "FB"), "Teste\nLinha") && !strcmp(CtTextoSistema("menu.nada", "FB"), "FB"),
          "sintético: SISTEMA");
  CONFERE(!CtTextoJogo(CT_TXT_TECNICA, 3), "sintético: UTF-8 inválido deveria ser recusado");
  printf("sintético: %d entradas boas de 12 linhas (recusou id fora, categoria, id não número, chave, dup, UTF-8)\n", n);
  n = CtTextoJogoCarregarArquivo(tabela);
  CONFERE(n > 0, "tabela real não carregou");
  printf("tabela real: %d entradas\n", n);
  for (int c = 0; c < CT_TXT_N; c++) {
    printf("  %-13s %5d\n", kNome[c], CtTextoJogoContagem(c));
    if (c != CT_TXT_SISTEMA) CONFERE(CtTextoJogoContagem(c) > 0, "categoria %s vazia", kNome[c]);
  }

  // ---- B. o mapa inglês -> PT a partir dos dados do jogador
  printf("== B. mapa a partir dos dados do jogador (em memória)\n");
  char err[512];
  if (!CtDataPackLoad(assets, err, sizeof err)) { printf("FALHA: tabelas: %s\n", err); return 1; }
  static CtAssets as;
  if (!CtAssetsOpen(&as, assets)) { printf("FALHA: ct_assets.dat não abre\n"); return 1; }
  CtRomViewUse(&as);
  int nm = CtTextoJogoMapa();
  CONFERE(nm > 0, "mapa vazio");
  printf("mapa: %d chaves e moldes\n", nm);
  { FILE* f = fopen(origs, "rb"); if (!f) { printf("FALHA: sem %s\n", origs); return 1; }
    char ln[2048];
    while (fgets(ln, sizeof ln, f) && g_no < 4096) {
      if (ln[0] == '#') continue;
      ln[strcspn(ln, "\n")] = 0;
      char* t1 = strchr(ln, '\t'); char* t2 = t1 ? strchr(t1 + 1, '\t') : NULL; if (!t2) continue;
      *t1 = *t2 = 0; int cat = -1;
      for (int c = 0; c < CT_TXT_N; c++) if (!strcmp(ln, kNome[c])) cat = c;
      if (cat < 0) continue;
      Orig* o = &g_o[g_no++]; o->cat = cat; o->id = atoi(t1 + 1);
      snprintf(o->orig, sizeof o->orig, "%s", t2 + 1); desescapa(o->orig); chave(o->orig, o->chave);
    }
    fclose(f); }
  printf("originais visíveis (lista local): %d\n", g_no);
  int ok[CT_TXT_N] = {0}, tot[CT_TXT_N] = {0}, curta = 0, colid = 0, moldes = 0, moldesOk = 0, semHint = 0;
  for (int i = 0; i < g_no; i++) {
    const Orig* o = &g_o[i];
    const char* esp = CtTextoJogo(o->cat, o->id);
    tot[o->cat]++;
    if (strstr(o->orig, "{*}")) {                         // molde: põe partes que não existem no jogo e confere
      moldes++;
      static const char* am[4] = { "Qx1", "47", "Wv3", "Zk9" };
      char amostra[1200] = "", espT[1200] = ""; int k = 0;
      for (const char* p = o->orig; *p;) { if (!strncmp(p, "{*}", 3)) { strcat(amostra, am[k++ & 3]); p += 3; } else { size_t l = strlen(amostra); amostra[l] = *p; amostra[l + 1] = 0; p++; } }
      const char* pt = esp ? esp : o->orig;
      for (const char* p = pt; *p;) { if (p[0] == '{' && p[1] >= '1' && p[1] <= '4' && p[2] == '}') { strcat(espT, am[p[1] - '1']); p += 3; } else { size_t l = strlen(espT); espT[l] = *p; espT[l + 1] = 0; p++; } }
      const char* r = CtTextoJogoTrocarCat(amostra, o->cat);
      if (esp && r && !strcmp(r, espT)) { moldesOk++; ok[o->cat]++; }
      else CONFERE(!esp, "molde %s %d: veio %s", kNome[o->cat], o->id, r ? r : "(nada)");
      continue;
    }
    if (pontos(o->chave) < 2 || !letra(o->chave)) { curta++; ok[o->cat]++; CONFERE(!CtTextoJogoTrocar(o->orig), "chave curta trocada"); continue; }
    const char* r = CtTextoJogoTrocarCat(o->orig, o->cat);
    if (igual(r, esp)) { ok[o->cat]++; }
    else {                                                // colisão dentro da categoria: o PT de outro id com o mesmo original
      int achou = 0;
      for (int j = 0; j < g_no; j++) if (j != i && g_o[j].cat == o->cat && !strcmp(g_o[j].chave, o->chave) && igual(r, CtTextoJogo(g_o[j].cat, g_o[j].id))) achou = 1;
      if (achou) { colid++; ok[o->cat]++; printf("  colisão na categoria %s %d (fica o PT do outro id)\n", kNome[o->cat], o->id); }
      else CONFERE(0, "%s %d: esperava %s, veio %s", kNome[o->cat], o->id, esp ? esp : "(original)", r ? r : "(original)");
    }
    if (!igual(CtTextoJogoTrocar(o->orig), r)) semHint++;
    if (strchr(o->orig, '\n')) {                           // linha a linha
      char l[600]; snprintf(l, sizeof l, "%s", o->orig); char* e = strchr(l, '\n'); *e = 0;
      const char* r1 = CtTextoJogoTrocarCat(l, o->cat);
      CONFERE(r1 && esp && !strncmp(r1, esp, strlen(r1)), "%s %d: 1ª linha não trocou", kNome[o->cat], o->id);
    }
  }
  int okT = 0, totT = 0;
  for (int c = 0; c < CT_TXT_N; c++) if (tot[c]) { printf("  %-13s %4d/%4d trocados certos\n", kNome[c], ok[c], tot[c]); okT += ok[c]; totT += tot[c]; }
  printf("TOTAL %d/%d (moldes %d/%d; chaves de 1 letra ou sem letra, mantidas: %d; colisões na mesma categoria: %d; "
         "sem a dica de categoria, outra categoria ganhou: %d)\n", okT, totT, moldesOk, moldes, curta, colid, semHint);
  CONFERE(okT == totT, "nem todo original trocou certo");

  // ---- C. publicação TUI1 (ct_ui.c)
  printf("== C. publicação TUI1\n");
  setenv("TRS_UI_ABALONE", "1", 1); setenv("TRS_EMBEDDED", "1", 1); setenv("TRS_SESSION_DIR", sess, 1);
  CONFERE(CtUiOn(), "modo TUI não ligou");
  int itens[3], ni = 0;
  for (int i = 0; i < g_no && ni < 3; i++) {
    const Orig* o = &g_o[i];
    if (o->cat != CT_TXT_ITEM || !CtTextoJogo(CT_TXT_ITEM, o->id) || pontos(o->chave) < 4 || o->id < 2) continue;
    int dup = 0; for (int j = 0; j < g_no; j++) if (j != i && !strcmp(g_o[j].chave, o->chave)) dup = 1;
    if (!dup) itens[ni++] = i;
  }
  CONFERE(ni == 3, "poucos itens para o teste");
  CtUiFrameBegin();
  for (int k = 0; k < ni; k++) {                          // nome + 6 espaços + ":12" numa linha só
    char linha[700]; snprintf(linha, sizeof linha, "%s      :1%d", g_o[itens[k]].chave, k);
    CtUiText(16, 24 + 16 * k, 0, CT_UI_S_MENU, 0, CT_UI_A_LEFT, linha);
  }
  int idCodes = g_o[itens[0]].id;                         // o registro de 11 bytes do jogo (ícone + nome)
  CtUiTextMenuCodes(16, 96, 0, CT_UI_S_MENU, 0, CT_UI_A_LEFT, ctRomCC + idCodes * 11, 11);
  const Orig* tec = NULL;                                 // uma técnica letra por letra (glifos)
  for (int i = 0; i < g_no && !tec; i++) {
    if (g_o[i].cat != CT_TXT_TECNICA || !CtTextoJogo(CT_TXT_TECNICA, g_o[i].id) || pontos(g_o[i].chave) < 4) continue;
    int dup = 0; for (int j = 0; j < g_no; j++) if (j != i && !strcmp(g_o[j].chave, g_o[i].chave)) dup = 1;
    if (!dup) tec = &g_o[i];
  }
  CONFERE(tec != NULL, "nenhuma técnica para o teste");
  if (!tec) return 1;
  long tb = 0x0C15C4 - (long)CTROMCC_BASE + (long)tec->id * 11;
  for (int k = 0; k < 11; k++) CtUiGlyph(16 + 8 * k, 112, ctRomCC[tb + k], 0);   // (um ícone vira registro à parte)
  const Orig* curaI = achaOrig(CT_TXT_ITEM, 198); const Orig* curaT = achaOrig(CT_TXT_TECNICA, 36);   // mesma palavra
  CONFERE(curaI && curaT && !strcmp(curaI->chave, curaT->chave), "a colisão item 198 / técnica 36 sumiu dos dados");
  CtUiText(16, 128, 0, CT_UI_S_MENU, 0, CT_UI_A_LEFT, curaT->chave);
  CtUiPreferir(CT_TXT_TECNICA);
  CtUiText(16, 144, 0, CT_UI_S_MENU, 0, CT_UI_A_LEFT, curaT->chave);
  CtUiPreferir(-1);
  const Orig* msg = achaOrig(CT_TXT_BATALHA, 256);         // mensagem com número
  char m1[700] = ""; for (const char* p = msg->orig; *p;) { if (!strncmp(p, "{*}", 3)) { strcat(m1, "25"); p += 3; } else { size_t l = strlen(m1); m1[l] = *p; m1[l + 1] = 0; p++; } }
  CtUiText(8, 160, 0, CT_UI_S_DIALOGUE, 0, CT_UI_A_LEFT, m1);
  const Orig* ajuda = achaOrig(CT_TXT_ROTULO, 1130);        // ajuda de duas linhas, linha a linha
  char a1[600], a2[600]; snprintf(a1, sizeof a1, "%s", ajuda->orig); char* nl = strchr(a1, '\n'); *nl = 0; snprintf(a2, sizeof a2, "%s", nl + 1);
  CtUiText(8, 176, 0, CT_UI_S_DIALOGUE, 0, CT_UI_A_LEFT, a1);
  CtUiText(8, 188, 0, CT_UI_S_DIALOGUE, 0, CT_UI_A_LEFT, a2);
  CtUiText(8, 200, 0, CT_UI_S_MENU, 0, CT_UI_A_LEFT, "Zzqx Wqv");
  const Orig* salvar = achaOrig(CT_TXT_ROTULO, 354);       // um rótulo que o jogo espaça por dentro ("Save   #")
  char sv[700] = "";
  if (salvar) for (const char* p = salvar->orig; *p; p++) { size_t l = strlen(sv); if (*p == ' ') { strcat(sv, "   "); } else { sv[l] = *p; sv[l + 1] = 0; } }
  CONFERE(salvar && strstr(sv, "  "), "rótulo 354 sem espaço interno nos dados");
  CtUiText(8, 212, 0, CT_UI_S_MENU, 0, CT_UI_A_LEFT, sv);
  char pa[300] = "", pb[300] = "";                           // o mesmo rótulo em duas chamadas, uma célula vazia entre
  if (salvar) { const char* e = strchr(salvar->orig, ' '); if (e) { snprintf(pa, sizeof pa, "%.*s", (int)(e - salvar->orig), salvar->orig); snprintf(pb, sizeof pb, "%s", e + 1); } }
  CONFERE(pa[0] && pb[0], "rótulo 354 não se parte em dois");
  CtUiText(8, 224, (int)strlen(pa), CT_UI_S_MENU, 0, CT_UI_A_LEFT, pa);
  CtUiText(8 + 8 * ((int)strlen(pa) + 1), 224, (int)strlen(pb), CT_UI_S_MENU, 0, CT_UI_A_LEFT, pb);
  CtUiText(8, 236, 4, CT_UI_S_MENU, 0, CT_UI_A_LEFT, "Zzqx");          // duas palavras desconhecidas lado a lado
  CtUiText(48, 236, 3, CT_UI_S_MENU, 0, CT_UI_A_LEFT, "Wqv");
  CtUiSetBrilho(4);                                            // a tela esmaecendo (fuga/derrota): brilho 4 de 15
  CONFERE(CtUiWrite(7) == 1, "CtUiWrite falhou");
  CONFERE(lerUi(sess) > 0, "ui não lido");
  CONFERE(g_brilhoLido == 5, "brilho 4 deveria ir no byte 16 como 5 (veio %d)", g_brilhoLido);
  for (int k = 0; k < ni; k++) {
    const Orig* o = &g_o[itens[k]];
    const RecL* a = textoEm(16, 24 + 16 * k); const RecL* b = textoEm(16 + 8 * (pontos(o->chave) + 6), 24 + 16 * k);
    char c[8]; snprintf(c, sizeof c, ":1%d", k);
    CONFERE(a && !strcmp(a->text, CtTextoJogo(CT_TXT_ITEM, o->id)), "item %d não virou PT na publicação", o->id);
    CONFERE(b && !strcmp(b->text, c), "a contagem do item %d não ficou separada na sua coluna", o->id);
    if (a && b) printf("item %d: \"%s\" em x=%d e \"%s\" em x=%d (separados, PT)\n", o->id, a->text, a->x, b->text, b->x);
  }
  { const RecL* r = textoEm(24, 96); CONFERE(r && !strcmp(r->text, CtTextoJogo(CT_TXT_ITEM, idCodes)), "códigos do menu (ícone + nome) não viraram PT");
    if (r) printf("códigos do menu, item %d: \"%s\" em x=%d (ícone na célula 0)\n", idCodes, r->text, r->x); }
  { const RecL* r = NULL; for (int i = 0; i < g_nr && !r; i++) if (g_r[i].type == 2 && g_r[i].y == 112) r = &g_r[i]; CONFERE(r && !strcmp(r->text, CtTextoJogo(CT_TXT_TECNICA, tec->id)), "glifos da técnica não viraram PT");
    if (r) printf("glifos, técnica %d: \"%s\"\n", tec->id, r->text); }
  { const RecL* a = textoEm(16, 128); const RecL* b = textoEm(16, 144);
    CONFERE(a && !strcmp(a->text, CtTextoJogo(CT_TXT_ITEM, 198)), "colisão sem dica deveria dar o item");
    CONFERE(b && !strcmp(b->text, CtTextoJogo(CT_TXT_TECNICA, 36)), "colisão com dica TECNICA deveria dar a técnica");
    if (a && b) printf("colisão item 198 / técnica 36: sem dica \"%s\", com CtUiPreferir(TECNICA) \"%s\"\n", a->text, b->text); }
  { const RecL* r = textoEm(8, 160); char e[700] = ""; const char* pt = CtTextoJogo(CT_TXT_BATALHA, 256);
    for (const char* p = pt; *p;) { if (!strncmp(p, "{1}", 3)) { strcat(e, "25"); p += 3; } else { size_t l = strlen(e); e[l] = *p; e[l + 1] = 0; p++; } }
    CONFERE(r && !strcmp(r->text, e), "mensagem com número não virou PT");
    if (r) printf("molde BATALHA 256: \"%s\"\n", r->text); }
  { const RecL* r1 = textoEm(8, 176); const RecL* r2 = textoEm(8, 188);
    const char* pt = CtTextoJogo(CT_TXT_ROTULO, 1130); const char* q = strchr(pt, '\n');
    CONFERE(r1 && r2 && q && !strncmp(r1->text, pt, (size_t)(q - pt)) && !strcmp(r2->text, q + 1), "ajuda linha a linha");
    if (r1 && r2) printf("ajuda 1130 linha a linha: \"%s\" / \"%s\"\n", r1->text, r2->text); }
  { const RecL* r = textoEm(8, 200); CONFERE(r && !strcmp(r->text, "Zzqx Wqv"), "texto desconhecido deveria sair igual"); }
  { const RecL* r = textoEm(8, 212); const char* pt = CtTextoJogo(CT_TXT_ROTULO, 354);
    CONFERE(r && pt && !strcmp(r->text, pt), "rótulo espaçado (354) deveria virar PT inteiro");
    if (r) printf("rótulo 354 espaçado pelo jogo: um registro \"%s\"\n", r->text); }
  { const RecL* r = textoEm(8, 224); const char* pt = CtTextoJogo(CT_TXT_ROTULO, 354); int resto = 0;
    for (int i = 0; i < g_nr; i++) if (g_r[i].type == 2 && g_r[i].y == 224 && g_r[i].x != 8) resto++;
    CONFERE(r && pt && !strcmp(r->text, pt) && !resto, "rótulo 354 em dois pedaços deveria virar um PT só");
    if (r) printf("rótulo 354 desenhado em dois pedaços: \"%s\" (sobras na linha: %d)\n", r->text, resto); }
  { const RecL* a = textoEm(8, 236); const RecL* b = textoEm(48, 236);
    CONFERE(a && b && !strcmp(a->text, "Zzqx") && !strcmp(b->text, "Wqv"), "pedaços desconhecidos não deveriam se juntar"); }
  // controle negativo: sem tabela, a mesma publicação sai em inglês (só separada em pedaços)
  CtTextoJogoCarregarArquivo(NULL);
  CtUiFrameBegin();
  { char linha[700]; snprintf(linha, sizeof linha, "%s      :10", g_o[itens[0]].chave);
    CtUiText(16, 24, 0, CT_UI_S_MENU, 0, CT_UI_A_LEFT, linha); }
  CtUiWrite(8); lerUi(sess);
  CONFERE(g_brilhoLido == 16, "quadro novo deveria voltar ao brilho cheio (byte 16 = 16, veio %d)", g_brilhoLido);
  printf("brilho no cabeçalho TUI1: esmaecido 4 -> byte 5; quadro seguinte volta a 16 (cheio)\n");
  { const RecL* a = textoEm(16, 24); CONFERE(a && !strcmp(a->text, g_o[itens[0]].chave), "controle negativo: sem tabela deveria sair o original");
    printf("controle negativo (sem CT_TEXTO_JOGO): item %d sai como o jogo escreveu (%d registros)\n", g_o[itens[0]].id, g_nr); }
  printf(g_falhas ? "RESULTADO: %d FALHA(S)\n" : "RESULTADO: tudo confere (%d falhas)\n", g_falhas);
  return g_falhas ? 1 : 0;
}
