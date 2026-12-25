exec env -i HOME=/root PATH="$PATH" DISPLAY="$DISPLAY" WINEDEBUG=-all WINEPREFIX=/root/.wfc /usr/lib/wine/wine64 "$@"
