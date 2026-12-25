#include <windows.h>
#include <mmsystem.h>
#include <cstdio>
#include <vector>
#include <string>
#include <mutex>
static bool present=true,inBusy=false; static std::vector<std::string> sent; static std::mutex sm; static void(CALLBACK*CB)(HMIDIIN,UINT,DWORD_PTR,DWORD_PTR,DWORD_PTR); static DWORD_PTR UD; static int opens=0,closes=0;
UINT f_in(){return present?2:1;} MMRESULT f_ic(UINT_PTR i,MIDIINCAPSW*c,UINT){wcscpy(c->szPname,i?L"FL STUDIO FIRE":L"Fireface UCX");return 0;} MMRESULT f_oc(UINT_PTR i,MIDIOUTCAPSW*c,UINT){wcscpy(c->szPname,i?L"FL STUDIO FIRE":L"Fireface UCX");return 0;}
MMRESULT f_io(HMIDIIN*h,UINT i,DWORD_PTR cb,DWORD_PTR u,DWORD){if(inBusy)return MMSYSERR_ALLOCATED;if(i!=1)printf("KO mauvais port\n");CB=(decltype(CB))cb;UD=u;*h=(HMIDIIN)1;opens++;return 0;} MMRESULT f_oo(HMIDIOUT*h,UINT i,DWORD_PTR,DWORD_PTR,DWORD){if(i!=1)printf("KO mauvais port\n");*h=(HMIDIOUT)1;opens++;return 0;}
MMRESULT f_z(HMIDIIN){return 0;} MMRESULT f_c(HMIDIIN){closes++;return 0;} MMRESULT f_zo(HMIDIOUT){return 0;} MMRESULT f_co(HMIDIOUT){closes++;return 0;}
MMRESULT f_p(HMIDIOUT,MIDIHDR*h,UINT){return 0;} MMRESULT f_l(HMIDIOUT,MIDIHDR*h,UINT){if(!present)return MMSYSERR_NODRIVER;std::lock_guard<std::mutex>g(sm);sent.push_back(std::string(h->lpData,h->dwBufferLength));h->dwFlags|=MHDR_DONE;return 0;}
#define midiInGetNumDevs f_in
#define midiOutGetNumDevs f_in
#define midiInGetDevCapsW f_ic
#define midiOutGetDevCapsW f_oc
#define midiInOpen f_io
#define midiOutOpen f_oo
#define midiInStart f_z
#define midiInStop f_z
#define midiInReset f_z
#define midiInClose f_c
#define midiOutReset f_zo
#define midiOutClose f_co
#define midiOutPrepareHeader f_p
#define midiOutUnprepareHeader f_p
#define midiOutLongMsg f_l
#include "fire.h"
int F=0;void chk(const char*n,bool o){if(!o)F++;printf("%s %s\n",o?"OK ":"KO ",n);}
int main(){FireLink*L=new FireLink;L->start();Sleep(60);chk("rien sans demande",opens==0);L->want(true);Sleep(100);chk("Fire ouvert, Fireface ignoree",L->inOk&&L->outOk&&opens==2);
SysexMsg m;m.n=3;m.d[0]=0xF0;m.d[1]=1;m.d[2]=0xF7;L->out.push(m);Sleep(60);chk("SysEx envoye",sent.size()==1&&sent[0].size()==3);CB((HMIDIIN)1,MIM_DATA,UD,0x7F6190,0);uint32_t e=0;chk("note recue",L->in.pop(e)&&e==0x7F6190);
present=false;Sleep(1800);chk("debranchement vu",!L->inOk&&!L->outOk);present=true;inBusy=true;Sleep(1800);chk("entree occupee : sortie seule",!L->inOk&&L->outOk);inBusy=false;Sleep(1800);chk("entree reprise",L->inOk);
sent.clear();L->want(false);Sleep(80);chk("pads eteints a la fermeture",sent.size()==1&&sent[0].size()==264&&!L->outOk&&opens==closes);delete L;printf("ECHECS %d\n",F);}
