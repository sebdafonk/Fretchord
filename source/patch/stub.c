typedef unsigned short W;typedef unsigned U;
extern char __ImageBase[];extern U(__stdcall*IMP_GMFN)(void*,W*,U);extern int(__stdcall*IMP_WC)(U,U,const W*,int,char*,int,const char*,int*);
extern void*(__stdcall*IMP_LL)(const W*);extern void*(__stdcall*IMP_GPA)(void*,const char*);extern int menu0(void*,const char*,int,int);
extern char script[];extern char slot[];
// Longueur du chemin ...\FretChord.vst3\Contents\ , ou 0
static int base_(W*w){U n=IMP_GMFN(__ImageBase,w,1000);if(!n||n>=1000)return 0;int c=0;while(n&&c<2){n--;if(w[n]=='\\'||w[n]=='/')c++;}return c<2?0:(int)n+1;}
static W wb[1100];static char u[2100];
// Ecrit dans le script le chemin des images
__attribute__((used)) char*fill(void){static const char a[]="strcpy(#res, \"",z[]="Resources/fretchord_\");";
 int n=base_(wb);if(!n)return script;int k=IMP_WC(65001,0,wb,n,u,2050,0,0);if(k<=0)return script;
 char*p=slot;for(const char*q=a;*q;)*p++=*q++;for(int i=0;i<k;i++)*p++=u[i]=='\\'?'/':u[i];for(const char*q=z;*q;)*p++=*q++;return script;}
// Remplace View::menu : "@fr", "@en" et "@ko" ouvrent un manuel ou la page de dons
__attribute__((used)) int menu1(void*v,const char*s,int x,int y){if(s[0]!='@')return menu0(v,s,x,y);
 static const W dll[]=L"shell32.dll",op[]=L"open",ko[]=L"https://ko-fi.com/dafonk",fr[]=L"Resources\\FretChord-Manuel.pdf",en[]=L"Resources\\FretChord-Manual.pdf";
 const W*t=ko;if(s[1]!='k'){int n=base_(wb);if(!n)return 1;const W*q=s[1]=='f'?fr:en;do wb[n++]=*q;while(*q++);t=wb;}
 void*h=IMP_LL(dll);if(!h)return 1;long long(__stdcall*f)(void*,const W*,const W*,const W*,const W*,int)=IMP_GPA(h,"ShellExecuteW");
 return f&&f(0,op,t,0,0,1)>32?2:1;}
__asm__(".globl entry\nentry:\n push %rax\n push %rcx\n push %rdx\n push %r8\n push %r9\n push %r10\n push %r11\n push %rbp\n mov %rsp,%rbp\n and $-16,%rsp\n sub $32,%rsp\n call fill\n mov %rax,%rdi\n mov %rbp,%rsp\n pop %rbp\n pop %r11\n pop %r10\n pop %r9\n pop %r8\n pop %rdx\n pop %rcx\n pop %rax\n ret\n");
