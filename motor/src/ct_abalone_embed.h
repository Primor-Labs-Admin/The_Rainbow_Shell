#ifndef CT_ABALONE_EMBED_H
#define CT_ABALONE_EMBED_H
/* Linux local single-window transport. No network, no game data persisted.
 * Only the Abalone host has a visible window. Atomic rename publishes a full
 * RGB frame or input record; a reader never observes a partially written file. */
#include "ct_path_abs.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
/* A sessão é passagem, não save: no Windows os arquivos ficam no cache e a troca de nome não espera o disco. */
#ifdef CT_WIN_POSIX
#define CT_EMBED_ABRE O_CT_PASSAGEM
#define CT_EMBED_TROCA(a,b) ct_win_rename_passagem((a),(b))
#else
#define CT_EMBED_ABRE 0
#define CT_EMBED_TROCA(a,b) rename((a),(b))
#endif
/* O painel de recursos conta esta conversa (ct_recursos.c); quem usa só este cabeçalho, como os testes, não precisa dele. */
#ifdef CT_REC_ARQUIVOS
extern unsigned g_recConsultas, g_recGravacoes, g_recFalhas, g_recBytes;   /* (o fio de fundo também grava) */
#define CT_REC_CONTA(x, n) ((void)__atomic_fetch_add(&(x), (unsigned)(n), __ATOMIC_RELAXED))
#else
#define CT_REC_CONTA(x, n) ((void)0)
#endif
static inline int CtEmbedPath(const char *name, char out[4096]) {
    const char *dir=getenv("TRS_SESSION_DIR"); struct stat st;
    if (!dir || !CT_PATH_IS_ABS(dir) || lstat(dir,&st) || !S_ISDIR(st.st_mode) || st.st_uid!=geteuid() || (st.st_mode&077)) return 0;
    int n=snprintf(out,4096,"%s/%s",dir,name); return n>0 && n<4096;
}
static inline int CtEmbedEnabled(void) {
    const char *v=getenv("TRS_EMBEDDED"); return v && !strcmp(v,"1");
}
static inline int CtEmbedAlive(void) {
    const char *v=getenv("TRS_HOST_PID"); char *end=NULL; long pid=v?strtol(v,&end,10):0;
    return pid>1 && pid<=2147483647L && end && !*end && (kill((pid_t)pid,0)==0 || errno==EPERM);
}
static inline int CtEmbedTake(const char *name) {
#ifdef CT_WIN_POSIX
    { const char *dir=getenv("TRS_SESSION_DIR"); if(dir && ct_win_pasta_tem(dir,name,CT_PASTA_JA,NULL)==0)return 0; }   /* (quase sempre: nenhum aviso) */
#endif
    char p[4096]; struct stat st; return CtEmbedPath(name,p) && !lstat(p,&st) && S_ISREG(st.st_mode) && st.st_uid==geteuid() && unlink(p)==0;
}
static inline int CtEmbedWrite(const char *name,const char *tmp,const void *a,size_t an,const void *b,size_t bn) {
    char p[4096],t[4096]; if(!CtEmbedPath(name,p)||!CtEmbedPath(tmp,t))return 0;
    CT_REC_CONTA(g_recGravacoes,1); CT_REC_CONTA(g_recBytes,an+bn);
    int fd=open(t,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|CT_EMBED_ABRE,0600);
    /* Um temporário que sobrou (troca e unlink falharam, outro programa o segurava) recusaria toda gravação seguinte deste
     * nome até o fim da partida, com a imagem parada. Só este processo escreve aqui: apaga e tenta mais uma vez. */
    if(fd<0 && errno==EEXIST && unlink(t)==0) fd=open(t,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|CT_EMBED_ABRE,0600);
    if(fd<0){CT_REC_CONTA(g_recFalhas,1);return 0;}
    FILE *f=fdopen(fd,"wb"); if(!f){close(fd);unlink(t);return 0;}
    int ok=fwrite(a,1,an,f)==an && (!bn || fwrite(b,1,bn,f)==bn);
    if(fclose(f))ok=0;
    if(ok && CT_EMBED_TROCA(t,p)==0)return 1;
    unlink(t);CT_REC_CONTA(g_recFalhas,1);return 0;
}
static inline void CtEmbedLe32(uint8_t *p,uint32_t n){for(int i=0;i<4;i++)p[i]=(uint8_t)(n>>(i*8));}
static inline uint32_t CtEmbedU32(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
#define CT_EMBED_INPUT_SIZE 60
/* TAI1, held 12-bit pad word, 12 independent rising-edge counters. */
typedef struct {uint32_t counters[12];uint16_t level,edges;} CtEmbedInput;
static inline int CtEmbedReadInput(CtEmbedInput *state,int discard) {
    char p[4096]; uint8_t b[CT_EMBED_INPUT_SIZE];
#ifdef _WIN32
    /* Windows: o Godot troca "input" apagando o antigo e renomeando o novo (DirAccess.rename não é atômico lá), e um
     * arquivo aberto pelo outro lado não se apaga. Nesse instante sem arquivo, o botão segurado continua segurado
     * (as bordas vêm dos contadores, que não se perdem); só "discard" zera, como no Linux. */
    uint16_t held=discard?0:state->level; state->edges=0; state->level=held;
#else
    state->edges=0; state->level=0;
#endif
    ssize_t n=-1;
#ifdef CT_WIN_POSIX
    /* O Abalone só regrava "input" quando um botão muda: com a mesma hora, é o mesmo registro, e não se abre de novo. */
    static _Thread_local uint8_t lido[CT_EMBED_INPUT_SIZE]; static _Thread_local uint64_t lida; uint64_t marca=0;
    { const char *dir=getenv("TRS_SESSION_DIR"); if(dir && ct_win_pasta_tem(dir,"input",CT_PASTA_JA,&marca)==1 && marca && marca==lida){memcpy(b,lido,sizeof b);n=sizeof b;} }
#endif
    if(n<0){
        if(!CtEmbedPath("input",p))return 0;
        int fd=open(p,O_RDONLY|O_NOFOLLOW|O_NONBLOCK); if(fd<0)return 0;
        struct stat st; int ok=!fstat(fd,&st)&&S_ISREG(st.st_mode)&&st.st_size==sizeof b;
        n=ok?read(fd,b,sizeof b):-1; close(fd);
#ifdef CT_WIN_POSIX
        lida=n==sizeof b?marca:0; if(lida)memcpy(lido,b,sizeof b);
#endif
    }
    if(n!=sizeof b || memcmp(b,"TAI1",4) || CtEmbedU32(b+4)>4095 || CtEmbedU32(b+56)!=0) return 0;
    state->level=discard?0:(uint16_t)CtEmbedU32(b+4);
    for(int i=0;i<12;i++){uint32_t v=CtEmbedU32(b+8+4*i); if(!discard&&v!=state->counters[i])state->edges|=1u<<i; state->counters[i]=v;}
    return 1;
}
/* Exact loop used by the game's modal and the synthetic transport fixture.
 * No simulation callback is run while paused. */
/* hook: called on every turn of the wait, for the host's requests made during the pause (Salvar). NULL = none. */
static inline int CtEmbedWaitResumeHook(CtEmbedInput *state,void (*delay_ms)(uint32_t),void (*hook)(void)) {
    CtEmbedTake("resume"); CtEmbedTake("paused");
    if(!CtEmbedWrite("paused","paused.tmp","1",1,NULL,0))return 1;
    int quit=0;
    while(CtEmbedAlive()){
        if(CtEmbedTake("quit")){quit=1;break;}
        CtEmbedReadInput(state,1);
        if(hook)hook();
        if(CtEmbedTake("resume"))break;
        delay_ms(8);
    }
    quit=quit||!CtEmbedAlive();
    CtEmbedTake("paused"); CtEmbedTake("resume");
    return quit;
}
static inline int CtEmbedWaitResume(CtEmbedInput *state,void (*delay_ms)(uint32_t)) {
    return CtEmbedWaitResumeHook(state,delay_ms,NULL);
}
#ifdef CT_REC_ARQUIVOS
/* As perguntas do motor ao launcher, contadas para o painel de recursos. */
static inline int CtEmbedTakeContado(const char *name) { CT_REC_CONTA(g_recConsultas,1); return CtEmbedTake(name); }
#define CtEmbedTake(name) CtEmbedTakeContado(name)
#endif
#else
static inline int CtEmbedEnabled(void){return 0;}
#endif
#endif
