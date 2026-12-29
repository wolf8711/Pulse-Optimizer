"""Generate the PE icon and manifest resources for Pulse."""
import struct,math,pathlib
def icon(n):
 def point(x,y):
  def on_line(x1,y1,x2,y2):
   dx=x2-x1;dy=y2-y1
   t=min(1,max(0,((x-x1)*dx+(y-y1)*dy)/(dx*dx+dy*dy)))
   return (x-x1-t*dx)**2+(y-y1-t*dy)**2<1.6**2
  if max(abs(x-18)-7,0)**2+max(abs(y-18)-7,0)**2>11**2:return 0
  points=[(6,19),(12,19),(16,9),(21,27),(25,16),(31,16)]
  return 2 if any(on_line(*a,*b) for a,b in zip(points,points[1:])) else 1
 b=bytearray(struct.pack('<IiiHHIIiiII',40,n,2*n,1,32,0,n*n*4,0,0,0,0))
 mask=bytearray(n*((n+31)//32)*4)
 for j in range(n):
  for i in range(n):
   colors=[point((i+(u+.5)/4)*36/n,36-(j+(v+.5)/4)*36/n) for u in range(4) for v in range(4)]
   cnt=16-colors.count(0); dark=colors.count(2)
   if not cnt:mask[j*((n+31)//32)*4+i//8]|=128>>(i%8)
   b.extend([(a*(cnt-dark)+c*dark)//max(cnt,1) for a,c in zip([120,246,185],[14,32,20])]+[255*cnt//16])
 return bytes(b+mask)
manifest=b'''<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<assembly xmlns="urn:schemas-microsoft-com:asm.v1" manifestVersion="1.0">
<assemblyIdentity name="Pulse64.Desktop" processorArchitecture="amd64" version="3.1.0.0" type="win32"/>
<trustInfo xmlns="urn:schemas-microsoft-com:asm.v3"><security><requestedPrivileges>
<requestedExecutionLevel level="asInvoker" uiAccess="false"/>
</requestedPrivileges></security></trustInfo>
<compatibility xmlns="urn:schemas-microsoft-com:compatibility.v1"><application>
<supportedOS Id="{8e0f7a12-bfb3-4fe8-b9a5-48fd50a15a9a}"/>
</application></compatibility>
<application xmlns="urn:schemas-microsoft-com:asm.v3"><windowsSettings>
<dpiAware xmlns="http://schemas.microsoft.com/SMI/2005/WindowsSettings">true</dpiAware>
</windowsSettings></application></assembly>'''
sizes=[16,32,48,64]
icons={i+1:icon(n) for i,n in enumerate(sizes)}
group=struct.pack('<HHH',0,1,len(sizes))+b''.join(struct.pack('<BBBBHHIH',n,n,0,0,1,32,len(icons[i]),i) for i,n in enumerate(sizes,1))
tree={3:icons,14:{1:group},24:{1:manifest}}
asm=['.section .rdata,"dr"','.balign 8','.quad start','.section .rsrc,"dr"','root:']
def table(name,entries,level):
 if name!='root':asm.append(name+':')
 asm.extend(['.long 0,0,0','.short 0,'+str(len(entries))])
 for k in entries:asm.append(f'.long {k}, {name}_{k} - root + {2147483648 if level<2 else 0}')
 for k,v in entries.items():
  nxt=f'{name}_{k}'
  if level==0:table(nxt,v,1)
  elif level==1:table(nxt,{0:v},2)
  else:asm.extend([nxt+':','.rva bytes_'+nxt,f'.long {len(v)},0,0'])
table('root',tree,0)
for k,vs in tree.items():
 for i,data in vs.items():
  asm+=['.balign 4',f'bytes_root_{k}_{i}_0:']
  for pos in range(0,len(data),32):asm+=['.byte '+','.join(map(str,data[pos:pos+32]))]
pathlib.Path('res.s').write_text('\n'.join(asm)+'\n')
