import os,re,sys,subprocess,pathlib,json
from pathlib import Path
src=Path(__file__).resolve().parent
def run(*a):subprocess.run(a,check=True)
Path('shader.inc').write_text(json.dumps((src/'render.hlsl').read_text()))
run('gcc','-I.','-S','-mabi=ms','-fshort-wchar','-mno-red-zone','-fno-asynchronous-unwind-tables','-fno-stack-protector','-Os','-fno-ident','-fno-builtin','-fno-jump-tables','-fno-tree-switch-conversion','-fno-merge-constants','-maccumulate-outgoing-args','-fno-optimize-sibling-calls','-Wall','-Wextra','-Werror','-Wno-unused-parameter','-Wframe-larger-than=3000',src/'pulse.c','-o','app.s')
run(sys.executable,src/'resources.py')
asm=['.section .idata$2,"dw"']
libs=[l.split() for l in (src/'imports.txt').read_text().splitlines() if l.strip()]
for dll,*names in libs:
 asm+=['.rva ilt_'+dll,'.long 0,0','.rva dll_'+dll+', iat_'+dll]
for k,tag in [(4,'ilt'),(5,'iat')]:
 asm+=['.section .idata$%d,"dw"'%k,'.balign 8']
 for dll,*names in libs:
  asm+=[tag+'_'+dll+':']
  for f in names:
   asm+=[tag+'_'+f+': .rva sym_'+f,'.long 0']
  asm+=['.quad 0']
asm+=['.section .idata$6,"dw"']
for dll,*names in libs:
 asm+=[f'dll_{dll}: .asciz "{dll}.dll"']
 for f in names:asm+=['.balign 2',f'sym_{f}: .short 0',f'.asciz "{f}"']
asm+=['.text']
for dll,*names in libs:
 for f in names:asm+=[f'{f}: jmp *iat_{f}(%rip)']
Path('imp.s').write_text('\n'.join(asm)+'\n')
run(sys.executable,src/'coff.py','app.obj','app.s','imp.s',*(['res.s'] if Path('res.s').exists() else []))
run('ld','-mi386pep','--no-insert-timestamp','--subsystem','windows:6.1','-e','start','-s','--nxcompat','--dynamicbase','--high-entropy-va','--disable-auto-import','--disable-runtime-pseudo-reloc','--stack','2097152,65536','-o','Pulse64.exe','app.obj')
