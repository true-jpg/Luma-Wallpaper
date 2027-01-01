import subprocess,re
from pathlib import Path
src=Path('states.c').read_text()
apis=re.findall(r'\b(\w+)\(',Path('win.h').read_text().split('// DLL kernel32')[1])
Path('stubs.s').write_text('.text\n'+''.join('.globl '+a+'\n'+a+': xor %eax,%eax\nret\n' for a in apis if not re.search(r'^\w+ '+a+r'\(',src,re.M))+'.section .note.GNU-stack,"",@progbits\n')
subprocess.run('gcc -O1 -g -fsanitize=address,undefined -fshort-wchar states.c stubs.s -o states'.split(),check=True)
subprocess.run(['./states'],check=True)
