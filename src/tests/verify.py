"""Re-link the tested assembly at the final section addresses and check PE contents."""
import subprocess as sp,re
from pathlib import Path
def run(*cmd):return sp.check_output(cmd).decode()
def symbols(obj):
 return {name:(int(addr,16),kind) for addr,kind,name in re.findall(r'(?m)^([a-f0-9]+) (\w) (\S+)$',run('nm',obj))}
pe='Pulse64.exe'
obj=symbols('app.obj')
elf=symbols('linux.o')
headers=run('objdump','-h',pe)
section={k:int(v,16) for k,v in re.findall(r'(?m)^\s*\d+\s+\.(\w+)\s+\w+\s+(\w+)',headers)}
opts=[]
for k,v in elf.items():
 assert obj[k]==v,(k,v,obj[k])
for name in Path('requested.txt').read_text().split():
 assert obj[name][1]=='t'
 opts.append('--defsym='+name+'='+hex(obj[name][0]+section['text']))
for name,s in [('text','text'),('data','data'),('bss','bss'),('rodata','rdata')]:
 opts.append('--section-start=.'+name+'='+hex(section[s]))
run('ld','-o','reference','-e','start',*opts,'linux.o')
def dump(obj,s):
 run('objcopy','-O','binary','-j','.'+s,obj,'part.bin')
 return Path('part.bin').read_bytes()
for name,s in [('text','text'),('data','data'),('rodata','rdata')]:
 a,b=dump('reference',name),dump(pe,s)
 d=[i for i,(l,r) in enumerate(zip(a,b)) if l!=r]
 if d:print(name,len(d),[hex(i) for i in d[:30]])
 assert b.startswith(a),name
 print('Matched',name,len(a),'bytes')
assert 'pei-x86-64' in headers
print('PASS: executable section and symbol comparison')
