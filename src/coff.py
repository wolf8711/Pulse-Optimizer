import ctypes as c, re, sys, pathlib
p,s,i,u=c.c_void_p,c.c_char_p,c.c_int,c.c_uint
lib=c.CDLL('libLLVM.so.19.1')
def call(n,rt,*args):
 f=getattr(lib,'LLVM'+n);f.restype=rt;f.argtypes=args;return f
for name in ['TargetInfo','Target','TargetMC','AsmParser','AsmPrinter']:
 call('InitializeX86'+name,None)()
triple=b'x86_64-pc-windows-msvc'
m=call('ModuleCreateWithName',p,s)(b'pulse')
target=p();err=s()
assert not call('GetTargetFromTriple',i,s,p,p)(triple,c.byref(target),c.byref(err)),err.value
machine=call('CreateTargetMachine',p,p,s,s,s,i,i,i)(target,triple,b'generic',b'',2,0,0)
call('SetTarget',None,p,s)(m,triple)
def assemble(files):
 a='\n'.join(pathlib.Path(f).read_text() for f in files)
 a=re.sub(r'(?m)^\s*\.(?:size|type|ident|file|hidden|local)\s+.*$','',a)
 a=re.sub(r'(?m)^\s*\.section\s+\.note\..*$','',a)
 a=re.sub(r'(?m)^\s*\.section\s+\.(?:rodata|data.rel.ro).*$',r'.section .rdata,"dr"',a)
 a=re.sub(r'(?m)^\s*\.string\s+',r'\n.asciz ',a)
 a=re.sub(r'(?m)^\s*\.value\s+',r'\n.short ',a)
 a=re.sub(r'(?m)^\s*\.align\s+(\d+)',r'\n.balign \1',a)
 comm=r'(?m)^[ \t]*\.comm[ \t]+([^,]+),(\d+),(\d+)[ \t]*$'
 bss=''.join(f'.balign {align}\n{name}: .zero {size}\n' for name,size,align in re.findall(comm,a))
 a=re.sub(comm,'',a)+'\n.bss\n'+bss+'\n.text\n'
 return (a+'\n').encode()
a=assemble(sys.argv[2:])
pathlib.Path('combined.s').write_bytes(a)
call('SetModuleInlineAsm2',None,p,s,c.c_size_t)(m,a,len(a))
assert not call('TargetMachineEmitToFile',i,p,p,s,i,p)(machine,m,sys.argv[1].encode(),1,c.byref(err)),err.value
