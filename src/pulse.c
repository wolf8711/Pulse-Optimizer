#include "win.h"
#include "logic.h"

#define MB (1024ULL*1024)
#define GB (1024*MB)
#define WIDTH 950
#define HEIGHT 624
#define PAGE 5
#define MAXFILES 512
#define GAME 0
#define RAM 1
#define DISK 2
#define HELP 3
#define HOME 4
#define GAMES 5
#define EXCLUSIVE 0
#define FIT 1
#define INTEGER 2
#define PRIORITY 3
#define TOPMOST ((H)-1)
#define APP L"Pulse 64"
#define CLASSNAME L"Pulse64.main.1"
#define OVERLAY L"Pulse64.canvas.1"
#define COPY(to,from) lstrcpynW(to,from,COUNT(to))
typedef struct {H win;U pid;Q birth,work;int w,h;W title[144],name[96];} APPWIN;
typedef struct {W name[260];Q size,time,created;int chosen;} TEMP;
typedef struct {
 APPWIN game;
 H process,overlay,thumbnail;
 U oldPriority;
 int active,changed,position,top,boost,confirm,mode;
 RECT oldRect;
 MODE saved;
 Q deadline,start;
} SESSION;
static SESSION play;
static H mainwin,instance;
static U protectedGame;
static int page=HOME,offset[6],method=4,boost=1,hotStop,hotKeep,busy,hover,scale=100;
static int sw,sh,hz,cpu,history[50],samples;
static MEMORY mem;
static W gpu[128],notice[256],tempdir[270];
static APPWIN apps[128],game,background;
static int appCount,scanned,fileCount,more,chosenCount;
static TEMP files[MAXFILES];
static Q fileBytes,diskAvail;
static void repaint(void){if(mainwin)InvalidateRect(mainwin,0,0);}
static void status(S s){COPY(notice,s);repaint();}
static int ask(S s){return MessageBoxW(mainwin,s,APP,0x124)==6;}
static void warn(S s){MessageBoxW(mainwin,s,APP,0x30);}
static U mb(Q n){return (U)(n/MB);}
static void amount(W *out,Q n){
 if(n>=GB){Q t=(n*10+GB/2)/GB;wsprintfW(out,L"%u,%u ГБ",(U)(t/10),(U)(t%10));}
 else if(n>=MB)wsprintfW(out,L"%u МБ",mb(n));
 else wsprintfW(out,L"%u КБ",(U)((n+1023)/1024));
}
static int currentMode(MODE *m){
 *m=(MODE){.size=sizeof(MODE)};
 return EnumDisplaySettingsW(0,(U)-1,m);
}
static void display(void){
 MODE m;
 sw=GetSystemMetrics(0);sh=GetSystemMetrics(1);
 hz=currentMode(&m)?(int)m.hz:0;
}
static void graphics(void){
 DEV d={.size=sizeof(DEV)};
 COPY(gpu,L"Основной экран");
 for(U i=0;EnumDisplayDevicesW(0,i,&d,0);i++){
  if(d.info.state&4){COPY(gpu,d.info.text);break;}
 }
 display();
}
static void sample(void){
 static Q oldI,oldK,oldU;
 Q i,k,u;
 mem.size=sizeof(mem);
 GlobalMemoryStatusEx(&mem);
 if(GetSystemTimes(&i,&k,&u)){
  if(oldK&&k+u>oldK+oldU){
   cpu=cpuPercent(i-oldI,k-oldK,u-oldU);
   if(samples<COUNT(history))samples++;
   for(int a=1;a<COUNT(history);a++)history[a-1]=history[a];
   history[COUNT(history)-1]=cpu;
  }
  oldI=i;oldK=k;oldU=u;
 }
}
static Q born(H p){
 Q b,e,k,u;
 return GetProcessTimes(p,&b,&e,&k,&u)?b:0;
}
static int live(APPWIN *a){
 U id=0;
 return a->win&&IsWindow(a->win)&&GetWindowThreadProcessId(a->win,&id)&&id==a->pid;
}
static H verified(APPWIN *a,U extra){
 if(!live(a))return 0;
 H p=OpenProcess(0x1000|extra,0,a->pid);
 if(p&&a->birth&&born(p)==a->birth)return p;
 if(p)CloseHandle(p);
 return 0;
}
static int blocked(S name){
 return !lstrcmpiW(name,L"explorer.exe")||!lstrcmpiW(name,L"SystemSettings.exe")||
 !lstrcmpiW(name,L"ApplicationFrameHost.exe")||!lstrcmpiW(name,L"Taskmgr.exe")||
 !lstrcmpiW(name,L"ShellExperienceHost.exe")||!lstrcmpiW(name,L"SearchApp.exe")||
 !lstrcmpiW(name,L"TextInputHost.exe")||!lstrcmpiW(name,L"StartMenuExperienceHost.exe");
}
static int collect(H w,I unused){
 U pid=0,cloak=0;
 RECT r;
 if(appCount>=COUNT(apps))return 0;
 if(!IsWindowVisible(w)||!GetWindowThreadProcessId(w,&pid)||pid==GetCurrentProcessId()||
    (GetWindowLongW(w,-20)&0x80)||!GetClientRect(w,&r))return 1;
 DwmGetWindowAttribute(w,14,&cloak,4);
 if(cloak||(!IsIconic(w)&&(r.r<120||r.b<80)))return 1;
 APPWIN *a=apps+appCount;
 if(!GetWindowTextW(w,a->title,COUNT(a->title)))return 1;
 H p=OpenProcess(0x1000,0,pid);
 if(!p)return 1;
 W path[520];U len=COUNT(path);
 a->birth=born(p);
 if(!a->birth||!QueryFullProcessImageNameW(p,0,path,&len)){CloseHandle(p);return 1;}
 int at=len;
 while(at&&path[at-1]!='\\')at--;
 COPY(a->name,path+at);
 PMEM pm={.size=sizeof(PMEM)};
 a->work=K32GetProcessMemoryInfo(p,&pm,sizeof(pm))?pm.work:0;
 CloseHandle(p);
 if(blocked(a->name))return 1;
 if(page==RAM){
  if(pid==protectedGame||pid==game.pid||pid==play.game.pid)return 1;
  for(int j=0;j<appCount;j++)if(apps[j].pid==pid)return 1;
 }
 a->win=w;a->pid=pid;a->w=r.r;a->h=r.b;
 appCount++;
 return 1;
}
static void refreshApps(void){
 appCount=0;
 if(!live(&game))game=(APPWIN){0};
 EnumWindows(collect,0);
 if(page==RAM){
  for(int i=1;i<appCount;i++){
   APPWIN tmp=apps[i];int j=i;
   while(j>0&&apps[j-1].work<tmp.work){apps[j]=apps[j-1];j--;}
   apps[j]=tmp;
  }
 }
 APPWIN *sel=page==GAME?&game:&background;
 int keep=0;
 for(int j=0;j<appCount;j++)if(apps[j].win==sel->win&&apps[j].birth==sel->birth){*sel=apps[j];keep=1;}
 if(!keep)*sel=(APPWIN){0};
 offset[page]=0;
 repaint();
}
static void memoryAction(int closeIt){
 APPWIN a=background;
 if(!a.win||a.pid==protectedGame||a.pid==game.pid||a.pid==play.game.pid)return;
 W msg[460];
 wsprintfW(msg,closeIt?L"Попросить %s закрыть окно «%s»?\n\nСначала сохраните документы. Принудительного завершения не будет.":
 L"Сократить рабочий набор %s?\n\nПри возврате в приложение возможны задержки. Эффект временный.",a.name,a.title);
 if(!ask(msg))return;
 H p=verified(&a,closeIt?0:0x100);
 if(!p){warn(L"Окно закрыто или доступ запрещён.");refreshApps();return;}
 MEMORY before={.size=sizeof(MEMORY)};
 GlobalMemoryStatusEx(&before);
 int ok=closeIt?PostMessageW(a.win,16,0,0):K32EmptyWorkingSet(p);
 CloseHandle(p);
 if(!ok)status(L"Windows отклонила запрос. Выберите другое приложение.");
 else if(closeIt)status(L"Запрос отправлен. Проверьте, нет ли окна сохранения.");
 else{
  MEMORY after={.size=sizeof(MEMORY)};
  GlobalMemoryStatusEx(&after);
  wsprintfW(notice,L"Доступно ОЗУ до и после запроса     %u МБ   →   %u МБ",mb(before.avail),mb(after.avail));
  mem=after;
 }
 refreshApps();
}

