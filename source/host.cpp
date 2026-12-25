#include "public.sdk/source/vst/hosting/eventlist.h"
#include "public.sdk/source/vst/hosting/parameterchanges.h"
#include "public.sdk/source/vst/hosting/hostclasses.h"
#include "public.sdk/source/common/memorystream.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"
#include "pluginterfaces/gui/iplugview.h"
#include <windows.h>
#include <cmath>
#include <atomic>
#include <cstdio>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
using namespace Steinberg; using namespace Steinberg::Vst;
int fails=0; void chk(const char*n,bool ok){ if(!ok)fails++; printf("%s %s\n",ok?"OK ":"KO ",n); fflush(stdout);} 
struct H:IComponentHandler{ std::map<ParamID,double> ed; int restarts=0; std::mutex m; std::vector<std::pair<ParamID,double>> toProc;
 tresult PLUGIN_API beginEdit(ParamID)override{return kResultOk;} tresult PLUGIN_API performEdit(ParamID i,ParamValue v)override{std::lock_guard<std::mutex>g(m);ed[i]=v;toProc.push_back({i,v});return kResultOk;}
 tresult PLUGIN_API endEdit(ParamID)override{return kResultOk;} tresult PLUGIN_API restartComponent(int32)override{restarts++;return kResultOk;}
 tresult PLUGIN_API queryInterface(const TUID,void**o)override{*o=nullptr;return kNoInterface;} uint32 PLUGIN_API addRef()override{return 1;} uint32 PLUGIN_API release()override{return 1;}};
