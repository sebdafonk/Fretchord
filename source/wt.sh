export WINEDEBUG=-all WINEPREFIX=/root/.wfc DISPLAY=:77
pgrep -f "Xvfb :77" >/dev/null || (Xvfb :77 -screen 0 1600x1000x24 >/dev/null 2>&1 &) ; sleep 1
rm -f touch_* s_*.png
W="bash w.sh"
timeout 200 $W b/host.exe b/FretChord.vst3 > host.log 2>&1 &
H=$!
while kill -0 $H 2>/dev/null; do for f in touch_*; do [ -e "$f" ] && { import -window root s_${f#touch_}.png; rm -f $f; }; done; sleep .05; done
cat host.log
