#define _POSIX_C_SOURCE 200809L
#include "ct_crono_runtime.h"
#include <assert.h>
#include <sys/stat.h>
#include <unistd.h>
int main(void){
  int checks=0;
#define CK(x) do { assert(x); checks++; } while(0)
  char page[128], decoded[256], box[256]="Original\fSegunda pagina";
  size_t n=0, len=strlen(box), original=len;
  CK(CtCronoStagePage("Único, ação, você, não.",page,sizeof page,&n));
  CK(n==strlen("Crono: Unico, acao, voce, nao."));
  CK(CtCronoDecodePage(page,n,decoded,sizeof decoded));
  CK(!strcmp(decoded,"Crono: Único, ação, você, não."));
  CK(CtCronoAppendStaged(box,sizeof box,&len,page,n));
  CK(box[original]=='\f' && !memcmp(box,"Original\fSegunda pagina",original));
  CK(len==original+1+n && !memcmp(box+original+1,page,n));
  CK(CtCronoDecodePage(page,8,decoded,sizeof decoded)&&!strcmp(decoded,"Crono: Ú"));
  CK(!CtCronoStagePage("",page,sizeof page,&n));
  CK(!CtCronoStagePage("a\n",page,sizeof page,&n));
  CK(!CtCronoStagePage("a",page,2,&n));
  char bad[]="Original\vAuto";size_t b=strlen(bad);
  CK(!CtCronoAppendStaged(bad,sizeof bad,&b,"Crono: A",8));
  CK(!strcmp(bad,"Original\vAuto"));
  char tail[64]="Original\f";b=strlen(tail);
  CK(!CtCronoAppendStaged(tail,sizeof tail,&b,"Crono: A",8));
  CK(!CtCronoDecodePage("\v",1,decoded,sizeof decoded));
  CK(!CtCronoDecodePage("abc",3,decoded,3));
  CK(CtCronoEnvOn("1",1));CK(!CtCronoEnvOn("1",0));CK(!CtCronoEnvOn("0",1));CK(!CtCronoEnvOn(NULL,1));CK(!CtCronoEnvOn("true",1));
  CtCronoCatalog cat={0}; const char text[]="TRSCRONO/1\n1111111111111111\t40\t1\t2\t3\t187\t4\t5\t6\taaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\tC003\tAção\n";
  CK(CtCronoCatalogRead(&cat,text,sizeof text-1));
  CK(CtCronoFind(&cat,&cat.lines[0].key,1,1,1,1,0)!=NULL);
  CK(!CtCronoLineReviewed(&cat.lines[0]));CK(!CtCronoReviewedFind(&cat,&cat.lines[0].key,cat.lines[0].sha256));
  /* Reviewed-entry binding (synthetic proof, not in the engine's list): text by SHA-256, id, script hash, key. */
  { char ts[65];CtTeSha256Hex((const uint8_t*)"Ação",strlen("Ação"),ts);
    CtCronoProof ok={cat.lines[0].key,cat.lines[0].sha256,"C003",ts};
    CK(CtCronoProofMatches(&cat.lines[0],&ok));
    CtCronoProof p=ok;char other[65];CtTeSha256Hex((const uint8_t*)"Acao",4,other);p.text_sha256=other;CK(!CtCronoProofMatches(&cat.lines[0],&p));
    p=ok;p.id="C004";CK(!CtCronoProofMatches(&cat.lines[0],&p));
    p=ok;p.sha256="bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb";CK(!CtCronoProofMatches(&cat.lines[0],&p));
    p=ok;p.key.pc++;CK(!CtCronoProofMatches(&cat.lines[0],&p));
    p=ok;p.key.story++;CK(!CtCronoProofMatches(&cat.lines[0],&p));
    p=ok;p.text_sha256=NULL;CK(!CtCronoProofMatches(&cat.lines[0],&p));
    CK(!CtCronoLineReviewed(&cat.lines[0])); }   /* a synthetic line is never in the engine's list */
  /* The engine's approved list (producer, 2026-12-11 and 2026-12-13) against the shipped catalog: every line reviewed, the list has
   * exactly those entries plus the sentinel, and one changed letter, id or story is refused. Run from the repo root
   * (or CRONO_CATALOGO=path). */
  { const char *cp=getenv("CRONO_CATALOGO");CtCronoCatalog real={0};char abs[4096],cwd[3800];
    CK(getcwd(cwd,sizeof cwd)!=NULL);snprintf(abs,sizeof abs,"%s/mods/idioma_textos/crono.txt",cwd);
    CK(CtCronoLoadCatalog(&real,cp?cp:abs));   /* the loader takes absolute paths only */
    CK(real.count==sizeof ct_crono_proofs/sizeof *ct_crono_proofs-1);
    CK(!ct_crono_proofs[real.count].id&&!ct_crono_proofs[real.count].sha256);
    for(size_t i=0;i<real.count;i++){
      CK(CtCronoLineReviewed(&real.lines[i]));
      CK(CtCronoReviewedFind(&real,&real.lines[i].key,real.lines[i].sha256)==real.lines[i].text);
      CtCronoLine x=real.lines[i];x.text[0]^=1;CK(!CtCronoLineReviewed(&x));
      x=real.lines[i];x.id[3]^=1;CK(!CtCronoLineReviewed(&x));
      x=real.lines[i];x.key.story++;CK(!CtCronoLineReviewed(&x));
      x=real.lines[i];x.sha256[0]=x.sha256[0]=='a'?'b':'a';CK(!CtCronoLineReviewed(&x));
      CK(!CtCronoReviewedFind(&real,&real.lines[i].key,"0000000000000000000000000000000000000000000000000000000000000000"));
    }
  }
  /* English catalog (same events and ids, approved English texts): every line reviewed by the English proofs. */
  { const char *ce=getenv("CRONO_CATALOGO_EN");CtCronoCatalog en={0};
    if(ce){
      CK(CtCronoLoadCatalog(&en,ce));
      CK(en.count==sizeof ct_crono_proofs_en/sizeof *ct_crono_proofs_en-1);
      for(size_t i=0;i<en.count;i++){
        CK(CtCronoLineReviewed(&en.lines[i]));
        CK(CtCronoReviewedFind(&en,&en.lines[i].key,en.lines[i].sha256)==en.lines[i].text);
        CtCronoLine x=en.lines[i];x.text[0]^=1;CK(!CtCronoLineReviewed(&x));
        x=en.lines[i];x.id[3]^=1;CK(!CtCronoLineReviewed(&x));
        x=en.lines[i];x.key.story++;CK(!CtCronoLineReviewed(&x));
      }
    } }
  char dir[]="/tmp/trs-crono-test-XXXXXX";CK(mkdtemp(dir)!=NULL);
  char f[256],link[256],fifo[256];snprintf(f,sizeof f,"%s/crono.txt",dir);snprintf(link,sizeof link,"%s/link",dir);snprintf(fifo,sizeof fifo,"%s/fifo",dir);
  FILE *fp=fopen(f,"wb");CK(fp!=NULL);CK(fwrite(text,1,sizeof text-1,fp)==sizeof text-1);CK(!fclose(fp));
  CK(CtCronoLoadCatalog(&cat,f)&&cat.count==1);
  CK(!symlink(f,link));CK(!CtCronoLoadCatalog(&cat,link));CK(!mkfifo(fifo,0600));CK(!CtCronoLoadCatalog(&cat,fifo));CK(!CtCronoLoadCatalog(&cat,dir));CK(!CtCronoLoadCatalog(&cat,"crono.txt"));
  fp=fopen(f,"wb");CK(fp!=NULL);CK(fputs("TRSCRONO/2\n",fp)>=0);CK(!fclose(fp));CK(!CtCronoLoadCatalog(&cat,f)&&cat.count==1);
  unlink(fifo);unlink(link);unlink(f);rmdir(dir);
  printf("CRONO RUNTIME: %d checks, 0 failures (synthetic, no gameplay)\n",checks);
  return 0;
}
