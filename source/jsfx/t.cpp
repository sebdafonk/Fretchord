#include "ysfx.h"
#include <cstdio>
#include <vector>
#include <string>
#include <map>
#include <cstring>
#include <unistd.h>
#include <cmath>
struct Ev{long t;int bus;std::vector<uint8_t>d;};
ysfx_t*fx; std::vector<Ev> out; long T=0; const int B=512; const double SR=48000; int fails=0; int play=0;
std::string menus; int menuret=0;
void lg(intptr_t,ysfx_log_level l,const char*m){printf("[%s] %s\n",ysfx_log_level_string(l),m);}
void in(std::vector<uint8_t>d,int ofs=0,int bus=0){ysfx_midi_event_t e{(uint32_t)bus,(uint32_t)ofs,(uint32_t)d.size(),d.data()};ysfx_send_midi(fx,&e);}
void run(int n=1){static float z[B];const float*i[1]={z};float*o[1]={z};while(n--){ysfx_time_info_t ti{};ti.tempo=120;ti.playback_state=play?ysfx_playback_playing:ysfx_playback_paused;ti.time_signature[0]=4;ti.time_signature[1]=4;ysfx_set_time_info(fx,&ti);ysfx_process_float(fx,i,o,0,0,B);ysfx_midi_event_t e;while(ysfx_receive_midi(fx,&e))out.push_back({T+(long)e.offset,(int)e.bus,{e.data,e.data+e.size}});T+=B;}}
std::string notes(bool on){std::string s;char b[64];for(auto&e:out)if(e.bus==0&&(e.d[0]&0xF0)==(on?0x90:0x80)){snprintf(b,64,"%d ",e.d[1]);s+=b;}return s;}
void chk(const char*n,std::string got,std::string exp){bool ok=got==exp;if(!ok)fails++;printf("%s %s : %s%s%s\n",ok?"OK ":"KO ",n,got.c_str(),ok?"":"   attendu ",ok?"":exp.c_str());}
void chkb(const char*n,bool ok){if(!ok)fails++;printf("%s %s\n",ok?"OK ":"KO ",n);}
void on(int n,int v=32,int o=0){in({0x90,(uint8_t)n,(uint8_t)v},o);} void off(int n,int o=0){in({0x80,(uint8_t)n,0},o);}
double var(const char*n){const char*S[]={"strum_dir","strum_ms","accent","vel_base","hold_mode","dur_pct","out_mode","octave"};for(int i=0;i<8;i++)if(!strcmp(S[i],n))return ysfx_slider_get_value(fx,i);auto p=ysfx_find_var(fx,n);return p?*p:-12345;}
double mem(int a){double v;ysfx_read_vmem(fx,a,&v,1);return v;}
bool balanced(){std::map<int,int>c;for(auto&e:out)if(e.bus==0){int k=(e.d[0]&15)*128+e.d[1];if((e.d[0]&0xF0)==0x90)c[k]++;if((e.d[0]&0xF0)==0x80)c[k]--;}for(auto&p:c)if(p.second)return false;return true;}
int W=1280,H=824;std::vector<uint8_t>px;
int mx=-1,my=-1,mb=0;double wh=0;
void gfx(){ysfx_gfx_update_mouse(fx,0,mx,my,mb,wh,0);wh=0;ysfx_gfx_run(fx);}
int32_t menu(void*,const char*s,int32_t,int32_t){menus=s;return menuret;}
void size(int w,int h){W=w;H=h;px.assign(w*h*4,0);ysfx_gfx_config_t g{};g.pixel_width=w;g.pixel_height=h;g.pixels=px.data();g.scale_factor=1;g.show_menu=menu;g.set_cursor=[](void*,int32_t){};g.get_drop_file=[](void*,int32_t)->const char*{return nullptr;};ysfx_gfx_setup(fx,&g);}
void shot(const char*f){gfx();gfx();FILE*o=fopen(f,"wb");fprintf(o,"P6 %d %d 255\n",W,H);for(int i=0;i<W*H;i++){uint8_t c[3]={px[i*4+2],px[i*4+1],px[i*4]};fwrite(c,1,3,o);}fclose(o);}
void down(int x,int y,int b=1){mx=x;my=y;mb=0;gfx();mb=b;gfx();run(1);} void up(){mb=0;gfx();run(1);} void click(int x,int y){down(x,y);run(4);up();run(25);}
int main(int c,char**v){
 auto cf=ysfx_config_new();ysfx_set_log_reporter(cf,lg);fx=ysfx_new(cf);
 if(!ysfx_load_file(fx,v[1],0)||!ysfx_compile(fx,0)){puts("COMPILATION KO");return 1;}
 ysfx_set_block_size(fx,B);ysfx_set_sample_rate(fx,SR);ysfx_set_midi_capacity(fx,1<<20,true);ysfx_init(fx);
 run(2);
 int nsx=0;for(auto&e:out)if(e.d[0]==0xF0){nsx++;chkb("SysEx sur bus 2 seulement",e.bus==1);printf("   %zu octets, commande %02X, longueur %d, fin %02X\n",e.d.size(),e.d[4],e.d[5]*128+e.d[6],e.d.back());bool ok=(size_t)(e.d[5]*128+e.d[6]+8)==e.d.size();for(size_t i=1;i+1<e.d.size();i++)if(e.d[i]>127)ok=false;chkb("SysEx valide",ok);if(e.d[4]==0x0E){FILE*f=fopen("oled.bin","wb");fwrite(e.d.data(),1,e.d.size(),f);fclose(f);}}
 chkb("2 SysEx au depart",nsx==2);
 out.clear();on(107);run(4);chk("fondamentale seule muette",notes(true),"");
 // Am7 : variation 2 = case 5
 on(78);off(78);run(2);out.clear();
 on(97,32,100);run(12);
 chk("Am7 case 5",notes(true),"45 52 55 60 64 69 ");
 {std::string s;char b[32];long p=-1;for(auto&e:out)if(e.bus==0&&e.d[0]==0x90){if(p>=0){snprintf(b,32,"%ld ",e.t-p);s+=b;}p=e.t;}chk("ecart 18 ms",s,"864 864 864 864 864 ");}
 {int vv=0;for(auto&e:out)if(e.bus==0&&e.d[0]==0x90)vv=e.d[2];chk("velocite normale",std::to_string(vv),"96");}
 chk("tenu : aucun arret",notes(false),"");
 off(97);run(2);chkb("relache : tout est eteint",balanced());off(107);run(1);
 out.clear();on(97,127);run(1);off(97);run(30);chk("appui bref : accord complet",notes(true),"45 52 55 60 64 69 ");chkb("puis eteint",balanced());
 {int vv=0;for(auto&e:out)if(e.bus==0&&e.d[0]==0x90)vv=e.d[2];chk("frappe forte = accent 1",std::to_string(vv),"121");}
 // changement pendant le strum
 out.clear();on(97);run(3);on(80);run(20);off(97);run(2);chkb("ancien pad relache : l'accord continue",!balanced());off(80);run(3);chkb("changement pendant un strum : rien de bloque",balanced());
 // tenuto
 out.clear();on(58);usleep(1000);off(58);run(1);chkb("tenuto",var("hold_mode")==1);on(97);run(20);off(97);run(20);chkb("tenuto : tient",!balanced());on(80);run(20);off(80);on(52);off(52);run(2);chkb("STOP = panique",balanced());
 out.clear();on(97);run(20);off(97);on(58);off(58);run(2);chkb("sortie de tenuto relache",balanced());
 // appui long temporaire
 on(56);run(1);chkb("accent 1 maintenu",var("accent")==1);usleep(400000);off(56);run(1);chkb("accent 1 revient",var("accent")==0);
 // staccato
 on(59);off(59);run(1);out.clear();on(97);run(80);chkb("staccato s'arrete seul",balanced());{long a=-1,b=-1;for(auto&e:out)if(e.bus==0&&e.d[1]==45){if(e.d[0]==0x90)a=e.t;else b=e.t;}chk("staccato 50% noire a 120 = 12000 ech.",std::to_string(b-a),"12000");}off(97);on(59);off(59);run(2);
 // strum haut, alterne
 on(55);off(55);run(1);out.clear();on(97);run(12);chk("strum haut",notes(true),"69 64 60 55 52 45 ");off(97);run(2);
 on(54);on(55);off(54);off(55);run(1);chkb("bas+haut = alterne",var("strum_dir")==2);out.clear();on(97);run(12);off(97);on(97);run(12);off(97);run(3);
 chk("alterne",notes(true).substr(0,36),"45 52 55 60 64 69 69 64 60 55 52 45 ");
 on(54);off(54);run(1);
 // bagues
 in({0xB0,16,3});in({0xB0,16,0x7F});run(1);chk("bague strum +3-1",std::to_string((int)var("strum_ms")),"20");
 in({0xB0,19,2});run(1);chkb("octave : 2 crans ne suffisent pas",var("octave")==0);in({0xB0,19,2});run(1);chkb("octave +1",var("octave")==1);out.clear();on(97);run(12);chk("octave +1",notes(true),"57 64 67 72 76 81 ");off(97);run(2);on(68);off(68);run(1);chkb("octave 0",var("octave")==0);
 // boutons inutiles et pads libres avales, autres messages passent
 out.clear();on(26);on(76);off(26);off(76);in({0xE0,0,64});in({0xC0,5});in({0xF0,1,2,3,0xF7});in({0x90,60,99},0,3);run(1);{std::string s;char b[32];for(auto&e:out)if(!(e.bus==1)){snprintf(b,32,"%d:%02X/%zu ",e.bus,e.d[0],e.d.size());s+=b;}chk("messages laisses passer",s,"0:E0/3 0:C0/2 0:F0/5 3:90/3 ");}
 // un canal par corde
 ysfx_slider_set_value(fx,6,1);out.clear();on(97);run(12);{std::string s;for(auto&e:out)if(e.bus==0&&(e.d[0]&0xF0)==0x90)s+=std::to_string((e.d[0]&15)+1)+" ";chk("1 canal par corde",s,"6 5 4 3 2 1 ");}off(97);run(2);chkb("eteint",balanced());ysfx_slider_set_value(fx,6,0);
 // doublon : A5-type unisson
 // USR vide
 out.clear();on(64);run(12);off(64);run(2);chk("USR vide : silence",notes(true),"");
 on(97);off(97);run(12);
 // tous les accords : comparaison avec le tableau Python
 {FILE*f=fopen("vt.txt","w");for(int r=0;r<12;r++)for(int t=0;t<24;t++){int n=(int)mem(10000+r*24+t);for(int k=0;k<n;k++){fprintf(f,"%d %d",r,t);for(int j=0;j<6;j++)fprintf(f," %d",(int)mem(1200+(r*24+t)*30+k*6+j));fprintf(f,"\n");}}fclose(f);}
 // interface
 size(1280,824);gfx();gfx();run(40);shot("jeu.ppm");
 click(700-0,130+80);run(1); // type rangee B
 out.clear();down(87,370);up();run(2);chk("clic fondamentale D (ligne corde D)",std::to_string((int)var("sel_root")),"2");
 down(87,130);run(20);chkb("clic type M joue",notes(true).size()>8);printf("   D : %s\n",notes(true).c_str());up();run(2);chkb("relache souris",balanced());
 // edition
 click(87,530);/*E*/ click(590,46);run(2);chkb("vue edition",var("ui_view")==3);
 click(1068,596-0+4);/*entre boutons*/ click(1149,596);run(1);{std::string s;for(int j=0;j<6;j++)s+=std::to_string((int)mem(19000+j))+" ";chk("tout effacer",s,"-99 -99 -99 -99 -99 -99 ");}
 click(87,530);click(87,450);click(223,370);shot("edition.ppm");{std::string s;for(int j=0;j<6;j++)s+=std::to_string((int)mem(19000+j))+" ";printf("   manche %s pos %g\n",s.c_str(),var("edit_pos"));}
 click(1068,549);run(1);chkb("enregistre USR",mem(10800+4*24)==0);
 click(270,46);out.clear();down(946,558);run(20);printf("   USR1 : %s\n",notes(true).c_str());chkb("USR joue",notes(true).size()>5);up();run(2);chkb("USR relache",balanced());shot("jeu2.ppm");
 click(377,46);click(87+136,210);run(1);click(908+37,178+4*62+20);run(1);/*palette rang 4 col 0 = 16 aug*/shot("types.ppm");printf("   pad m7 -> type %g\n",mem(10700+7));
 click(484,46);shot("var.ppm");
 // apprentissage
 click(270,46);menuret=2;down(87,130,4);printf("   menu: %s\n",menus.c_str());up();run(1);chkb("mode apprentissage",var("learn_fn")==21);shot("learn.ppm");on(76);off(76);run(1);chkb("note 76 apprise",mem(11200+76)==21&&mem(11200+80)==0);
 menuret=0;
 // sauvegarde / rechargement
 auto st=ysfx_save_state(fx);auto fx1=fx;fx=ysfx_new(cf);ysfx_load_file(fx,v[1],0);ysfx_compile(fx,0);ysfx_set_block_size(fx,B);ysfx_set_sample_rate(fx,SR);ysfx_set_midi_capacity(fx,1<<20,true);ysfx_init(fx);ysfx_load_state(fx,st);run(2);
 chkb("etat restaure",mem(11200+76)==21&&mem(10800+4*24)==0&&mem(10700+7)==16&&var("sel_root")==4);
 // clavier
 ysfx_slider_set_value(fx,9,1);out.clear();run(1);on(24,100);on(37,100);on(72,80);run(12);printf("   clavier C + C#2 (M7) : %s\n",notes(true).c_str());off(37);off(24);off(72);run(3);chkb("clavier eteint",balanced());
 int blk=0;for(auto&e:out)if(e.bus==1&&e.d[4]==0x65){blk++;}chkb("Fire eteint en quittant le mode",blk>=1);
 ysfx_slider_set_value(fx,9,2);run(1);chk("8x8 : coin bas gauche = E grave",std::to_string((int)mem(11200+36))+" "+std::to_string((int)mem(11200+52))+" "+std::to_string((int)mem(11200+60))+" "+std::to_string((int)mem(11200+76)),"13 1 33 21");
 // stress
 ysfx_slider_set_value(fx,9,0);run(1);out.clear();srand(1);int oo=0;std::map<int,int>h;for(int k=0;k<20000;k++){int n=54+rand()%64;if(n==58||n==109)continue;if(h[n]){off(n,oo=std::min(B-1,oo+rand()%60));h[n]=0;}else{on(n,rand()%2?32:127,oo=std::min(B-1,oo+rand()%60));h[n]=1;}if(rand()%2){run(1+rand()%4);oo=0;}}
 for(auto&p:h)if(p.second)off(p.first);run(400);if(var("hold_mode")==1){on(52);off(52);run(2);}on(52);off(52);run(2);chkb("20000 evenements aleatoires : aucune note bloquee",balanced());
 long lt=0;bool ord=true;for(auto&e:out){if(e.bus)continue;if(e.t<lt)ord=false;lt=e.t;}chkb("evenements dans l'ordre",ord);
 size(800,560);shot("petit.ppm");
 printf("ECHECS %d\n",fails);
}
