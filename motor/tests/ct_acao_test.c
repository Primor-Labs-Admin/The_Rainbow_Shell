/* Combate de ação: as regras do combo. cc -Isrc tests/ct_acao_test.c && ./a.out */
#include "ct_acao.h"
#include <stdio.h>
static int falhas=0,feitos=0;
#define CK(c,m) do{feitos++;if(!(c)){falhas++;printf("FALHOU: %s\n",m);}}while(0)
int main(void){
  CtAcao a={0};
  CK(!CtAcaoPronto(&a),"sem botao nao ataca");
  CtAcaoQuadro(&a,1,0); CK(CtAcaoPronto(&a),"apertar ataca");
  for(int k=1;k<=CT_ACAO_GOLPES;k++){                       /* segurando: 3 golpes e a pausa */
    CK(CtAcaoPronto(&a),"proximo golpe pronto"); CtAcaoAbre(&a);
    for(int f=0;f<50;f++)CtAcaoQuadro(&a,1,1);
    CK(CtAcaoEmenda(&a,1)==(k<CT_ACAO_GOLPES),"emenda ate o terceiro"); CtAcaoFecha(&a);
  }
  CK(a.pausa==CT_ACAO_PAUSA&&a.n==0&&!CtAcaoPronto(&a),"pausa depois do combo");
  int f=0; while(!CtAcaoPronto(&a)&&f<999){CtAcaoQuadro(&a,1,0);f++;}
  CK(f==CT_ACAO_PAUSA,"segurando, volta a atacar no fim da pausa");
  a=(CtAcao){0}; CtAcaoQuadro(&a,1,0); CtAcaoAbre(&a); CtAcaoQuadro(&a,0,1);
  CK(!CtAcaoEmenda(&a,1),"um toque = um golpe"); CtAcaoFecha(&a); CK(a.pausa==CT_ACAO_PAUSA_CURTA,"pausa curta");
  a=(CtAcao){0}; CtAcaoQuadro(&a,1,0); CtAcaoAbre(&a); CtAcaoQuadro(&a,0,1); CtAcaoQuadro(&a,1,1);
  for(f=0;f<100;f++)CtAcaoQuadro(&a,0,1);
  CK(CtAcaoEmenda(&a,1),"toque durante o golpe espera ate o fim dele");
  a=(CtAcao){0}; CtAcaoQuadro(&a,1,0); CtAcaoAbre(&a); CtAcaoQuadro(&a,1,1); CK(!CtAcaoEmenda(&a,0),"sem inimigo de pe nao emenda");
  a=(CtAcao){0}; CtAcaoQuadro(&a,1,0); for(f=0;f<CT_ACAO_MEMORIA;f++)CtAcaoQuadro(&a,0,0); CK(!CtAcaoPronto(&a),"toque velho vence");
  int um=1; for(int d=2;d<=9999;d++){int r=CtAcaoDano(d); if(r<1||r>=d)um=0;} CK(um,"dano menor, nunca zero");
  CK(CtAcaoDano(0)==0&&CtAcaoDano(1)==1&&CtAcaoDano(400)==120,"dano");
  int tm=1; for(int r=0;r<256;r++){int t=CtAcaoTempo(r); if(t<0||t>r)tm=0;} CK(tm&&CtAcaoTempo(78)==31,"tempo de um golpe");
  int raiz=1; for(int v=0;v<140000;v+=7){int r=CtAcaoRaiz(v); if(r*r>v||(r+1)*(r+1)<=v)raiz=0;} CK(raiz,"raiz");
  int chega=1; for(int gx=0;gx<256;gx+=17)for(int gy=0;gy<224;gy+=13){           /* de qualquer ponto a qualquer ponto */
    CtAcaoCamada c={0}; c.x=120*16; c.y=100*16; int q=0;
    while(!CtAcaoAnda(&c,gx*16,gy*16,CT_ACAO_PERTO,CT_ACAO_PASSO)&&q<200)q++;
    if(q>=200)chega=0;
    int dx=gx*16-c.x,dy=gy*16-c.y,d=CtAcaoRaiz(dx*dx+dy*dy);
    if(d>CT_ACAO_PERTO+32&&q)chega=0;
    q=0; while(!CtAcaoAnda(&c,120*16,100*16,0,CT_ACAO_PASSO_FUGA)&&q<60)q++;
    if(q>=60||c.x/16<118||c.x/16>122||c.y/16<98||c.y/16>102)chega=0;}
  CK(chega,"vai ate o inimigo e volta ao lugar");
  printf("%d conferencias, %d falhas\n",feitos,falhas); return falhas!=0;
}
