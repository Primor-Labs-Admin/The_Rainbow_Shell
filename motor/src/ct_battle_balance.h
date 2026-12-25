#ifndef CT_BATTLE_BALANCE_H
#define CT_BATTLE_BALANCE_H
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
/* Balanceamento de combate (opcional; docs/BALANCEAMENTO.md). TRS_BALANCO: vazio/0 = original (nada muda, nenhum
 * sorteio a mais), 1 = equilibrado, 2 = desafiador. Nada e gravado no save: so o dano calculado e o custo de MP mudam. */
enum { CT_BAL_ORIGINAL = 0, CT_BAL_EQUILIBRADO = 1, CT_BAL_DESAFIADOR = 2 };
static inline int CtBalanceParse(const char* e) {
  return (e && (e[0]=='1' || e[0]=='2') && !e[1]) ? e[0]-'0' : CT_BAL_ORIGINAL;
}
static inline int CtBalanceMode(void) {
  static int modo=-1;
  if(modo<0) modo=CtBalanceParse(getenv("TRS_BALANCO"));
  return modo;
}
/* Bounded MP overrides by EFFECT index, not combined-tech ID. Never changes an unlisted original. */
typedef struct {
  uint8_t present[128], cost[128];
} CtBalanceMp;
static inline int CtBalanceMpSet(CtBalanceMp *p,int id,int cost) {
  if(!p || id<1 || id>116 || cost<1 || cost>99 || p->present[id]) return 0;
  p->present[id]=1; p->cost[id]=(uint8_t)cost; return 1;
}
static inline int CtBalanceMpCost(const CtBalanceMp *p,int id,int original,int accessory) {
  int mp=original;
  if(p && id>=1 && id<=116 && p->present[id]) mp=p->cost[id];
  if(accessory==0xA2 || accessory==0xA3) mp=(mp+1)>>1;
  if(accessory==0xA3) mp=(mp+1)>>1;
  return mp;
}
/* Profile rows: effect:expected:replacement; strict, transactional.
 * The caller supplies the exact original cost table. */
static inline int CtBalanceMpParse(CtBalanceMp* out,const char* token,const uint8_t* original,size_t count) {
  if(!out||!token||!original||count<117||strlen(token)>2048)return 0;
  CtBalanceMp staged={{0},{0}};
  const char* p=token;
  while(*p){
    unsigned v[3]={0,0,0};
    for(int i=0;i<3;i++){
      const char* start=p;
      while(*p>='0'&&*p<='9'){
        if(p-start>=3)return 0;
        v[i]=10*v[i]+(unsigned)(*p++-'0');
      }
      if(p==start || (p-start>1&&*start=='0'))return 0;
      if(i<2&&*p++!=':')return 0;
    }
    if(v[0]<1||v[0]>116||v[1]!=original[v[0]]||!CtBalanceMpSet(&staged,(int)v[0],(int)v[2]))return 0;
    if(*p){if(*p++!=';'||!*p)return 0;}
  }
  *out=staged;
  return 1;
}
/* Tecnicas que quase ninguem usa: dano (em %) e custo novo (0 = o original). Indice = o efeito (CC/213F), entao a
 * mesma tecnica dentro de uma dupla ou trio acompanha. Conferido com o custo original: outra ROM/mod nao e mexida. */
