#!/bin/zsh
# Render every screen on the Mac. Usage: sim/preview.sh OUTPUT_FOLDER
set -e
FW=${0:A:h:h}; OUT=${1:A}; mkdir -p $OUT/obj; LV=$FW/.pio/libdeps/field04/lvgl
export FWI=$FW/include LVI=$LV OUTI=$OUT
if [[ ! -f $OUT/obj/liblvgl.a ]]; then
  find $LV/src -name '*.c' | nl -w1 -s' ' | while read n f; do print -r -- "$n"$'\n'"$f"; done | tr '\n' '\0' | \
    xargs -0 -n2 -P 12 sh -c 'cc -O1 -w -DLV_CONF_INCLUDE_SIMPLE -I"$FWI" -I"$LVI" -c "$2" -o "$OUTI/obj/$1.o"' _
  ar rcs $OUT/obj/liblvgl.a $OUT/obj/*.o; rm $OUT/obj/*.o
fi
cc -O1 -Wall -Wno-deprecated-declarations -DLV_CONF_INCLUDE_SIMPLE -I$FW/include -I$LV $FW/sim/sim.c $FW/src/*.c $OUT/obj/liblvgl.a -lm -o $OUT/sim
cd $OUT && ./sim && python3 -I - <<'P'
import glob,struct,zlib
for f in glob.glob('*.raw'):
    d=open(f,'rb').read(); v=struct.unpack('<%dH'%(len(d)//2),d); rows=bytearray()
    for y in range(480):
        rows.append(0)
        for p in v[y*800:y*800+800]: rows+=bytes(((p>>11)*255//31,(p>>5&63)*255//63,(p&31)*255//31))
    c=lambda t,b: struct.pack('>I',len(b))+t+b+struct.pack('>I',zlib.crc32(t+b))
    open(f[:-3]+'png','wb').write(b'\x89PNG\r\n\x1a\n'+c(b'IHDR',struct.pack('>IIBBBBB',800,480,8,2,0,0,0))+c(b'IDAT',zlib.compress(bytes(rows)))+c(b'IEND',b''))
P
