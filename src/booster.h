/* Game mode has a process lifetime. The independent scaler has a window lifetime. */
#define MAXSAVED 10
#define KEY ((H)(I)-2147483647)
#define PREF L"Software\\Pulse64\\GameMode2"
#define POWER 1
#define NICE 2
#define QUIET 4
#define AUTO 8
#define DEFAULTS (POWER|NICE|QUIET|AUTO)
typedef struct {H handle;U pid;} BROWSER;
typedef struct {
 int on,plan,raised,count,autoStart; Q since;
 H process; U priority;W name[96];
 BROWSER bg[24];
} BOOSTER;
static BOOSTER mode;
static W saved[MAXSAVED][520];
static int totalSaved,hotBind;
static U flags=DEFAULTS;
static Q ignoreBirth;static U ignorePid;
static GUID recovery;
static int pending;
static const GUID fastPlan={0x8c5e7fda,0xe8bf,0x4a96,{0x9a,0x85,0xa6,0xe2,0x3a,0x8c,0x63,0x5c}};
static int equals(const GUID *p,const GUID *q){
 for(int i=0;i<16;i++)if(((const unsigned char*)p)[i]!=((const unsigned char*)q)[i])return 0;
 return 1;
}
static int readVal(S key,void *out,U size){
 U n=size;
 return !RegGetValueW(KEY,PREF,key,8,0,out,&n)&&n==size;
}
static int writeVal(S key,const void *value,U size){return RegSetKeyValueW(KEY,PREF,key,3,value,size)==0;}
static int activePlan(GUID *out){
 GUID *ptr=0;
 if(PowerGetActiveScheme(0,&ptr)||!ptr)return 0;
 *out=*ptr;LocalFree(ptr);return 1;
}
static int restorePower(void){
 if(!pending)return 1;
 GUID active,clear={0};
 if(!activePlan(&active))return 0;
 if(equals(&active,&fastPlan)&&PowerSetActiveScheme(0,&recovery))return 0;
 pending=!writeVal(L"RestorePlan",&clear,sizeof(clear));
 return !pending;
}
static int powerUp(void){
 unsigned char battery[12]={0};
 if(GetSystemPowerStatus(battery)&&battery[0]==0)return -2;
 GUID old;
 if(!restorePower()||!activePlan(&old))return -1;
 if(equals(&old,&fastPlan))return 2;
 if(!writeVal(L"RestorePlan",&old,sizeof(old)))return -1;
 recovery=old;pending=1;
 if(PowerSetActiveScheme(0,&fastPlan)){restorePower();return -1;}
 return 1;
}
static S filename(S path){
 S f=path;
 for(;*path;path++)if(*path=='\\'||*path=='/')f=path+1;
 return f;
}
static int browserName(S s){
 return !lstrcmpiW(s,L"firefox.exe")||!lstrcmpiW(s,L"chrome.exe")||!lstrcmpiW(s,L"msedge.exe")||
 !lstrcmpiW(s,L"opera.exe")||!lstrcmpiW(s,L"brave.exe")||!lstrcmpiW(s,L"vivaldi.exe")||!lstrcmpiW(s,L"browser.exe");
}
static int allowGame(S path){
 S s=filename(path);int n=lstrlenW(s);
 return n>4&&!lstrcmpiW(s+n-4,L".exe")&&!blocked(s)&&!browserName(s)&&
 lstrcmpiW(s,L"Pulse64.exe")&&lstrcmpiW(s,L"steam.exe")&&lstrcmpiW(s,L"EpicGamesLauncher.exe")&&
 lstrcmpiW(s,L"steamwebhelper.exe")&&lstrcmpiW(s,L"GalaxyClient.exe")&&lstrcmpiW(s,L"RadeonSoftware.exe");
}
static int findSaved(S path){
 for(int i=0;i<totalSaved;i++)if(!lstrcmpiW(saved[i],path))return i;
 return -1;
}
static void loadPrefs(void){
 U bits=0;GUID zero={0};
 if(readVal(L"Settings",&bits,sizeof(bits))&&bits<=15&&(bits&7))flags=bits;
 if(readVal(L"Games",saved,sizeof(saved))){
  for(int j=0;j<MAXSAVED;j++){
   saved[j][519]=0;
   if(!allowGame(saved[j])||findSaved(saved[j])>=0)continue;
   if(totalSaved!=j)COPY(saved[totalSaved],saved[j]);
   totalSaved++;
  }
 }
 pending=readVal(L"RestorePlan",&recovery,sizeof(recovery))&&!equals(&recovery,&zero);
 if(pending){
  if(!restorePower())warn(L"Не удалось вернуть прежний план питания. Проверьте электропитание Windows.");
  else status(L"Проверен план питания после прерванного сеанса.");
 }
}
static void changeOption(U bit){
 if((mode.on&&bit!=AUTO)||!(bit&15))return;
 if(!((flags^bit)&7)){status(L"Оставьте хотя бы одну функцию игрового режима.");return;}
 flags^=bit;
 if(!writeVal(L"Settings",&flags,sizeof(flags)))status(L"Настройки действуют только до закрытия Pulse.");
 else status(L"Настройки сохранены.");
}
static int saveGame(S path){
 if(!allowGame(path)){status(L"Выберите файл игры, а не браузер или лаунчер.");return 0;}
 if(findSaved(path)>=0){status(L"Игра уже в списке.");return 1;}
 if(totalSaved>=MAXSAVED){status(L"Список заполнен. Уберите одну игру из списка.");return 0;}
 COPY(saved[totalSaved],path);totalSaved++;
 offset[GAMES]=(totalSaved-1)/PAGE*PAGE;
 if(!writeVal(L"Games",saved,sizeof(saved)))status(L"Список доступен только до закрытия Pulse.");
 else status(L"Игра добавлена. Запустите её обычным способом.");
 return 1;
}
static void chooseExe(void){
 W path[520]={0};
 OFN dlg={.size=sizeof(OFN),.owner=mainwin,.filter=L"Игра (*.exe)\0*.exe\0",.index=1,
 .file=path,.maxFile=COUNT(path),.caption=L"Выберите EXE игры",.flags=0x1000|0x800|8|4|0x80000};
 if(GetOpenFileNameW(&dlg))saveGame(path);
 else if(CommDlgExtendedError())status(L"Не удалось выбрать файл. Попробуйте Ctrl + Alt + G в игре.");
}
static void removeGame(int i){
 if(i<0||i>=totalSaved)return;
 for(int k=i;k+1<totalSaved;k++)COPY(saved[k],saved[k+1]);
 totalSaved--;for(int j=0;j<520;j++)saved[totalSaved][j]=0;
 if(offset[GAMES]>=totalSaved)offset[GAMES]=max2(0,offset[GAMES]-PAGE);
 if(!writeVal(L"Games",saved,sizeof(saved)))status(L"Не удалось сохранить изменение списка.");
 else status(L"Убрано из списка. Файлы игры остались на диске.");
}
static void amdPanel(void){
 W path[360];
 if(!SHGetFolderPathW(0,0x26,0,0,path)){
  lstrcatW(path,L"\\AMD\\CNext\\CNext\\RadeonSoftware.exe");
  if(GetFileAttributesW(path)!=~0u&&(I)ShellExecuteW(mainwin,L"open",path,0,0,1)>32)return;
 }
 warn(L"Откройте AMD Software через меню «Пуск». В разделе «Игры» выберите игру и включите Radeon Anti-Lag. Наличие пункта зависит от драйвера.");
}
static int quietBrowser(H w,I unused){
 if(mode.count>=COUNT(mode.bg))return 0;
 U pid=0,n=520;W path[520];
 if(!IsWindowVisible(w)||!GetWindowThreadProcessId(w,&pid)||pid==protectedGame||pid==GetCurrentProcessId()||pid==play.game.pid)return 1;
 for(int i=0;i<mode.count;i++)if(mode.bg[i].pid==pid)return 1;
 H p=OpenProcess(0x1000,0,pid);
 if(!p)return 1;
 Q stamp=born(p);
 int ok=stamp&&QueryFullProcessImageNameW(p,0,path,&n)&&browserName(filename(path));
 CloseHandle(p);
 if(!ok)return 1;
 p=OpenProcess(0x1200,0,pid);
 if(!p)return 1;
 if(born(p)==stamp&&GetPriorityClass(p)==32&&SetPriorityClass(p,0x4000))
  mode.bg[mode.count++]=(BROWSER){p,pid};
 else CloseHandle(p);
 return 1;
}
static void beginMode(int automatic){
 if(mode.on)return;
 mode.on=1;mode.since=GetTickCount64();mode.autoStart=automatic;
 if(flags&POWER)mode.plan=powerUp();
 if(flags&QUIET)EnumWindows(quietBrowser,0);
 status(hotBind?L"Режим включён. Запустите игру или нажмите Ctrl + Alt + G в ней.":L"Режим включён. Для привязки игры выберите EXE на вкладке «Авто».");
}
static void endMode(int manual){
 if(!mode.on)return;
 int bad=0;
 if(mode.process){
  if(manual){ignorePid=protectedGame;ignoreBirth=born(mode.process);}
  if(mode.raised==1&&WaitForSingleObject(mode.process,0)==258&&GetPriorityClass(mode.process)==0x8000&&!SetPriorityClass(mode.process,mode.priority))bad=1;
  CloseHandle(mode.process);
 }
 for(int j=0;j<mode.count;j++){
  H p=mode.bg[j].handle;
  if(GetPriorityClass(p)==0x4000&&!SetPriorityClass(p,32))bad=1;
  CloseHandle(p);
 }
 if(!restorePower())bad=1;
 protectedGame=0;mode=(BOOSTER){0};
 if(page==RAM)refreshApps();
 status(bad?L"Возврат неполный. Проверьте питание и приоритеты Windows.":L"Игровой режим выключен. Изменения Pulse отменены.");
}
static int inLibrary(S path){
 for(int i=0;path[i];i++){
  if(path[i]!='\\')continue;
  W part[22];
  lstrcpynW(part,path+i,19);
  if(!lstrcmpiW(part,L"\\steamapps\\common\\"))return 1;
  lstrcpynW(part,path+i,13);
  if(!lstrcmpiW(part,L"\\Epic Games\\"))return 1;
  lstrcpynW(part,path+i,12);
  if(!lstrcmpiW(part,L"\\GOG Games\\"))return 1;
 }
 return 0;
}
static void attachProcess(H p,U pid,S path,int canWrite){
 mode.process=p;COPY(mode.name,filename(path));
 mode.priority=GetPriorityClass(p);
 if(flags&NICE){
  if(play.active&&play.boost&&play.game.pid==pid&&mode.priority==0x8000&&canWrite){
   mode.priority=play.oldPriority;mode.raised=1;play.boost=0;
  }else if(mode.priority==32||mode.priority==0x4000||mode.priority==64)
   mode.raised=canWrite&&SetPriorityClass(p,0x8000)?1:-1;
  else mode.raised=mode.priority?2:-1;
 }
}
static void detectGame(int bind){
 if(mode.process){
  if(bind){
   U current=0;GetWindowThreadProcessId(GetForegroundWindow(),&current);
   if(current!=protectedGame){status(L"Уже выбрана другая игра. Выключите режим перед сменой игры.");return;}
   W file[520];U size=COUNT(file);
   if(QueryFullProcessImageNameW(mode.process,0,file,&size))saveGame(file);
  }
  return;
 }
 if(!bind&&!mode.on&&(!(flags&AUTO)||!totalSaved))return;
 H w=GetForegroundWindow();U pid=0;
 if(!w||!GetWindowThreadProcessId(w,&pid)||pid==GetCurrentProcessId()||!IsWindowVisible(w)||IsIconic(w)){
  if(bind)status(L"Нажмите Ctrl + Alt + G, находясь в игре.");
  return;
 }
 H p=OpenProcess(0x101000,0,pid);
 int canWrite=0;
 if(!p){if(bind)status(L"Windows не разрешает доступ к игре.");return;}
 W path[520];U n=COUNT(path);
 if(!QueryFullProcessImageNameW(p,0,path,&n)||!allowGame(path)){
  CloseHandle(p);if(bind)status(L"Выберите окно самой игры.");return;
 }
 if(!bind&&((ignorePid==pid&&ignoreBirth==born(p))||
    (findSaved(path)<0&&!(mode.on&&inLibrary(path))))){CloseHandle(p);return;}
 if(bind&&findSaved(path)<0&&!saveGame(path)){CloseHandle(p);return;}
 if(flags&NICE){
  H change=OpenProcess(0x101200,0,pid);
  if(change){
   if(born(p)&&born(p)==born(change)){CloseHandle(p);p=change;canWrite=1;}
   else CloseHandle(change);
  }
 }
 if(WaitForSingleObject(p,0)!=258){CloseHandle(p);return;}
 ignorePid=0;protectedGame=pid;
 beginMode(!bind);
 attachProcess(p,pid,path,canWrite);
 if(page==RAM)refreshApps();
 status(L"Игра найдена. После выхода Pulse вернёт настройки.");
}
static void boostTick(void){
 static Q last;
 if(mode.process){
  if(WaitForSingleObject(mode.process,0)==0)endMode(0);
  return;
 }
 Q now=GetTickCount64();
 if(now-last<1100)return;
 last=now;detectGame(0);
}
static int verifiedPower,verifiedNice,verifiedBrowsers;
static int verifyMode(void){
 verifiedPower=verifiedNice=verifiedBrowsers=0;
 if(!mode.on)return 0;
 GUID plan;
 if(mode.plan>0&&activePlan(&plan)&&equals(&plan,&fastPlan))verifiedPower=mode.plan;
 if(mode.process&&mode.raised>0){
  U current=GetPriorityClass(mode.process);
  if(current==0x8000||current==0x80||current==0x100)verifiedNice=mode.raised;
 }
 for(int j=0;j<mode.count;j++)if(GetPriorityClass(mode.bg[j].handle)==0x4000)verifiedBrowsers++;
 return (verifiedPower==1)+(verifiedNice==1)+(verifiedBrowsers>0);
}