typedef struct { uint8_t efeito, dano, mpOriginal, mpNovo; } CtBalanceTec;
static const CtBalanceTec ctBalanceTecs[] = {
  { 17, 150,  1,  0 },   /* Lucca  Flame Toss  */
  { 20, 125,  3,  0 },   /* Lucca  Napalm      */
  { 23, 100, 15, 12 },   /* Lucca  Mega Bomb   */
  { 25, 125,  1,  0 },   /* Robo   RocketPunch */
  { 27, 130,  3,  0 },   /* Robo   Laser Spin  */
  { 30, 100, 12, 10 },   /* Robo   Uzzi Punch  */
  { 31, 100, 14, 11 },   /* Robo   Area Bomb   */
  { 32, 100, 17, 15 },   /* Robo   Shock       */
  { 34, 125,  2,  0 },   /* Frog   Slurp Cut   */
  { 40, 100, 15, 12 },   /* Frog   Frog Squash */
  { 47, 100, 15, 12 },   /* Ayla   Dino Tail   */
  {  2, 115,  2,  0 },   /* Crono  Slash       */
  {  5, 115,  8,  0 },   /* Crono  Lightning 2 */
  { 14, 115,  8,  7 },   /* Marle  Ice 2       */
  { 22, 115,  8,  7 },   /* Lucca  Fire 2      */
  { 38, 115,  8,  7 },   /* Frog   Water 2     */
  { 54, 110, 10,  0 },   /* Magus  Dark Mist   */
};
static inline const CtBalanceTec* CtBalanceTecDe(int efeito) {
  for(size_t i=0;i<sizeof ctBalanceTecs/sizeof *ctBalanceTecs;i++)
    if(ctBalanceTecs[i].efeito==efeito) return &ctBalanceTecs[i];
  return NULL;
}
/* O custo base do efeito no modo dado (antes do acessorio). O menu e a luta leem daqui: o mesmo numero nos dois. */
static inline int CtBalanceMpBase(int modo,int efeito,int original) {
  const CtBalanceTec* t = modo ? CtBalanceTecDe(efeito) : NULL;
  return (t && t->mpNovo && t->mpOriginal==original) ? t->mpNovo : original;
}
typedef struct {
  int deAliado;          /* 1 = grupo -> inimigo, 0 = inimigo -> grupo */
  int nvGrupo, nvInimigo;/* o nivel de quem luta; 0 = sem dado, a regra de nivel nao entra */
  int chefe;             /* o inimigo e imune a morte subita (bloco +0x1A bit 1) */
  int aDistancia;        /* ataque comum de Marle/Lucca (formula 2) */
  int efeito;            /* o efeito da tecnica, 0 = ataque comum */
} CtBalanceGolpe;
/* A porcentagem do dano (100 = igual ao original). */
static inline int CtBalancePct(int modo,const CtBalanceGolpe* g) {
  if(modo!=CT_BAL_EQUILIBRADO && modo!=CT_BAL_DESAFIADOR) return 100;
  const int duro = modo==CT_BAL_DESAFIADOR;
  int pct=100, sobra=0, falta=0;
  if(g->nvGrupo>0 && g->nvInimigo>0) {
    sobra=g->nvGrupo-g->nvInimigo-(duro?1:3);    /* niveis acima do esperado, com folga */
    falta=g->nvInimigo-g->nvGrupo-3;             /* niveis abaixo */
    if(sobra<0) sobra=0;
    if(falta<0) falta=0;
  }
  const int chefe = g->chefe && g->nvInimigo>=10;  /* os primeiros chefes ficam como sao */
  if(g->deAliado) {
    if(g->aDistancia && g->nvGrupo>10) {           /* o tiro empata com a espada no comeco e fica 3x atras no fim */
      int mais=(g->nvGrupo-10)*3/2; if(mais>60) mais=60;
      pct=pct*(100+mais)/100;
    }
    if(g->efeito>0) { const CtBalanceTec* t=CtBalanceTecDe(g->efeito); if(t) pct=pct*t->dano/100; }
    int corte=sobra*(duro?2:1), teto=duro?35:20;
    if(corte>teto) corte=teto;
    pct=pct*(100-corte)/100;
    if(chefe) pct=pct*(duro?80:90)/100;
  } else {
    int soma=sobra*(duro?4:3), teto=duro?100:50;
    if(soma>teto) soma=teto;
    if(duro && g->nvInimigo>=5) soma+=20;
    if(chefe) soma+=duro?10:8;
    pct=pct*(100+soma)/100;
    if(!duro) { int alivio=falta*2; if(alivio>15) alivio=15; pct=pct*(100-alivio)/100; }
  }
  return pct;
}
/* Aplica: 0 e 1 (erro, dano fixo minimo) ficam como estao; nunca zera nem passa de 9999 por causa do ajuste. */
static inline int CtBalanceDano(int modo,const CtBalanceGolpe* g,int dano) {
  if(!modo || dano<=1) return dano;
  int pct=CtBalancePct(modo,g);
  if(pct==100) return dano;
  long d=((long)dano*pct+50)/100;
  if(d<1) d=1;
  if(d>9999 && dano<=9999) d=9999;
  return d>0xFFFF ? 0xFFFF : (int)d;
}
#endif
