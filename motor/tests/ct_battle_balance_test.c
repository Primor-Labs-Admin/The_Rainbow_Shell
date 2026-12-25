/* Balanceamento de combate: regras, limites e custos. cc -Isrc tests/ct_battle_balance_test.c && ./a.out */
#include "ct_battle_balance.h"
#include <stdio.h>
static int falhas=0,feitos=0;
#define CK(c,m) do{feitos++;if(!(c)){falhas++;printf("FALHOU: %s\n",m);}}while(0)
int main(void){
  CK(CtBalanceParse(NULL)==0&&CtBalanceParse("")==0&&CtBalanceParse("0")==0&&CtBalanceParse("3")==0&&CtBalanceParse("1x")==0,"valor estranho = original");
  CK(CtBalanceParse("1")==1&&CtBalanceParse("2")==2,"modos");
  int orig=1,faixa=1,mono=1,um=1;
  for(int m=0;m<3;m++)for(int al=0;al<2;al++)for(int gp=0;gp<=99;gp+=3)for(int in=0;in<=99;in+=3)for(int ch=0;ch<2;ch++)for(int ds=0;ds<2;ds++)for(int ef=0;ef<=116;ef++){
    CtBalanceGolpe g={al,gp,in,ch,ds,ef};
    int p=CtBalancePct(m,&g);
    if(!m&&(p!=100||CtBalanceDano(0,&g,1234)!=1234))orig=0;
    if(p<50||p>240)faixa=0;
    if(CtBalanceDano(m,&g,0)!=0||CtBalanceDano(m,&g,1)!=1||CtBalanceDano(m,&g,2)<1||CtBalanceDano(m,&g,9999)>9999)um=0;
    if(m&&gp&&in&&!ds){CtBalanceGolpe k=g;k.nvGrupo++;int q=CtBalancePct(m,&k);if(al?q>p:q<p)mono=0;}
  }
  CK(orig,"original: identico em tudo"); CK(faixa,"porcentagem dentro de 50..240");
  CK(um,"erro e dano 1 intactos, nunca zera, teto 9999"); CK(mono,"mais nivel nunca facilita acima do original");
  CtBalanceGolpe a={1,20,20,0,0,0}; CK(CtBalancePct(1,&a)==100,"equilibrado: nivel certo, golpe comum = original");
  CtBalanceGolpe r={1,8,8,0,1,0}; CK(CtBalancePct(1,&r)==100,"tiro no comeco do jogo = original"); r.nvGrupo=r.nvInimigo=45; CK(CtBalancePct(1,&r)==152,"tiro no fim do jogo");
  for(size_t i=0;i<sizeof ctBalanceTecs/sizeof *ctBalanceTecs;i++){const CtBalanceTec*t=&ctBalanceTecs[i];
    CK(t->dano>=100&&(!t->mpNovo||t->mpNovo<t->mpOriginal),"tabela so melhora tecnica");
    CK(CtBalanceMpBase(0,t->efeito,t->mpOriginal)==t->mpOriginal,"custo no original");
    CK(CtBalanceMpBase(1,t->efeito,t->mpOriginal+1)==t->mpOriginal+1,"custo de outra ROM/mod intacto");}
  CK(CtBalanceMpCost(NULL,40,CtBalanceMpBase(1,40,15),0xA3)==3,"acessorio sobre o custo novo");
  printf("%d conferencias, %d falhas\n",feitos,falhas); return falhas!=0;
}