static int tempPath(void){
 W folder[270];
 if(SHGetFolderPathW(0,0x1c,0,0,folder)||lstrlenW(folder)>245||folder[1]!=':'||folder[2]!='\\')return 0;
 lstrcatW(folder,L"\\Temp\\");
 U attr=GetFileAttributesW(folder);
 if(attr==~0u||!(attr&16)||(attr&0x400))return 0;
 if(tempdir[0]&&lstrcmpiW(tempdir,folder))return 0;
 COPY(tempdir,folder);
 return 1;
}
static void chooseFile(int i,int yes){
 TEMP *t=files+i;
 if(t->chosen==yes)return;
 t->chosen=yes;
 if(yes){chosenCount++;fileBytes+=t->size;}
 else{chosenCount--;fileBytes-=t->size;}
}
static int automaticTemp(S name){
 int n=lstrlenW(name);
 return n>4&&!lstrcmpiW(name+n-4,L".tmp");
}
static void scan(void){
 FT now;FILEINFO f;W pattern[280];
 fileCount=more=scanned=chosenCount=0;fileBytes=0;diskAvail=0;offset[DISK]=0;
 if(!tempPath()){status(L"Не удалось проверить локальную папку Temp.");return;}
 GetDiskFreeSpaceExW(tempdir,&diskAvail,0,0);
 COPY(pattern,tempdir);lstrcatW(pattern,L"*");
 GetSystemTimeAsFileTime(&now);
 H search=FindFirstFileW(pattern,&f);
 if(search==(H)-1){status(L"Папка пуста или недоступна.");return;}
 do{
  if(!eligible(&f,ticks(now))||lstrlenW(f.name)+lstrlenW(tempdir)>=259)continue;
  if(fileCount>=MAXFILES){more=1;break;}
  TEMP *t=files+fileCount++;
  COPY(t->name,f.name);t->time=ticks(f.write);t->created=ticks(f.created);t->size=bytes(&f);t->chosen=0;
  if(automaticTemp(t->name))chooseFile(fileCount-1,1);
 }while(FindNextFileW(search,&f));
 FindClose(search);scanned=1;
 status(more?L"Показаны первые 512 файлов. После очистки повторите поиск.":L"Проверена только папка AppData\\Local\\Temp без подпапок.");
}
static void clean(void){
 static W paths[260*MAXFILES+2];
 W size[48],msg[384];FT now;
 if(!chosenCount)return;
 amount(size,fileBytes);
 wsprintfW(msg,L"Переместить в корзину выбранные файлы?\n\nФайлов — %u, размер — %s. Если Windows предложит удалить их навсегда, нажмите «Нет».",chosenCount,size);
 if(!ask(msg))return;
 if(!tempPath()){status(L"Папка Temp изменилась. Очистка отменена.");return;}
 GetSystemTimeAsFileTime(&now);
 int n=0,accepted=0;
 for(int j=0;j<fileCount;j++){
  TEMP *t=files+j;FILEINFO f={0};
  if(!t->chosen)continue;
  lstrcpynW(paths+n,tempdir,260);lstrcatW(paths+n,t->name);
  if(!GetFileAttributesExW(paths+n,0,&f))continue;
  COPY(f.name,t->name);
  if(!eligible(&f,ticks(now))||ticks(f.write)!=t->time||ticks(f.created)!=t->created||bytes(&f)!=t->size)continue;
  n+=lstrlenW(paths+n)+1;accepted++;
 }
 if(!n){scan();status(L"Список изменился. Ничего не удалено.");return;}
 paths[n]=0;
 FILEOP op={.win=mainwin,.op=3,.from=paths,.flags=0x40|0x80|0x1000|0x2000};
 int skipped=chosenCount-accepted;
 int result=SHFileOperationW(&op);
 scan();
 if(result||op.aborted)status(L"Очистка отменена или часть файлов занята.");
 else{
  wsprintfW(notice,L"Передано в корзину   %u    •    Пропущено при проверке   %u",accepted,skipped);
  repaint();
 }
}
static void systemClean(void){
 W path[280];
 U n=GetSystemDirectoryW(path,260);
 if(!n||n>250)return;
 lstrcatW(path,L"\\cleanmgr.exe");
 if((I)ShellExecuteW(mainwin,L"open",path,0,0,1)<=32)warn(L"Средство очистки Windows недоступно.");
}
#include "renderer.h"
#include "session.h"
#include "booster.h"
#include "view.h"
#include "events.h"
