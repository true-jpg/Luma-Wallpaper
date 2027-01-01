"""Build the native Win64 executable with x86-64 Linux GCC and GNU binutils."""
from pathlib import Path
import re, subprocess, shlex
def run(command):
    subprocess.run(shlex.split(command), check=True)
dlls={}
for group in Path('win.h').read_text().split('// DLL ')[1:-1]:
    name, body = group.split('\n',1)
    dlls[name]=re.findall(r'\b(\w+)\(',body)
with open('imports.s','w') as f:
    def emit(s): print(s,file=f)
    emit('.text')
    for api in sum(dlls.values(),[]):
        emit(f'.global {api}\n{api}: jmp *addr_{api}(%rip)')
    emit('.section .idata$2,"aw"')
    for dll in dlls:
        emit(f'.long ilt_{dll}-0x400000,0,0,dll_{dll}-0x400000,iat_{dll}-0x400000')
    
    for tab in ['ilt','iat']:
        emit('.section .idata$4,"aw"' if tab=='ilt' else '.section .idata$5,"aw"')
        for dll,apis in dlls.items():
            emit(f'{tab}_{dll}:')
            for api in apis:
                if tab=='iat':emit(f'addr_{api}:')
                emit(f'.long fn_{api}-0x400000,0')
            emit('.quad 0')
    emit('.section .idata$6,"a"')
    for dll,apis in dlls.items():
        emit(f'dll_{dll}: .asciz "{dll}.dll"')
        for api in apis:
            emit(f'.balign 2\nfn_{api}: .short 0\n.asciz "{api}"')
    emit('.section .rdata,"a"\n.balign 16\n.global artwork\nartwork:')
    for i in range(4):
        assert Path(f'scene{i}.bin').stat().st_size==1280*720*4
        emit(f'.incbin "scene{i}.bin"')
    # Standard group-icon directory with a 32x32 BGRA bitmap.
    emit('.section .rsrc,"a"\n.balign 4\nres:')
    def directory(label,entries):
        emit(f'{label}: .zero 12\n.short 0,{len(entries)}')
        for key,dst,sub in entries:
            emit(f'.long {key}, {dst}-res+{0x80000000 if sub else 0}')
    directory('root',[(3,'icons',1),(14,'groups',1),(24,'manifests',1)])
    directory('icons',[(1,'iconLang',1)])
    directory('groups',[(1,'groupLang',1)])
    directory('manifests',[(1,'manifestLang',1)])
    directory('manifestLang',[(0,'xml',0)])
    directory('iconLang',[(0,'one',0)])
    directory('groupLang',[(0,'group',0)])
    emit('xml: .long xmlData-0x400000, xmlEnd-xmlData,65001,0')
    emit('one: .long ico-0x400000, endIcon-ico,0,0')
    emit('group: .long groupData-0x400000,20,0,0')
    emit('groupData: .short 0,1,1\n.byte 32,32,0,0\n.short 1,32\n.long endIcon-ico\n.short 1')
    emit('ico: .long 40,32,64\n.short 1,32\n.long 0,4096,0,0,0,0')
    for y in range(31,-1,-1):
        for x in range(32):
            a=x+y//2-12
            col=0xff101523
            if 6<=y<=25 and 0<=a<19 and a%7<5:
                col=[0xff918cff,0xff5dc7ff,0xff69edcc][a//7]
            emit(f'.long {col}')
    emit('.zero 128\nendIcon:')
    emit('.balign 4\nxmlData: .incbin "Luma.manifest"\nxmlEnd: .balign 4')
run('as imports.s -o imports.o')
run('gcc -c -std=c11 -O2 -Wall -Wextra -Wframe-larger-than=2800 -fno-ident -mno-red-zone -fno-asynchronous-unwind-tables -fno-unwind-tables -mabi=ms -fshort-wchar -fno-stack-protector -ffreestanding -fno-jump-tables -fpie -fno-strict-aliasing main.c -o main.o')
script = subprocess.check_output(['ld','-mi386pep','--verbose'],text=True).split('='*50)[1]
script = script.replace('*(.rdata)','*(.rdata) *(.rodata*)').replace('*(.data2)','*(.data2) *(.data.rel.ro.local)')
Path("layout.ld").write_text(script)
run('ld -T layout.ld -mi386pep --image-base 0x400000 --subsystem windows:6.1 -s -e start main.o imports.o -o Luma.exe')
