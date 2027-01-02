# genere le script du VST a partir de la source commune du JSFX
import subprocess,os
FC=os.path.join(os.path.dirname(os.path.abspath(__file__)),'jsfx')
s=open(FC+'/FretChord.jsfx').read()
def r(a,b,n=1):
    global s
    assert s.count(a)==n,(s.count(a),a); s=s.replace(a,b)
r(s[s.index("slider15:"):s.index("in_pin:none")],"slider15:fire_direct=0<0,1,1{No,Yes}>-Fire: direct connection\n\n")
# --- moteur : apprentissage CC automatique (absolu / encodeur)
r("learn_p = fn-3000; learn_fn = 0;","learn_p = fn-3000; learn_fn = 0; lc_cc = -1;")
r("      : learn_p > 0 ? (","""      : learn_p >= 32 ? (                            // deux valeurs identiques de suite : encodeur sans fin
        rx_pass = 0;
        m_rx[1] != lc_cc ? ( lc_cc = m_rx[1]; lc_n = 1; ) : (
          lc_n += 1;
          m_rx[2] == lc_v || lc_n >= 4 ? (
            rx_i = 0; loop(128, (m_mapc[rx_i]&15) == learn_p-32 ? m_mapc[rx_i] = 0; rx_i += 1; );
            m_mapc[lc_cc] = learn_p-32 + (m_rx[2] == lc_v ? 16 : 0); learn_p = 0; ui_dirty = 1;
          );
        );
        lc_v = m_rx[2];
      )
      : learn_p > 0 ? (""")
# --- interface
r("@init\n","@init\nskin_rgb <= 0 ? skin_rgb = 16755525;   // ambre\n")
r('sv = 1;\nfile_var(0, sv);','sv = (1 + skin_rgb)*(skin_light ? -1 : 1);   // negatif = aluminium clair ; meme taille qu\'avant : les projets de la 1.2 se rechargent\nfile_var(0, sv);\nskin_light = sv < 0; skin_rgb = abs(sv) > 1.5 ? abs(sv) - 1 : 16755525;')
# --- images : lues dans Contents/Resources, chemin ecrit par le plugin au chargement
r("// Images : 0/1","""function res_() (
//@RES@
);
function load_(slot n) (
  res_();
  strcat(#res, n==0 ? "caps1.png" : n==1 ? "caps2.png" : n==2 ? "mask1.png" : n==3 ? "mask2.png" : n==4 ? "knob.png" : n==5 ? "panel.png" : n==20 ? "keys1l.png" : n==21 ? "keys2l.png" : n==22 ? "knobl.png" : "panell.png");
  gfx_loadimg(slot, #res);
);
// Images : 0/1""")
r("gfx_loadimg(110, im_mask); gfx_loadimg(112, im_mask);","load_(110, im_mask); load_(112, im_mask);")
r("im_ok = 1; i_ = 0; loop(10,","""gfx_getimgdim(5, w_, h_g);
w_ < 1 && time_precise() > g_retry ? ( g_retry = time_precise()+2; i_ = 0; loop(10, load_(i_ < 6 ? i_ : i_+14, i_ < 6 ? i_ : i_+14); i_ += 1; ); g_lw = 0; g_lc = -1; );
im_ok = 1; i_ = 0; loop(10,""")
r('"Copy all the fretchord_*.png files next to the .jsfx file, then reload the plugin."','"Reinstall the whole FretChord.vst3 folder, including Contents/Resources."')
r("slider_automate(skin_rgb)","ui_dirty = 1",2); r("slider_automate(skin_light)","ui_dirty = 1")
# --- MIDI Learn
r("(\n  g_rclick && inb(x,y,w,h) ? (\n    g_rclick = 0; r = has_note(fn);","(\n  g_lclick && inb(x,y,w,h) ? ( g_lclick = 0; push(2000+fn, 1); );\n  g_rclick && inb(x,y,w,h) ? (\n    g_rclick = 0; r = has_note(fn);")
r("(\n  g_rclick && inb(x,y,w,h) ? (\n    g_rclick = 0; r = has_cc(p);","(\n  g_lclick && inb(x,y,w,h) ? ( g_lclick = 0; push(3000+p+32, 1); );\n  g_rclick && inb(x,y,w,h) ? (\n    g_rclick = 0; r = has_cc(p);")
r("  f = floor(p*60+0.5); gfx_a = 1;",'  g_learn ? ( a = has_cc(id); a >= 0 ? sprintf(#kv, "CC %d", a) : strcpy(#kv, "No CC"); learn_p > 0 && (learn_p&15) == id ? strcpy(#kv, "..."); val = #kv; );\n  f = floor(p*60+0.5); gfx_a = 1;')
r("g_pck = g_click; g_pop ? ( g_click = 0; g_rclick = 0; );      // un menu ouvert capte les clics","""g_pck = g_click; g_pop ? ( g_click = 0; g_rclick = 0; );      // un menu ouvert capte les clics
g_lclick = 0;
g_learn && g_click && !(g_my < 80 && (g_mx < 943 || g_mx > 1095)) ? ( g_lclick = 1; g_click = 0; );""")
# --- SL MK3 : le VST3 ouvre lui-meme le port InControl
r('color(4); txt("Turn it on with CONTROLLER > SL MK3 or right-click > MAPPING. Press InControl on the SL. In Reaper: input from both SL ports,", 40, 604, 1200, 24, 14, 1, 0);',
  'color(4); txt("Turn it on with CONTROLLER > SL MK3 or right-click > MAPPING, then press InControl on the SL. The plugin opens the InControl port itself:", 40, 604, 1200, 24, 14, 1, 0);')
