# Remplace le script du VST3 1.2.1 : voir LISEZMOI.txt
import pefile,struct,subprocess,sys
f=sys.argv[1];d=bytearray(open(f,'rb').read());pe=pefile.PE(f);b=pe.OPTIONAL_HEADER.ImageBase
s=open(sys.argv[2],'rb').read();a,z=s.split(b'//@RES@');slot=b'strcpy(#res, "");'.ljust(2300);data=a+slot+z+b'\0'
last=pe.sections[-1];SA=pe.OPTIONAL_HEADER.SectionAlignment;FA=pe.OPTIONAL_HEADER.FileAlignment;up=lambda x,n:(x+n-1)//n*n
T=last.VirtualAddress+up(last.Misc_VirtualSize,SA);D=T+0x1000
gc='x86_64-w64-mingw32-'
subprocess.check_call([gc+'gcc','-c','-Os','-ffreestanding','-fno-stack-protector','-mno-stack-arg-probe','-fno-asynchronous-unwind-tables','-fno-builtin','-mcmodel=small','stub.c','-o','stub.o'])
open('l.ld','w').write(f'''SECTIONS{{ . = {hex(b+T)}; .t : {{ *(.text*) *(.rdata*) }} . = {hex(b+D)}; .d : {{ *(.data*) }} .b {hex(b+D+up(len(data),4096))} : {{ *(.bss*) *(COMMON) }} /DISCARD/ : {{ *(.comment) *(.note*) *(.ident) }} }}''')
subprocess.check_call([gc+'ld','-T','l.ld','--image-base','0','-e','entry','--defsym',f'__ImageBase={hex(b)}','--defsym','IMP_GMFN=0x218cf0a18','--defsym','IMP_WC=0x218cf0bd0','--defsym','IMP_LL=0x218cf0ab8','--defsym','IMP_GPA=0x218cf0a38','--defsym','menu0=0x218c23010','--defsym',f'script={hex(b+D)}','--defsym',f'slot={hex(b+D+len(a))}','stub.o','-o','stub.exe'])
subprocess.check_call([gc+'objcopy','-O','binary','-j','.t','stub.exe','stub.bin']);code=open('stub.bin','rb').read()
sym=dict((l.split()[2],(int(l.split()[0],16)&0xffffffff)|0x200000000) for l in subprocess.check_output([gc+'nm','stub.exe'],text=True).splitlines() if len(l.split())==3)
print('code',len(code),hex(sym['entry']),{k:hex(v) for k,v in sym.items() if k in('fill','script','slot')});assert len(code)<4096
print(subprocess.check_output([gc+'objdump','-r','stub.exe'],text=True)[-200:])
# deux sections de plus
raw=up(len(d),FA);d+=bytes(raw-len(d));h=last.get_file_offset()+40;assert not any(d[h:h+80]) and h+80<=pe.OPTIONAL_HEADER.SizeOfHeaders
bss=0x6000;c2=code.ljust(up(len(code),FA),b'\0');dv=up(len(data),4096)+bss;d2=data.ljust(up(len(data),FA),b'\0')
struct.pack_into('<8sIIIIIIHHI',d,h,b'.fctext',len(code),T,len(c2),raw,0,0,0,0,0x60000020)
struct.pack_into('<8sIIIIIIHHI',d,h+40,b'.fcdata',dv,D,len(d2),raw+len(c2),0,0,0,0,0xC0000040);d+=c2+d2
struct.pack_into('<H',d,pe.FILE_HEADER.get_file_offset()+2,len(pe.sections)+2)
struct.pack_into('<I',d,pe.OPTIONAL_HEADER.get_file_offset()+56,D+up(dv,SA))
site=0x218c26a2f;o=pe.get_offset_from_rva(site-b);assert d[o:o+3]==b'\x48\x8d\x3d'
d[o:o+7]=b'\xe8'+struct.pack('<i',sym['entry']-(site+5))+b'\x66\x90'
for a in(0x218c2478d,0x218c24a9a,0x218c24e9d,0x218c4893f):                 # les 4 endroits qui donnent l'adresse de View::menu
    o=pe.get_offset_from_rva(a-b);assert d[o:o+3]==b'\x48\x8d\x05' and a+7+struct.unpack_from('<i',d,o+3)[0]==0x218c23010
    struct.pack_into('<i',d,o+3,sym['menu1']-(a+7))
v=d.index(b'Instrument|Tools\x001.2.1\0')+17;d[v:v+5]=b'1.4.0'
# l'ancien script n'est plus lu : on l'efface
o=0x17e0e0;d[o:o+67571]=bytes(67571)
q=pefile.PE(data=bytes(d));q.OPTIONAL_HEADER.CheckSum=q.generate_checksum()
q.write(sys.argv[3])