struct P{ IComponent*c=nullptr;IAudioProcessor*a=nullptr;IEditController*e=nullptr;IMidiMapping*mm=nullptr;H h; std::string log; std::map<int,int> bal; int legacy=0; bool play=false;
 std::mutex qm; std::vector<Event> qe; std::vector<std::pair<ParamID,std::pair<int,double>>> qp; double outP=-1; float L[512],R[512];
 void note(int n,float v,int o=0,int ch=0){Event x{};x.sampleOffset=o;x.type=v>0?Event::kNoteOnEvent:Event::kNoteOffEvent;if(v>0){x.noteOn.pitch=n;x.noteOn.velocity=v;x.noteOn.channel=ch;x.noteOn.noteId=-1;}else{x.noteOff.pitch=n;x.noteOff.channel=ch;x.noteOff.noteId=-1;}std::lock_guard<std::mutex>g(qm);qe.push_back(x);}
 void cc(int c0,int v,int o=0){ParamID id=0;if(mm->getMidiControllerAssignment(0,0,c0,id)==kResultTrue){std::lock_guard<std::mutex>g(qm);qp.push_back({id,{o,v/127.0}});}}
 void run(int n=1){ while(n--){ EventList in(256),out(256); ParameterChanges pi(64),po(64);
   {std::lock_guard<std::mutex>g(qm); for(auto&x:qe)in.addEvent(x); qe.clear(); for(auto&x:qp){int32 ix;auto*q=pi.addParameterData(x.first,ix);q->addPoint(x.second.first,x.second.second,ix);} qp.clear();}
   {std::lock_guard<std::mutex>g(h.m); for(auto&x:h.toProc){int32 ix;auto*q=pi.addParameterData(x.first,ix);q->addPoint(0,x.second,ix);} h.toProc.clear();}
   for(int i=0;i<512;i++)L[i]=R[i]=1; float*ch[2]={L,R}; AudioBusBuffers ob{};ob.numChannels=2;ob.channelBuffers32=ch; ProcessContext ctx{};ctx.state=ProcessContext::kTempoValid|(play?ProcessContext::kPlaying:0);ctx.tempo=120;ctx.sampleRate=48000;
   ProcessData d{};d.processMode=kRealtime;d.symbolicSampleSize=kSample32;d.numSamples=512;d.numOutputs=1;d.outputs=&ob;d.inputEvents=&in;d.outputEvents=&out;d.inputParameterChanges=&pi;d.outputParameterChanges=&po;d.processContext=&ctx;
   if(a->process(d)!=kResultOk){fails++;puts("KO process");}
   for(int i=0;i<512;i++)if(L[i]||R[i]){fails++;puts("KO sortie audio non silencieuse");break;}
   char b[48]; for(int i=0;i<out.getEventCount();i++){Event x{};out.getEvent(i,x); if(x.type==Event::kNoteOnEvent){snprintf(b,48,"%d/%d ",x.noteOn.pitch,(int)(x.noteOn.velocity*127+.5));log+=b;bal[x.noteOn.channel*128+x.noteOn.pitch]++;}else if(x.type==Event::kNoteOffEvent)bal[x.noteOff.channel*128+x.noteOff.pitch]--;else if(x.type==Event::kLegacyMIDICCOutEvent){legacy++;snprintf(b,48,"cc%d=%d ",x.midiCCOut.controlNumber,x.midiCCOut.value);log+=b;}}
   for(int i=0;i<po.getParameterCount();i++){auto*q=po.getParameterData(i);int32 o;double v;q->getPoint(q->getPointCount()-1,o,v);outP=v;}
 }}
 bool silent(){for(auto&x:bal)if(x.second)return false;return true;}
};
bool openP(P&p,IPluginFactory*f){PClassInfo ci;f->getClassInfo(0,&ci); if(f->createInstance(ci.cid,IComponent::iid,(void**)&p.c)!=kResultOk)return false; static HostApplication app; if(p.c->initialize(&app)!=kResultOk)return false; p.c->queryInterface(IAudioProcessor::iid,(void**)&p.a);p.c->queryInterface(IEditController::iid,(void**)&p.e);p.c->queryInterface(IMidiMapping::iid,(void**)&p.mm); if(!p.a||!p.e||!p.mm)return false; p.e->setComponentHandler(&p.h); ProcessSetup s{kRealtime,kSample32,512,48000}; p.a->setupProcessing(s); p.c->activateBus(kEvent,kInput,0,true);p.c->activateBus(kEvent,kOutput,0,true);p.c->activateBus(kAudio,kOutput,0,true);p.c->setActive(true);p.a->setProcessing(true);return true;}
void closeP(P&p){p.a->setProcessing(false);p.c->setActive(false);p.e->setComponentHandler(nullptr);p.mm->release();p.a->release();p.e->release();p.c->terminate();p.c->release();}
std::atomic<bool> stopT{false};
void pump(int ms){DWORD t=GetTickCount();MSG m;while(GetTickCount()-t<(DWORD)ms){while(PeekMessageW(&m,0,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}Sleep(2);}}
void shot(const char*n){pump(150);std::string c=std::string("touch_")+n;FILE*f=fopen(c.c_str(),"w");fclose(f);for(int i=0;i<200;i++){pump(30);f=fopen(c.c_str(),"r");if(!f)return;fclose(f);}}
int main(int c,char**v){
 HMODULE d=LoadLibraryA(v[1]); chk("chargement de la DLL",d); if(!d){printf("%lu\n",GetLastError());return 1;}
 ((bool(*)())GetProcAddress(d,"InitDll"))(); auto*f=((IPluginFactory*(PLUGIN_API*)())GetProcAddress(d,"GetPluginFactory"))();
 P p; chk("ouverture",openP(p,f)); p.run(2); p.log.clear();
 p.note(107,.25f);p.run();p.note(97,.25f,100);p.run(12);printf("   %s\n",p.log.c_str());chk("Am7 ouvert, velocite 96",p.log=="45/96 52/96 55/96 60/96 64/96 ");p.note(97,0);p.note(107,0);p.run(3);chk("eteint",p.silent());
 p.log.clear();p.cc(118,4);p.run();p.note(97,1.f);p.run(12);p.note(97,0);p.run(2);chk("Select + frappe forte : Am7 case 5, 121",p.log=="45/121 52/121 55/121 60/121 64/121 69/121 ");
 double before=p.e->getParamNormalized(1);p.cc(16,1,0);p.cc(16,1,50);p.cc(16,1,90);p.run(2);chk("bague (3 crans) : parametre renvoye au logiciel hote",fabs(p.outP-0.21)<1e-6);printf("   strum %g -> %g\n",before*100,p.outP*100);
 p.log.clear();p.cc(1,64);p.cc(129-0,0);p.run();printf("   passage : %s\n",p.log.c_str());chk("CC1 laisse passer",p.log.find("cc1=64")!=std::string::npos);
 {std::lock_guard<std::mutex>g(p.qm);p.qp.push_back({7,{0,1.0}});}p.run();p.log.clear();p.note(97,.25f);p.run(12);chk("automation octave +1",p.log.rfind("57/96 ",0)==0);p.note(97,0);p.run(2);{std::lock_guard<std::mutex>g(p.qm);p.qp.push_back({7,{0,0.5}});}p.run();
 // fenetre
 WNDCLASSW wc{};wc.lpfnWndProc=DefWindowProcW;wc.hInstance=GetModuleHandle(0);wc.lpszClassName=L"T";RegisterClassW(&wc);HWND w=CreateWindowW(L"T",L"host",WS_POPUP|WS_VISIBLE,0,0,1024,660,0,0,wc.hInstance,0);
 IPlugView*vw=p.e->createView(ViewType::kEditor);chk("creation de la vue",vw&&vw->attached(w,kPlatformTypeHWND)==kResultTrue);
 HWND ch=GetWindow(w,GW_CHILD); stopT=false; std::thread au([&]{while(!stopT){p.run();Sleep(10);}});
 auto XY=[&](int x,int y){return MAKELPARAM((int)(x*.8),(int)(y*.8));};
 auto click=[&](int x,int y,int ms=60){SendMessageW(ch,WM_MOUSEMOVE,0,XY(x,y));SendMessageW(ch,WM_LBUTTONDOWN,MK_LBUTTON,XY(x,y));pump(ms);SendMessageW(ch,WM_LBUTTONUP,0,XY(x,y));pump(250);};
 pump(300);shot("jeu");
 p.log.clear();click(87,370);click(87,130,300);printf("   souris : %s\n",p.log.c_str());chk("souris : D majeur",p.log.rfind("50/",0)==0);chk("souris relachee",p.silent());
 p.log.clear();click(87,130,0);chk("clic tres bref entendu",!p.log.empty());pump(200);
 // curseur velocite
 SendMessageW(ch,WM_LBUTTONDOWN,MK_LBUTTON,XY(400,782));for(int x=400;x<=560;x+=8){SendMessageW(ch,WM_MOUSEMOVE,MK_LBUTTON,XY(x,782));pump(15);}SendMessageW(ch,WM_LBUTTONUP,0,XY(560,782));pump(300);
 {double e=p.h.ed[3],g=p.e->getParamNormalized(3);printf("   velocite edition %g, controleur %g\n",e*126+1,g*126+1);chk("curseur transmis",fabs(e-g)<1e-9&&e>.7);}
 // MIDI learn note
 click(922,46);shot("learn1");click(87+0,210);shot("learn2");p.note(60,.8f);pump(150);p.note(60,0);pump(150);shot("learn3");
 // learn CC absolu sur Velocity, encodeur sur String delay
 click(480,770);for(int x:{40,41,43,46}){p.cc(21,x);pump(40);} click(150,770);for(int k=0;k<2;k++){p.cc(22,1);pump(40);} pump(100);shot("learn4");
 click(922,46);
 p.cc(21,127);pump(100);chk("CC21 appris (absolu) : velocite 127",fabs(p.outP-1)<1e-6);double s0=p.e->getParamNormalized(1);pump(100);s0=p.e->getParamNormalized(1);p.cc(22,3);pump(150);chk("CC22 appris (encodeur) : +3 ms",fabs(p.e->getParamNormalized(1)-s0-.03)<1e-6);
 p.log.clear();p.note(60,.25f);pump(250);p.note(60,0);pump(150);printf("   note 60 : %s\n",p.log.c_str());chk("note 60 apprise joue Dm",p.log.rfind("50/",0)==0);
 // vues
 click(377,46);shot("types");click(484,46);shot("var");click(590,46);shot("edit");click(270,46);
 // menu
 {std::thread k([&]{Sleep(900);FILE*f=fopen("touch_menu","w");fclose(f);for(int i=0;i<200;i++){Sleep(30);f=fopen("touch_menu","r");if(!f)break;fclose(f);}
   for(int i=0;i<2;i++){PostMessageW(ch,WM_KEYDOWN,VK_UP,0);Sleep(100);}PostMessageW(ch,WM_KEYDOWN,VK_RETURN,0);});
  SendMessageW(ch,WM_MOUSEMOVE,0,XY(760,46));SendMessageW(ch,WM_LBUTTONDOWN,MK_LBUTTON,XY(760,46));SendMessageW(ch,WM_LBUTTONUP,0,XY(760,46));k.join();pump(300);
  chk("menu : connexion directe activee",p.e->getParamNormalized(14)==1);}
 {ViewRect r(0,0,1536,990);SetWindowPos(w,0,0,0,1536,990,0);chk("redimensionnement",vw->onSize(&r)==kResultOk);shot("grand");vw->removed();vw->release();vw=p.e->createView(ViewType::kEditor);chk("reouverture",vw->attached(w,kPlatformTypeHWND)==kResultTrue);ch=GetWindow(w,GW_CHILD);shot("rouvert");}
 stopT=true;au.join();
 MemoryStream ms;chk("sauvegarde",p.c->getState(&ms)==kResultOk);int64 sz=0;ms.tell(&sz);printf("   %lld octets\n",(long long)sz);
 vw->removed();vw->release();DestroyWindow(w);
 P q;chk("2e instance",openP(q,f));int64 z;ms.seek(0,IBStream::kIBSeekSet,&z);chk("rechargement",q.c->setState(&ms)==kResultOk);q.run(2);q.log.clear();q.note(60,.25f);q.run(12);q.note(60,0);q.run(3);printf("   %s\n",q.log.c_str());chk("affectation et fondamentale conservees",q.log.rfind("50/127",0)==0||q.log.rfind("50/",0)==0);chk("parametre conserve",fabs(q.e->getParamNormalized(3)-1)<1e-6);
 ProcessSetup s2{kRealtime,kSample32,1024,96000};q.a->setProcessing(false);q.c->setActive(false);q.a->setupProcessing(s2);q.c->setActive(true);q.log.clear();q.run(2);q.note(60,.25f);q.run(30);q.note(60,0);q.run(3);chk("changement de frequence : etat garde",q.log.find("50/")!=std::string::npos);
 {MemoryStream bad((void*)"FCH1\xff\xff",6);chk("etat corrompu refuse",q.c->setState(&bad)!=kResultOk);}
 // connexion directe sans Fire
 {std::lock_guard<std::mutex>g(q.qm);q.qp.push_back({14,{0,1.0}});}q.run(5);Sleep(300);q.run(5);chk("connexion directe sans Fire : pas de blocage",true);
 // charge
 LARGE_INTEGER a,b,fr;QueryPerformanceFrequency(&fr);QueryPerformanceCounter(&a);srand(1);std::map<int,int>hh;for(int k=0;k<20000;k++){int n=54+rand()%64;if(n==58||n==109)continue;if(hh[n])q.note(n,0);else q.note(n,rand()%2?.25f:1);hh[n]^=1;if(rand()%2)q.run(1);}for(auto&x:hh)if(x.second)q.note(x.first,0);q.run(300);q.note(52,1);q.note(52,0);q.run(3);QueryPerformanceCounter(&b);chk("20000 evenements : rien de bloque",q.silent());printf("   %.1f us par bloc\n",1e6*(b.QuadPart-a.QuadPart)/fr.QuadPart/10300);
 closeP(q);closeP(p);f->release();((bool(*)())GetProcAddress(d,"ExitDll"))();chk("fermeture",FreeLibrary(d));
 printf("ECHECS %d\n",fails);return fails;}