r('txt("and the feedback MIDI bus of the plugin sent to the InControl output of the SL. Not yet tried on a real SL MK3.", 40, 628, 1200, 24, 14, 1, 0);',
  'txt("leave that port disabled in your host. The keys of the SL reach the plugin through the host, as any keyboard. Not yet tried on a real SL MK3.", 40, 628, 1200, 24, 14, 1, 0);')
# --- manuel
i=s.index('//<VISIONNEUSE'); s=s[:i]+s[s.index('//>\n',i)+4:]      # le VST ouvre le vrai PDF : voir View::menu
r(" : g_pop == 2 ? skin_palette() : g_pop == 3 ? man_view() : g_pop == 4 ? donate_view() : fire_help_view();"," : g_pop == 2 ? skin_palette() : fire_help_view();")
i=s.index('  r_ > 0 ? ( g_man'); s=s[:i]+'''  r_ > 0 ? ( gfx_showmenu(r_ == 2 ? "@fr" : "@en") == 1 ? gfx_showmenu("#The PDF could not be opened: see FretChord.vst3/Contents/Resources"); );\n'''+s[s.index('\n',i)+1:]
r('g_pop == 4, 1) ? ( g_pop = 4; g_pck = 0; );                      //@DONATE@','0, 1) ? ( gfx_showmenu("@ko") == 1 ? gfx_showmenu("#ko-fi.com/dafonk"); );')
# --- en-tete
r("key_(254+i_*103, 24, 95, 44,","key_(254+i_*95, 24, 88, 44,")
r('key_(676, 24, 170, 44, ctl_mode==0 ? "CONTROLLER: AKAI FIRE" : ctl_mode==1 ? "CONTROLLER: KEYBOARD" : ctl_mode==3 ? "CONTROLLER: SL MK3" : "CONTROLLER: 8x8 PADS", 12.5,','key_(640, 24, 148, 44, ctl_mode==0 ? "CONTROLLER: AKAI FIRE" : ctl_mode==1 ? "CONTROLLER: KEYBOARD" : ctl_mode==3 ? "CONTROLLER: SL MK3" : "CONTROLLER: 8x8 PADS", 12,')
r("Restore default MIDI assignments\",","Restore default MIDI assignments||%sConnect to Fire directly|#%s\",")
r('fire_bri>=80 ? "!" : "");','''fire_bri>=80 ? "!" : "", fire_direct ? "!" : "",
    !fire_direct ? "Off: the Fire goes through your host" : vst_in && vst_out ? "Fire connected" : vst_in || vst_out ? "Fire partly connected: port in use elsewhere" : "Fire not found, or in use by another program");''')
