# genere le script du VST a partir de la source commune du JSFX
import subprocess,os
FC='/home/claude/fc'
s=open(FC+'/FretChord.jsfx').read()
def r(a,b,n=1):
    global s
    assert s.count(a)==n,(s.count(a),a); s=s.replace(a,b)
r("\nin_pin:none","slider15:fire_direct=0<0,1,1{No,Yes}>-Fire: direct connection\n\nin_pin:none")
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
r("function menu_note(x y w h fn) local(r)\n(\n","function menu_note(x y w h fn) local(r)\n(\n  g_lclick && inb(x,y,w,h) ? ( g_lclick = 0; push(2000+fn, 1); );\n")
r("function menu_cc(x y w h p) local(r)\n(\n","function menu_cc(x y w h p) local(r)\n(\n  g_lclick && inb(x,y,w,h) ? ( g_lclick = 0; push(3000+p+32, 1); );\n")
r("function knob(id x y w lab val lo hi cur) local(p v)\n(\n","function knob(id x y w lab val lo hi cur) local(p v)\n(\n  g_learn ? ( p = has_cc(id); p >= 0 ? sprintf(#kv, \"CC %d\", p) : strcpy(#kv, \"No CC\"); (learn_p&15) == id ? strcpy(#kv, \"...\"); val = #kv; );\n")
r("g_rclick = (mouse_cap&2) && !(g_cap&2);","""g_rclick = (mouse_cap&2) && !(g_cap&2);
g_lclick = 0;
g_learn && g_click && !(g_my < 80 && g_mx < 978) ? ( g_lclick = 1; g_click = 0; );""")
r('btn(670, 20, 270, 52, #gs, 15, 0, 1)','btn(664, 20, 196, 52, #gs, 15, 0, 1)')
r('gfx_x = cx_(670)','gfx_x = cx_(664)')
r("Resend display to Fire||Restore default MIDI assignments\",","Resend display to Fire||Restore default MIDI assignments||%sConnect to Fire directly|#%s\",")
r("""fire_bri>=80 ? "!" : "");""","""fire_bri>=80 ? "!" : "", fire_direct ? "!" : "",
    !fire_direct ? "Off: the Fire goes through your host" : vst_in && vst_out ? "Fire connected" : vst_in || vst_out ? "Fire partly connected: port in use elsewhere" : "Fire not found, or in use by another program");""")
r("r_ == 9 ? push(76,1);","r_ == 9 ? push(76,1);\n  r_ == 10 ? ( fire_direct = !fire_direct; slider_automate(fire_direct); );")
r('btn(956, 20, 110, 52, "Panic", 15, 0, 1) ? push(62,1);','''btn(870, 20, 104, 52, "MIDI Learn", 15, g_learn ? 3 : 0, g_learn ? 0 : 1) ? ( g_learn = !g_learn; push(2000,1); );
menu_note(984, 20, 84, 52, 62);
btn(984, 20, 84, 52, "Panic", 15, 0, 1) ? push(62,1);''')
r("    color(c_); rbox(x_, y_+11, w_, 58, r_);","    learn_fn == fn_ && ui_view != 3 ? gfx_set(1,1,1,1) : color(c_); rbox(x_, y_+11, w_, 58, r_);\n    sm_ = (ui_view==2 && i_<3) || (g_learn && ui_view!=3);")
r("txt(l_, x_+8, y_+(ui_view==2 && i_<3 ? 8 : 11), w_-16, ui_view==2 && i_<3 ? 44 : 58, 25, 0, 1);","txt(l_, x_+8, y_+(sm_ ? 8 : 11), w_-16, sm_ ? 44 : 58, 25, 0, 1);")
r("    ui_view == 2 && i_ < 3 ? (\n","""    g_learn && ui_view != 3 ? (
      n_l = has_note(fn_); n_l >= 0 ? sprintf(#gs, "Note %d", n_l) : strcpy(#gs, "No note");
      txt(learn_fn == fn_ ? "..." : #gs, x_+8, y_+46, w_-16, 18, 13, 1, 1);
    ) : ui_view == 2 && i_ < 3 ? (\n""")
r("""  clicked(28,580,836,44) ? push(2000,1);
) : (""","""  g_lclick && inb(28,580,836,44) ? ( g_lclick = 0; push(2000,1); );
  clicked(28,580,836,44) ? push(2000,1);
) : g_learn ? (
  ink(); rbox(28,580,836,44,8); ivory();
  txt(ui_view == 3 ? "MIDI Learn: go back to the Play view to assign your controller."
                   : "MIDI Learn: click a pad, a button or a slider here, then play it on your controller.", 44, 580, 804, 44, 16, 1, 1);
) : (""")
r("""    btn(908,478,48,46,"<",20,4,1) ? push(57,1);""","""    menu_note(908,478,48,46,57); menu_note(1180,478,48,46,58);
    btn(908,478,48,46,"<",20,4,1) ? push(57,1);""")
open('fretchord_vst.jsfx','w').write(s)
b=s.encode()
with open('script.h','w') as f:
    f.write('static const char kScript[] = {\n'+'\n'.join(','.join(str(x if x<128 else x-256) for x in b[i:i+40])+',' for i in range(0,len(b),40))+'0};\n')
