"""Compile each HLSL entry point independently with shaderc on the build host."""
import ctypes as c
from pathlib import Path
lib=c.CDLL('libshaderc.so.1')
P=c.c_void_p
S=c.c_char_p
I=c.c_int
def api(n,r,*args):
 f=getattr(lib,'shaderc_'+n)
 f.argtypes=args;f.restype=r
 return f
src=(Path(__file__).resolve().parents[1]/'render.hlsl').read_bytes()
compiler=api('compiler_initialize',P)()
o=api('compile_options_initialize',P)()
api('compile_options_set_source_language',None,P,I)(o,1)
for name in ['vs','flow','original','middle','pattern']:
 r=api('compile_into_spv',P,P,S,c.c_size_t,I,S,S,P)(compiler,src,len(src),0 if name=='vs' else 1,b'render.hlsl',name.encode(),o)
 status=api('result_get_compilation_status',I,P)(r)
 msg=api('result_get_error_message',S,P)(r).decode()
 if status:raise RuntimeError(msg)
 print('HLSL compiled:',name,api('result_get_length',c.c_size_t,P)(r))
 api('result_release',None,P)(r)