r("gfx_x = cx_(676);","gfx_x = cx_(640);")
r("  r_ == 9 ? push(77,1); r_ == 10 ? push(76,1);\n","  r_ == 9 ? push(77,1); r_ == 10 ? push(76,1);\n  r_ == 11 ? ( fire_direct = !fire_direct; slider_automate(fire_direct); );\n")
r('key_(854, 24, 66, 44, "SKIN"','key_(794, 24, 84, 44, "MIDI LEARN", 12, g_learn, 1) ? ( g_learn = !g_learn; push(2000,1); );\nkey_(884, 24, 56, 44, "SKIN"')
r('key_(928, 24, 72, 44, "PANIC"','menu_note(946, 24, 66, 44, 62);\nkey_(946, 24, 66, 44, "PANIC"')
# --- manche
r("    g_ty = ui_view==2 && i_<3 ? y_+4 : y_+8;","    learn_fn == fn_ && ui_view != 3 ? ( gfx_set(0.9,0.9,0.9,1); rbox(x_+3, y_+11, 98, 50, 7); c_ = 0; );\n    sm_ = (ui_view==2 && i_<3) || (g_learn && ui_view!=3);\n    g_ty = sm_ ? y_+4 : y_+8;")
r("mshade(); txt(l_, x_+8, g_ty+1.5, w_-16, ui_view==2 && i_<3 ? 44 : 56, 24, 0, 1);","c_ ? ( mshade(); txt(l_, x_+8, g_ty+1.5, w_-16, sm_ ? 44 : 56, 24, 0, 1); );")
r("mcolor(c_ == 4 ? 9 : c_); txt(l_, x_+8, g_ty, w_-16, ui_view==2 && i_<3 ? 44 : 56, 24, 0, 1);","c_ ? mcolor(c_ == 4 ? 9 : c_) : color(0); txt(l_, x_+8, g_ty, w_-16, sm_ ? 44 : 56, 24, 0, 1);")
r("    ui_view == 2 && i_ < 3 ? (\n      sprintf(","""    g_learn && ui_view != 3 ? (
      n_l = has_note(fn_); n_l >= 0 ? sprintf(#gs, "Note %d", n_l) : strcpy(#gs, "No note");
      learn_fn == fn_ ? color(0) : mcolor(9); txt(learn_fn == fn_ ? "..." : #gs, x_+8, y_+41, w_-16, 18, 12, 1, 1);
    ) : ui_view == 2 && i_ < 3 ? (
      sprintf(""")
r("  clicked(28,580,836,42) ? push(2000,1);\n) : (","""  g_lclick && inb(28,580,836,42) ? ( g_lclick = 0; push(2000,1); );
  clicked(28,580,836,42) ? push(2000,1);
) : g_learn ? (
  frame(28,580,836,40,6,8,7); color(3);
  txt(ui_view == 3 ? "MIDI Learn: go back to the Play view to assign your controller."
                   : "MIDI Learn: click a pad, a button or a knob here, then play it on your controller.", 44, 580, 804, 40, 15, 1, 1);
) : (""")
r('    key_(886,484,56,46,"<",20,0,1)','    menu_note(886,484,56,46,57); menu_note(1194,484,56,46,58);\n    key_(886,484,56,46,"<",20,0,1)')
open('fretchord_vst.jsfx','w').write(s)
b=s.encode()
with open('script.h','w') as f:
    f.write('static const char kScript[] = {\n'+'\n'.join(','.join(str(x if x<128 else x-256) for x in b[i:i+40])+',' for i in range(0,len(b),40))+'0};\n')
