typedef unsigned short W;typedef unsigned U;
extern char __ImageBase[];extern U(__stdcall*IMP_GMFN)(void*,W*,U);extern int(__stdcall*IMP_WC)(U,U,const W*,int,char*,int,const char*,int*);
extern char script[];extern char slot[];
// Ecrit dans le script le chemin de ...\FretChord.vst3\Contents\Resources\fretchord_
__attribute__((used)) char*fill(void){static const char a[]="strcpy(#res, \"",z[]="Resources/fretchord_\");";static W w[1024];static char u[2100];
 U n=IMP_GMFN(__ImageBase,w,1024);if(!n||n>=1024)return script;int c=0;while(n&&c<2){n--;if(w[n]=='\\'||w[n]=='/')c++;}if(c<2)return script;n++;
 int k=IMP_WC(65001,0,w,n,u,2050,0,0);if(k<=0)return script;char*p=slot;for(const char*q=a;*q;)*p++=*q++;for(int i=0;i<k;i++)*p++=u[i]=='\\'?'/':u[i];for(const char*q=z;*q;)*p++=*q++;return script;}
__asm__(".globl entry\nentry:\n push %rax\n push %rcx\n push %rdx\n push %r8\n push %r9\n push %r10\n push %r11\n push %rbp\n mov %rsp,%rbp\n and $-16,%rsp\n sub $32,%rsp\n call fill\n mov %rax,%rdi\n mov %rbp,%rsp\n pop %rbp\n pop %r11\n pop %r10\n pop %r9\n pop %r8\n pop %rdx\n pop %rcx\n pop %rax\n ret\n");
