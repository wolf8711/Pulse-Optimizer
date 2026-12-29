/* Linux test harness for the exact GCC assembly used by link.py, with mock Win32 calls. */
#include "../win.h"
#include "../logic.h"
#define SYS __attribute__((sysv_abi))
extern SYS int printf(const char*,...),fprintf(void*,const char*,...),fclose(void*);
extern SYS void *fopen(const char*,const char*);
extern SYS void exit(int) __attribute__((noreturn));
#define CHECK(c) do{if(!(c)){printf("FAILED line %d: %s\n",__LINE__,#c);exit(99);}}while(0)
extern void start(void);
#define M ((H)11)
#define G ((H)12)
#define R ((H)13)
#define O ((H)14)
static PROC fn,canvas;
static Q now=1000;
static int screen=1920,priority=32,changeFail,asked,denied,overlay,thumb,mask,trim,recycle,closed,oldFile=1,actual=1280;
#include "mode.h"
static H fg=G;
static void *svg;
static U brush,fgcolor,fontsize,bold;
static char *utf(S s){
 static char b[2200];int i=0;
 while(*s){
  W c=*s++;
  if(c<128)b[i++]=c;
  else if(c<2048){b[i++]=192|(c>>6);b[i++]=128|(c&63);}
  else{b[i++]=224|(c>>12);b[i++]=128|((c>>6)&63);b[i++]=128|(c&63);}
 }
 b[i]=0;return b;
}
static U rgb(U c){return (c>>16)|(c&0xff00)|((c&255)<<16);}
H CreateSolidBrush(U c){return (H)(I)(0x1000000+rgb(c));}
H CreateFontW(int s,int x,int y,int z,int weight,U a,U b,U c,U d,U e,U f,U g,U h,S n){fontsize=-s;bold=weight;return (H)(I)(0x2000000+weight*100-s);}
H SelectObject(H a,H b){
 I t=(I)b;
 if(t>=0x2000000){t-=0x2000000;fontsize=t%100;bold=t/100;}
 else if(t>=0x1000000)brush=t-0x1000000;
 return 0;
}
static void rect(int x,int y,int w,int h,int radius,U color){
 if(svg)fprintf(svg,"<rect x='%d' y='%d' width='%d' height='%d' rx='%d' fill='#%06x'/>\n",x,y,w,h,radius,color);
}
int FillRect(H a,const RECT*r,H br){rect(r->l,r->t,r->r-r->l,r->b-r->t,0,(U)(I)br-0x1000000);return 1;}
int RoundRect(H a,int x,int y,int r,int b,int w,int h){rect(x,y,r-x-1,b-y-1,w/2,brush);return 1;}
int Ellipse(H a,int x,int y,int r,int b){return RoundRect(a,x,y,r,b,r-x,b-y);}
U SetTextColor(H a,U c){fgcolor=rgb(c);return 0;}
static int diffFound;static int lx,ly,stroke;static U color;
H CreatePen(int n,int width,U c){stroke=width;color=rgb(c);return 0;}
int MoveToEx(H a,int x,int y,POINT*p){lx=x;ly=y;return 1;}
int LineTo(H a,int x,int y){if(svg)fprintf(svg,"<path d='M%d %d L%d %d' stroke='#%06x' stroke-width='%d' stroke-linecap='round'/>",lx,ly,x,y,color,stroke);return 1;}
int DrawTextW(H a,S s,int len,RECT*r,U f){
 if(!lstrcmpiW(s,L"Нет подтверждённых изменений"))mask++;
 if(!lstrcmpiW(s,L"Разница средних     +4,0 FPS"))diffFound=1;
 if(svg)fprintf(svg,"<text x='%d' y='%d' font-family='Open Sans' font-size='%u' font-weight='%u' fill='#%06x' text-anchor='%s'>%s</text>\n",f&1?(r->l+r->r)/2:f&2?r->r:r->l,(r->t+r->b)/2+(int)fontsize/3,fontsize,bold,fgcolor,f&1?"middle":f&2?"end":"start",utf(s));
 return 1;
}
int wsprintfW(W*out,S fmt,...){
 __builtin_ms_va_list args;__builtin_ms_va_start(args,fmt);W* dst=out;
 while(*fmt){
  W c=*fmt++;
  if(c!='%'){*dst++=c;continue;}
  c=*fmt++;
  if(c=='%')*dst++='%';
  else if(c=='u'){U v=__builtin_va_arg(args,U);W num[15];int j=0;do{num[j++]='0'+v%10;v/=10;}while(v);while(j)*dst++=num[--j];}
  else if(c=='s'){S x=__builtin_va_arg(args,S);while(*x)*dst++=*x++;}
  else CHECK(0);
 }
 *dst=0;__builtin_ms_va_end(args);return dst-out;
}
int lstrlenW(S s){int i=0;while(*s++)i++;return i;}
int lstrcmpiW(S a,S b){while(*a&&*a==*b)a++,b++;return *a-*b;}
W*lstrcpynW(W*d,S s,int n){W*t=d;while(*s&&--n)*t++=*s++;*t=0;return d;}
W*lstrcatW(W*d,S s){lstrcpynW(d+lstrlenW(d),s,500);return d;}
unsigned short RegisterClassExW(CLASS*c){if(!fn)fn=c->proc;else canvas=c->proc;return 1;}
H CreateWindowExW(U e,S cl,S name,U style,int x,int y,int w,int h,H p,H m,H i,void*a){
 if(!name){overlay=1;return O;}CHECK(w==950&&h==624);return M;
}
int GetSystemMetrics(int n){return n==0?screen:n==1?screen*9/16:1;}
int GetDeviceCaps(H a,int c){return 96;}
int EnumDisplayDevicesW(S a,U i,DEV*d,U f){d->info.state=4;lstrcpynW(d->info.text,L"Radeon RX 560 Series",128);return 1;}
int EnumDisplaySettingsW(S a,U i,MODE*m){
 CHECK(m->size==220);if(i>1&&i!=~0u)return 0;
 m->w=i==~0u?screen:i?1280:1920;m->h=m->w*9/16;m->hz=60;m->bits=32;return 1;
}
int ChangeDisplaySettingsW(MODE*m,U f){
 if(f==2)return 0;
 if(f==4&&changeFail)return -1;
 screen=m?m->w:1920;return 0;
}
int GetSystemTimes(Q*i,Q*k,Q*u){*i=now/2;*k=now*2/3;*u=now/3;return 1;}
int GlobalMemoryStatusEx(MEMORY*m){m->avail=3000ULL<<20;m->total=8ULL<<30;m->load=63;return 1;}
int EnumWindows(int(*cb)(H,I),I x){cb(G,x);cb(R,x);return 1;}
int IsWindowVisible(H w){return 1;}
int IsWindow(H w){return 1;}
U GetWindowThreadProcessId(H w,U*p){*p=(U)(I)w;return 1;}
int GetClientRect(H w,RECT*r){int a=w==M?950:w==G?actual:700;*r=(RECT){0,0,a,w==M?624:a*9/16};return 1;}
int GetWindowRect(H w,RECT*r){*r=(RECT){42,20,1338,779};return 1;}
int ClientToScreen(H w,POINT*p){*p=(POINT){screen==1920?50:0,screen==1920?51:0};return 1;}
H OpenProcess(U rights,int b,U pid){if(pid==12&&denyNice&&(rights&512))return 0;return (H)(I)pid;}
int GetProcessTimes(H p,Q*b,Q*e,Q*k,Q*u){*b=1;return 1;}
int GetWindowTextW(H w,W*str,int n){lstrcpynW(str,w==G?L"Rally Simulator":L"Браузер",n);return 1;}
int QueryFullProcessImageNameW(H p,U f,W*s,U*n){lstrcpynW(s,p==G?(library?L"D:\\steamapps\\common\\Rally\\Game.exe":other?L"D:\\Other\\Rally.exe":L"C:\\Game\\Rally.exe"):L"C:\\chrome.exe",*n);*n=lstrlenW(s);return 1;}
int K32GetProcessMemoryInfo(H p,PMEM*m,U n){m->work=713ULL<<20;return 1;}
int K32EmptyWorkingSet(H p){CHECK(p==R);trim++;return 1;}
int PostMessageW(H w,U m,I a,I b){CHECK(w==R&&m==16);closed++;return 1;}
U GetPriorityClass(H p){return p==R?normalBrowser:priority;}
int SetPriorityClass(H p,U c){if(p==R)normalBrowser=c;else {CHECK(p==G);priority=c;}return 1;}
int ShowWindow(H w,int n){return 1;}
int SetWindowPos(H w,H after,int x,int y,int a,int b,U flags){return 1;}
H GetForegroundWindow(void){return fg;}
int SetForegroundWindow(H w){fg=w;return 1;}
int DestroyWindow(H w){if(w==O)overlay=0;return 1;}
int DwmRegisterThumbnail(H dest,H src,H*t){CHECK(dest==O&&src==G);*t=O;thumb=1;return 0;}
int DwmUpdateThumbnailProperties(H t,THUMB*p){CHECK(p->visible&&p->client&&p->dest.r==1920);return 0;}
int DwmUnregisterThumbnail(H t){thumb=0;return 0;}
int MessageBoxW(H w,S msg,S title,U flags){if(flags==0x124){asked++;return denied?7:6;}printf("notice: %s\n",utf(msg));return 1;}
Q GetTickCount64(void){return now;}
I SetTimer(H w,I i,U t,void*p){return 1;}
int RegisterHotKey(H w,int id,U flags,U key){return 1;}
int SHGetFolderPathW(H w,int a,H b,U c,W*d){lstrcpynW(d,L"C:\\Test",260);return 0;}
U GetFileAttributesW(S path){return 16;}
void GetSystemTimeAsFileTime(FT*t){t->high=3000;t->low=0;}
static void file(FILEINFO*f){*f=(FILEINFO){.low=88123,.write={.high=100}};lstrcpynW(f->name,L"temp.tmp",260);}
static int fileIndex;
H FindFirstFileW(S path,FILEINFO*f){fileIndex=0;file(f);return G;}
int FindNextFileW(H h,FILEINFO*f){
 if(++fileIndex>2)return 0;
 file(f);lstrcpynW(f->name,fileIndex==1?L"trace.log":L"crash.dmp",260);return 1;
}
int GetFileAttributesExW(S path,int flags,void*data){
 CHECK(!lstrcmpiW(path,L"C:\\Test\\Temp\\temp.tmp"));file(data);if(oldFile==2)((FILEINFO*)data)->created.low=1;return oldFile;
}
int SHFileOperationW(FILEOP*op){CHECK(op->op==3&&(op->flags&64)&&op->from[lstrlenW(op->from)+1]==0&&!lstrcmpiW(op->from,L"C:\\Test\\Temp\\temp.tmp"));recycle++;return 0;}
static void draw(const char*s){
 if(s){svg=fopen(s,"w");fprintf(svg,"<svg xmlns='http://www.w3.org/2000/svg' width='950' height='624'>");}
 fn(M,15,0,0);
 if(svg){fprintf(svg,"</svg>");fclose(svg);svg=0;}
}
static void click(int x,int y){draw(0);fn(M,0x201,0,x+(y<<16));fn(M,0x202,0,x+(y<<16));draw(0);}
static void step(Q t){now+=t;fn(M,0x113,0,0);}
static void reset(void){CHECK(!overlay&&!thumb&&screen==1920&&priority==32);}
static char sampleA[]="time,GPU,FPS,99TH% FPS\r\n0,100,29,25\r\n1,96,31,20\r\n2,99,30,18\r\n3,90,30,18\r\n4,95,30,20\r\n5,99,N/A,20";
static char sampleB[]="GPU UTIL;FPS;99th% FPS\n92;34,5;28\n91;33,5;28\n99;34;22\n98;34;26\n96;34;21\n95;0;0";
static char mockData[1024];static int logIndex;
H CreateFileW(S path,U access,U share,H attr,U open,U flags,H tpl){CHECK(access==0x80000000&&open==3);return M;}
int GetFileSizeEx(H f,Q*s){*s=logIndex?sizeof(sampleB)-1:sizeof(sampleA)-1;return 1;}
int ReadFile(H f,H buf,U n,U *got,H state){for(U j=0;j<n;j++)((char*)buf)[j]=(logIndex?sampleB:sampleA)[j];*got=n;return 1;}
H HeapAlloc(H h,U flags,Q n){CHECK(n<1024);return mockData;}
#include "scenarios.h"
#include "render_test.h"
int GetMessageW(MSG*m,H w,U a,U b){
 if(videoRun)return simulateVideo(m);
 if(secondRun){
  CHECK(scheme==123&&!recoveryValue);
  fg=G;step(1800);CHECK(priority==32768&&scheme==0x8c5e7fda&&normalBrowser==32);
  fn(M,16,0,0);CHECK(scheme==123&&priority==32);
  printf("PASS: restore after interruption, persisted preferences, saved game detection and window close\n");return 0;
 }
 for(int i=0;i<50;i++)step(1000);
 checkMode();click(434,36);draw(0);click(140,268);draw("render.svg");click(829,211);draw("main.svg");
 denied=1;click(715,510);reset();denied=0;click(880,452);click(715,510);CHECK(priority==32&&screen==1280);fn(M,0x312,1,0);reset();click(880,452);
 changeFail=1;click(715,510);reset();changeFail=0;
 click(715,510);CHECK(overlay&&priority==32768&&screen==1280);step(15100);reset();
 click(715,510);CHECK(overlay);fn(M,0x312,2,0);step(16000);CHECK(screen==1280&&!overlay);fn(M,0x312,1,0);reset();
 click(715,510);canvas(O,0x201,0,0);CHECK(!overlay&&screen==1280);fg=R;step(2000);reset();
 click(780,261);click(715,510);CHECK(overlay&&thumb);canvas(O,0x201,0,0);reset();
 actual=960;click(600,303);click(715,510);CHECK(thumb);fn(M,0x312,1,0);reset();
 click(788,303);click(715,510);CHECK(priority==32768);fn(M,0x312,1,0);reset();
 click(530,35);click(155,260);draw("ram.svg");click(706,450);click(706,507);CHECK(trim==1&&closed==1);
 click(632,35);draw("disk.svg");
 int before=asked;denied=1;click(700,452);CHECK(asked==before+1&&!recycle);denied=0;
 click(126,266);click(700,452);CHECK(asked==before+1&&!recycle);
 click(126,266);oldFile=0;click(700,452);CHECK(!recycle);oldFile=2;click(700,452);CHECK(!recycle);oldFile=1;
 click(700,452);CHECK(recycle==1);
 printf("PASS: quick cleanup selects TMP only, cancel, deselect and stale file protection\n");
 click(723,35);draw("help.svg");click(122,325);click(351,246);logIndex=1;click(787,246);draw("compare.svg");CHECK(diffFound);
 CHECK(asked>=10);printf("PASS: game selection, cancel, rejected change, timeout, accept, hotkey, focus loss, DWM, integer, priority, RAM, WM_CLOSE, stale file, recycle, UI\n");
 return 0;
}
void ExitProcess(U c){exit(c);}
SYS int main(int argc,char **argv){
 if(argc>=3)videoRun=argc-2;
 if(argc==2){secondRun=1;PowerSetActiveScheme(0,&(GUID){0x8c5e7fda,0xe8bf,0x4a96,{0x9a,0x85,0xa6,0xe2,0x3a,0x8c,0x63,0x5c}});recoveryValue=123;}
 RECT r=fit(1280,720,1920,1080,0);CHECK(r.r==1920&&r.b==1080);
 r=fit(800,600,1920,1080,0);CHECK(r.l==240&&r.r==1680);
 r=fit(640,360,1920,1080,1);CHECK(r.r==1920);
 r=fit(1280,720,1920,1080,1);CHECK(r.r-r.l==1280);
 CHECK(!fit(0,0,1080,768,1).r&&cpuPercent(25,60,40)==75);
 FILEINFO f;file(&f);Q t=ticks(f.write)+7ULL*864000000000ULL;
 CHECK(eligible(&f,t)&&!eligible(&f,t-1));
 U flags[]={1,2,4,16,1024,4096};
 for(int i=0;i<6;i++){f.flags=flags[i];CHECK(!eligible(&f,t));}
 f.flags=0;lstrcpynW(f.name,L"save.dat",260);CHECK(!eligible(&f,t));
 lstrcpynW(f.name,L"..\\sample.log",260);CHECK(!eligible(&f,t));
 printf("PASS: scaling, load and cleanup filters\n");start();return 0;
}
