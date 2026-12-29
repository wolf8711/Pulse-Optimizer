/* Windows Graphics Capture + Direct3D 11. All rendering stays on the window thread.
   Win64 COM ABI, no injection, no global screen capture. */
#define FX 4
#define CALL(o,index,...) ((int (*)(H,...))(*(void***)(o))[index])((o),##__VA_ARGS__)
#define VOIDCALL(o,index,...) ((void (*)(H,...))(*(void***)(o))[index])((o),##__VA_ARGS__)
#define CHECKHR(expr) do{hr=(expr);if(hr<0)goto done;}while(0)
typedef struct {U w,h,num,den,format,scan,scaling,samples,quality,usage,buffers;H win;U windowed,effect,flags;} SWAPDESC;
typedef struct {U w,h,mip,array,format,samples,quality,usage,bind,cpu,misc;} TEXDESC;
typedef struct {U filter,u,v,w;float bias;U aniso,compare;float border[4],minlod,maxlod;} SAMPLER;
typedef struct {float dx,dy,ox,oy;U in,out,generated,hud,demoFrame,pad[3];} PARAMS;
typedef struct {float x,y,w,h,nearZ,farZ;} VIEWPORT;
_Static_assert(sizeof(SWAPDESC)==72&&offsetof(SWAPDESC,win)==48&&sizeof(SAMPLER)==52&&sizeof(PARAMS)==48,"D3D layout");
static const GUID idItemInterop={0x3628e81b,0x3cac,0x4c60,{0xb7,0xf4,0x23,0xce,0x0e,0x0c,0x33,0x56}};
static const GUID idItem={0x79c3f95b,0x31f7,0x4ec2,{0xa4,0x64,0x63,0x2e,0xf5,0xd3,0x07,0x60}};
static const GUID idPool={0x589b103f,0x6bbc,0x5df5,{0xa9,0x91,0x02,0xe2,0x8b,0x3b,0x66,0xd5}};
static const GUID idAccess={0xa9b3d012,0x3df2,0x4ee3,{0xb8,0xd1,0x86,0x95,0xf4,0x57,0xd3,0xc1}};
static const GUID idTex={0x6f15aaf2,0xd208,0x4e89,{0x9a,0xb4,0x48,0x95,0x35,0xd3,0x4f,0x9c}};
static const GUID idDXGI={0x54ec77fa,0x1377,0x44e6,{0x8c,0x32,0x88,0xfd,0x5f,0x44,0xc8,0x4c}};
static const GUID idDXGI1={0x77db970f,0x6276,0x48ba,{0xba,0x28,0x07,0x01,0x43,0xb4,0x39,0x2c}};
static const GUID idClose={0x30d5a829,0x7fa4,0x4026,{0x83,0xbb,0xd7,0x5b,0xae,0x4e,0xa9,0x9e}};
static const GUID idDirect={0xa37624ab,0x8d5f,0x4650,{0x9d,0x3e,0x9e,0xae,0x3d,0x9b,0xc6,0x70}};
static const char program[]=
#include "shader.inc"
;
typedef struct {
 H device,ctx,swap,target,vs,ps,flow,mid,sampler,cb,tex[2],srv[2],field,fieldView,fieldTarget;
 H winrt,pool,session,item,pattern,demoTarget[2];int demo;Q nextDemo;
 POINT size;U box[6];VIEWPORT view,small;PARAMS params;
 int running,ro,timer,stage,index,seen,pending,shown,rateN,rateO,rateG;
 Q freq,start,last,due,rateTime,lastStamp;
} GPU;
static GPU fx;
static int x2=1,hud=1,hotFx,hotX,hotHud;
static W fxFailure[256],fxStats[160];
static void release(H obj){if(obj)CALL(obj,2);}
static void closeRT(H obj){
 H c=0;
 if(obj&&CALL(obj,0,&idClose,&c)>=0&&c){CALL(c,6);release(c);}
 release(obj);
}
static Q micros(void){
 Q q=0;QueryPerformanceCounter(&q);
 return (q/fx.freq)*1000000+(q%fx.freq)*1000000/fx.freq;
}
static void shutdownFx(void){
 fx.running=0;
 if(fx.timer)timeEndPeriod(1);
 closeRT(fx.session);closeRT(fx.pool);release(fx.item);release(fx.winrt);
 for(int j=0;j<2;j++){release(fx.demoTarget[j]);release(fx.srv[j]);release(fx.tex[j]);}
 release(fx.fieldView);release(fx.fieldTarget);release(fx.field);
 release(fx.pattern);release(fx.vs);release(fx.ps);release(fx.mid);release(fx.flow);
 release(fx.cb);release(fx.sampler);release(fx.target);
 release(fx.ctx);release(fx.swap);release(fx.device);
 if(fx.ro)RoUninitialize();
 fx=(GPU){0};
}
static int factory(S type,const GUID *id,H *result){
 H name=0;int hr=WindowsCreateString(type,lstrlenW(type),&name);
 if(hr<0)return hr;
 hr=RoGetActivationFactory(name,id,result);
 WindowsDeleteString(name);return hr;
}
static int shader(const char *entry,int vertex,H *dst){
 H blob=0,errors=0;
 int hr=D3DCompile(program,sizeof(program)-1,0,0,0,entry,vertex?"vs_5_0":"ps_5_0",0x8000,0,&blob,&errors);
 release(errors);
 if(hr>=0&&blob){
  H data=((H(*)(H))(*(void***)blob)[3])(blob);
  Q size=((Q(*)(H))(*(void***)blob)[4])(blob);
  hr=CALL(fx.device,vertex?12:15,data,size,(H)0,dst);
 }
 release(blob);return hr;
}
static int captureArea(void){
 RECT bounds;POINT pt={0};
 int w=play.game.w,h=play.game.h;
 if(!ClientToScreen(play.game.win,&pt))return 0;
 if(DwmGetWindowAttribute(play.game.win,9,&bounds,sizeof(bounds))<0||
  bounds.r-bounds.l!=fx.size.x||bounds.b-bounds.t!=fx.size.y){
  if(!GetWindowRect(play.game.win,&bounds))return 0;
 }
 int x=pt.x-bounds.l,y=pt.y-bounds.t;
 if(fx.size.x==w)x=0;
 if(fx.size.y==h)y=0;
 if(x<0||y<0||x+w>fx.size.x||y+h>fx.size.y)return 0;
 fx.box[0]=x;fx.box[1]=y;fx.box[3]=x+w;fx.box[4]=y+h;fx.box[5]=1;
 return 1;
}
// Shared by the real renderer and the off-screen Direct3D WARP test.
static int initPipeline(U w,U h){
 int hr=0;
 fx.stage=3;
 CHECKHR(shader("vs",1,&fx.vs));
 CHECKHR(shader("original",0,&fx.ps));
 CHECKHR(shader("flow",0,&fx.flow));
 CHECKHR(shader("middle",0,&fx.mid));
 if(fx.demo)CHECKHR(shader("pattern",0,&fx.pattern));
 fx.stage=4;
 SAMPLER sampler={.filter=0x15,.u=3,.v=3,.w=3,.aniso=1,.compare=1,.maxlod=1};
 CHECKHR(CALL(fx.device,23,&sampler,&fx.sampler));
 U cbd[]={sizeof(PARAMS),0,4,0,0,0};
 CHECKHR(CALL(fx.device,3,cbd,(H)0,&fx.cb));
 TEXDESC t={w,h,1,1,87,1,0,0,fx.demo?40:8,0,0};
 for(int j=0;j<2;j++){
  CHECKHR(CALL(fx.device,5,&t,(H)0,&fx.tex[j]));
  if(fx.demo)CHECKHR(CALL(fx.device,9,fx.tex[j],(H)0,&fx.demoTarget[j]));
  CHECKHR(CALL(fx.device,7,fx.tex[j],(H)0,&fx.srv[j]));
 }
 t.w=(w+7)/8;t.h=(h+7)/8;t.format=10;t.bind=8|32;
 CHECKHR(CALL(fx.device,5,&t,(H)0,&fx.field));
 CHECKHR(CALL(fx.device,7,fx.field,(H)0,&fx.fieldView));
 CHECKHR(CALL(fx.device,9,fx.field,(H)0,&fx.fieldTarget));
 VOIDCALL(fx.ctx,24,4);
 VOIDCALL(fx.ctx,11,fx.vs,(H)0,0);
 VOIDCALL(fx.ctx,10,0,1,&fx.sampler);
 VOIDCALL(fx.ctx,16,0,1,&fx.cb);
done:
 return hr;
}
static int initFx(void){
 H d=0,d1=0,inspect=0,back=0,inter=0,pools=0;
 U level=0xb000,w=play.game.w,h=play.game.h;
 int hr=0;
 fxFailure[0]=0;fxStats[0]=0;
 SWAPDESC desc={.w=sw,.h=sh,.format=87,.samples=1,.usage=32,.buffers=2,.win=play.overlay,.windowed=1,.effect=4};
 RECT rect=fit(w,h,sw,sh,0);
 fx.view=(VIEWPORT){rect.l,rect.t,rect.r-rect.l,rect.b-rect.t,0,1};
 fx.small=(VIEWPORT){0,0,(w+7)/8,(h+7)/8,0,1};
 fx.params=(PARAMS){1.0f/w,1.0f/h,rect.l,rect.t,0,0,0,hud,0,{0}};
 fx.stage=1;
 if(!fx.demo){CHECKHR(RoInitialize(0));fx.ro=1;}
 CHECKHR(D3D11CreateDeviceAndSwapChain(0,1,0,32,&level,1,7,&desc,&fx.swap,&fx.device,0,&fx.ctx));
 CHECKHR(CALL(fx.swap,9,0,&idTex,&back));
 CHECKHR(CALL(fx.device,9,back,(H)0,&fx.target));
 CHECKHR(CALL(fx.device,0,&idDXGI,&d));
 if(CALL(fx.device,0,&idDXGI1,&d1)>=0&&d1)CALL(d1,12,1);
 if(!fx.demo){
 fx.stage=2;
 CHECKHR(CreateDirect3D11DeviceFromDXGIDevice(d,&inspect));
 CHECKHR(CALL(inspect,0,&idDirect,&fx.winrt));
 CHECKHR(factory(L"Windows.Graphics.Capture.GraphicsCaptureItem",&idItemInterop,&inter));
 CHECKHR(CALL(inter,3,play.game.win,&idItem,&fx.item));
 CHECKHR(CALL(fx.item,7,&fx.size));
 if(!captureArea()){hr=(int)0x80070057;goto done;}
 CHECKHR(factory(L"Windows.Graphics.Capture.Direct3D11CaptureFramePool",&idPool,&pools));
 Q dimensions=(U)fx.size.x|((Q)(U)fx.size.y<<32);
 CHECKHR(CALL(pools,6,fx.winrt,87,2,dimensions,&fx.pool));
 CHECKHR(CALL(fx.pool,10,fx.item,&fx.session));
 }
 CHECKHR(initPipeline(w,h));
 fx.stage=5;
 if(!fx.demo)CHECKHR(CALL(fx.session,6));
 if(!QueryPerformanceFrequency(&fx.freq)||!fx.freq){hr=-1;goto done;}
 fx.running=1;fx.timer=!timeBeginPeriod(1);
 fx.rateTime=fx.start=micros();play.start=GetTickCount64();
done:
 release(inter);release(pools);release(inspect);release(d);release(d1);release(back);
 if(hr<0)wsprintfW(fxFailure,L"Рендер недоступен. Этап %u, код %08X.\n1 — Direct3D, 2 — окно, 3 — шейдер, 4 — память GPU, 5 — захват.\nПопробуйте обычный оконный режим или «Вписать».",fx.stage,(U)hr);
 return hr>=0;
}
static int takeFrame(Q *stamp){
 H f=0,s=0,a=0,t=0;
 POINT extent={0};int hr=0;
 for(int k=0;k<2;k++){
  H next=0;
  CHECKHR(CALL(fx.pool,7,&next));
  if(!next)break;
  closeRT(f);f=next;
 }
 if(!f)return 0;
 CHECKHR(CALL(f,8,&extent));
 if(extent.x!=fx.size.x||extent.y!=fx.size.y){hr=-1;goto done;}
 CHECKHR(CALL(f,7,stamp));
 if(*stamp&&*stamp==fx.lastStamp){closeRT(f);return 0;}
 CHECKHR(CALL(f,6,&s));
 CHECKHR(CALL(s,0,&idAccess,&a));
 CHECKHR(CALL(a,3,&idTex,&t));
 TEXDESC desc={0};VOIDCALL(t,10,&desc);
 if(desc.w<fx.box[3]||desc.h<fx.box[4]||desc.format!=87){hr=-1;goto done;}
 fx.index^=1;
 VOIDCALL(fx.ctx,46,fx.tex[fx.index],0,0,0,0,t,0,fx.box);
done:
 release(t);release(a);release(s);closeRT(f);
 return hr<0?-1:1;
}
static void drawPass(H target,H ps,VIEWPORT *view,int useField){
 H src[]={fx.srv[fx.index^1],fx.srv[fx.index],useField?fx.fieldView:0};
 H off[]={0,0,0};
 VOIDCALL(fx.ctx,33,1,&target,(H)0);
 VOIDCALL(fx.ctx,44,1,view);
 if(ps!=fx.pattern)VOIDCALL(fx.ctx,8,0,3,src);
 VOIDCALL(fx.ctx,9,ps,(H)0,0);
 VOIDCALL(fx.ctx,13,3,0);
 VOIDCALL(fx.ctx,8,0,3,off);
 VOIDCALL(fx.ctx,33,0,(H)0,(H)0);
}
static int submit(int mid){
 float black[]={0,0,0,1};
 fx.params.hud=hud;
 VOIDCALL(fx.ctx,48,fx.cb,0,(H)0,&fx.params,0,0);
 if(mid)drawPass(fx.fieldTarget,fx.flow,&fx.small,0);
 VOIDCALL(fx.ctx,50,fx.target,black);
 drawPass(fx.target,mid?fx.mid:fx.ps,&fx.view,mid);
 if(!fx.shown){
  SetWindowPos(play.overlay,TOPMOST,0,0,0,0,fx.demo?0x43:0x53);fx.shown=1;
  if(fx.demo)SetForegroundWindow(play.overlay);
 }
 int hr=CALL(fx.swap,8,1,0);
 if(hr!=0)return 0;
 fx.rateO++;if(mid)fx.rateG++;
 return 1;
}
static void updateRates(Q now){
 Q span=now-fx.rateTime;
 if(span<1000000)return;
 fx.params.in=(fx.rateN*1000000ULL+span/2)/span;
 fx.params.out=(fx.rateO*1000000ULL+span/2)/span;
 fx.params.generated=(fx.rateG*1000000ULL+span/2)/span;
 wsprintfW(fxStats,L"Последняя секунда   •   IN %u    OUT %u    FG %u",fx.params.in,fx.params.out,fx.params.generated);
 fx.rateN=fx.rateO=fx.rateG=0;fx.rateTime=now;
}
// Return 0 when a frame is submitted, 1 while waiting, -1 on loss of capture.
static int renderStep(void){
 Q now=micros(),stamp=0;
 updateRates(now);
 if(fx.pending){
  if(now<fx.due)return 1;
  fx.pending=0;return submit(0)?0:-1;
 }
 int ready=0;
 if(fx.demo){
  if(now<fx.nextDemo)return 1;
  Q period=(now-fx.start)*30/1000000;
  fx.nextDemo=fx.start+((period+1)*1000000+29)/30;
  fx.params.demoFrame=(U)period;fx.index^=1;
  VOIDCALL(fx.ctx,48,fx.cb,0,(H)0,&fx.params,0,0);
  VIEWPORT iv={0,0,play.game.w,play.game.h,0,1};
  drawPass(fx.demoTarget[fx.index],fx.pattern,&iv,0);
  stamp=now*10;ready=1;
 }else ready=takeFrame(&stamp);
 if(ready<0)return -1;
 if(!ready)return now-(fx.seen?fx.last:fx.start)>5000000?-1:1;
 Q interval=fx.seen&&stamp>fx.lastStamp?(stamp-fx.lastStamp)/10:now-fx.last;
 fx.lastStamp=stamp;fx.last=now;fx.rateN++;
 int mid=x2&&fx.seen&&interval>0&&interval<125000;
 fx.seen=1;
 if(mid){fx.pending=1;fx.due=now+interval/2;}
 return submit(mid)?0:-1;
}
#undef CHECKHR
