// idioma.h - o idioma das telas próprias do motor nativo (o painel de opções F1, a tela de preparação e os avisos):
// inglês (o padrão, o texto de sempre) ou português do Brasil. Não mexe em nada do jogo: o texto do jogo é dos mods
// de tradução (mods/ptbr_*). Desligado (inglês), cada texto sai exatamente como antes.
//
// Escolha, nesta ordem: a variável CT_IDIOMA (pt, pt_BR, pt-BR = português; en = inglês), depois a opção do painel F1
// (ct_settings.ini, [interface] idioma=pt), senão inglês.
#ifndef CT_IDIOMA_H
#define CT_IDIOMA_H
#ifdef __cplusplus
extern "C" {
#endif

enum { CT_IDIOMA_EN = 0, CT_IDIOMA_PT = 1 };

// O catálogo externo TRSCAT/1 precisa ser selecionado por CT_IDIOMA_CATALOGO.
// Sem catálogo válido, o texto original permanece e a opção não é exibida.
int         CtIdiomaDisponivel(void);
int         CtIdioma(void);                    // CT_IDIOMA_EN / CT_IDIOMA_PT, agora
// O texto em inglês `en` no idioma de agora: o mesmo ponteiro em inglês (ou quando não há tradução), senão a tradução.
const char* CtTr(const char* en);
// 1 = a fonte em uso não tem letras acentuadas: CtTr devolve a tradução sem acentos (ç -> c, ã -> a...).
void        CtIdiomaSemAcento(int on);
// Lê só a linha idioma= de um ct_settings.ini (a tela de preparação abre antes das opções); 1 = achou.
int         CtIdiomaLerIni(const char* path);

// Para os testes (tests/motor_idioma.sh): o par n (0..) da tabela; 0 = acabou.
int         CtIdiomaPar(int n, const char** en, const char** pt);

#define TR(s) CtTr(s)

#ifdef __cplusplus
}
#endif
#endif
