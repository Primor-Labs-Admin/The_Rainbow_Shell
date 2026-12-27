// texto_jogo.h -- DEV09: the game's own words in the player's language, by id, UTF-8 (docs/TUI1.md).
// The table comes from the Idioma package (file named by CT_TEXTO_JOGO, format TRSTXT/1). With no table every call
// answers NULL / the fallback and the motor shows what it always showed. Presentation only: ids, indices and rules of
// the game never change.
//
// TRSTXT/1 (tools/te_textos_ptbr.py writes it; mods/idioma_textos/textos_jogo.txt): 1st line `TRSTXT/1`, then
// `CATEGORIA<TAB>ID<TAB>TEXTO`; `#` starts a comment line; in TEXTO `\n` = line break, `\\` = backslash.
//   TEXTO `=`      the game's own text already serves (a proper name, an abbreviation): CtTextoJogo answers NULL.
//   `{1}`..`{9}`   the k-th variable part of the original (a name, a number, an item...), in the original's order.
// Ids: see the docstring of tools/te_textos_ptbr.py (ROTULO and BATALHA have sub-ranges).
//
// Replacement by text (CtTextoJogoTrocar): the motor has no id where it draws a finished line, so the table also
// answers "this English text -> its PT". The English is NEVER in the table: it is read at run time from the player's
// own data (the tables of ct_assets.dat in memory), decoded with the rules of ct_ui.c, and paired with the PT by id.
// Rules of that map:
//   * key = the text with “”„ -> ", ‘’ -> ', every run of blanks/line breaks -> one space, trimmed;
//   * keys of one character, or with no letter, are never replaced ("Y", "1", "/", "HP" stay);
//   * originals with variable parts become patterns: the fixed pieces must match, the variable parts go into {k}
//     (a variable part that is itself a known text is translated too);
//   * a text that matches nothing is retried without a trailing count (":12", " 12") and the count put back;
//   * collisions (one English text, two PT, e.g. a tech and an item with the same name): the category the caller
//     prefers (CtTextoJogoTrocarCat / CtUiPreferir) if it has one; else the first category in the order ITEM,
//     TECNICA, INIMIGO, ROTULO, BATALHA, LUGAR, CAPITULO, ERA, DESC_ITEM, DESC_TECNICA, PERSONAGEM; inside one
//     category the shorter PT, then the lower id. Deterministic; a front that knows the id should use CtTextoJogo.
#pragma once

enum {
  CT_TXT_ITEM = 0,        // item / equipment names, by item id (0-255)
  CT_TXT_TECNICA,         // tech names, by tech id
  CT_TXT_INIMIGO,         // enemy names, by enemy id
  CT_TXT_DESC_ITEM,       // item descriptions, by item id
  CT_TXT_DESC_TECNICA,    // tech descriptions, by tech id (117 "can't run away", 118-120 the three tabs)
  CT_TXT_CAPITULO,        // chapter titles, by chapter index
  CT_TXT_ERA,             // era names (65,000,000 B.C. ... ), by era index
  CT_TXT_LUGAR,           // world-map / location names, by place index
  CT_TXT_ROTULO,          // menu labels of the FF:C457 table: id*16 + run (1024+ other menu texts)
  CT_TXT_BATALHA,         // battle messages, by message index (0-226 CC:CBC9, 256+ CE:EF11)
  CT_TXT_PERSONAGEM,      // character default names, by character index
  CT_TXT_SISTEMA,         // the motor's own words, by key (CtTextoSistema); counted by CtTextoJogoContagem
  CT_TXT_N
};

void        CtTextoJogoCarregar(void);              // load once (idempotent) the file named by CT_TEXTO_JOGO
const char* CtTextoJogo(int cat, int idx);          // UTF-8 text, or NULL = keep the game's own
// Fixed words of the motor's own screens (system texts): key like "menu.slots", fallback = the English the motor
// always drew. Returns the table's text or the fallback.
const char* CtTextoSistema(const char* chave, const char* fallback);
int         CtTextoJogoContagem(int cat);           // entries loaded in a category (tests)
int         CtTextoJogoAtivo(void);                 // 1 when the PT table is loaded (the whole PT mode)
int         CtTextoJogoNomesEn(void);               // 1 when only the English-names table (CT_NOMES_EN) is loaded
int         CtTextoJogoTroca(void);                 // 1 when any table can replace drawn text (PT or English names)

// The PT of a finished line the game draws (UTF-8), or NULL = keep it. The answer lives until the 8th next call.
// An empty answer ("") = draw nothing: a 2nd/3rd line of a text whose PT took fewer lines (it went to the 1st).
const char* CtTextoJogoTrocar(const char* utf8);
// The same, preferring category `cat` (CT_TXT_*) when the English text belongs to several; -1 = no preference.
const char* CtTextoJogoTrocarCat(const char* utf8, int cat);

// Tests: load a given file (replaces what was loaded; NULL/"" = unload). Returns the entries loaded, -1 if refused.
int         CtTextoJogoCarregarArquivo(const char* caminho);
// Tests: build the English -> PT map now from the data in memory (it is built at the first CtTextoJogoTrocar).
// Returns the keys mapped (patterns included); 0 with no table or no data.
int         CtTextoJogoMapa(void);
