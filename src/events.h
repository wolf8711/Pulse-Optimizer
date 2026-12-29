static void paginate(int direction){
 if(page==HELP||page==HOME)return;
 int count=page==DISK?fileCount:page==GAMES?totalSaved:appCount;
 int next=offset[page]+direction*PAGE;
 if(page!=HELP&&next>=0&&next<count){offset[page]=next;repaint();}
}
static void action(int id){
 if(id==GOHOME)id=TAB+HOME;
 if(id==GOLIST){if(!totalSaved){action(TAB+GAMES);chooseExe();return;}id=TAB+GAMES;}
 if(id==DEMO)startDemo();
 else if(id==SHOWCSV)comparePage=!comparePage;
 else if(id==FILEA||id==FILEB)importLog(id-FILEA);
 else if(id==FXBTN&&!play.active)method=FX;
 else if(id==OLDMODES&&!play.active)method=EXCLUSIVE;
 else if(id==SWITCHFX)x2=!x2;
 else if(id==SWITCHHUD)hud=!hud;
 else if(id==BIG){
  if(mode.on)endMode(1);
  else{ignorePid=0;beginMode(0);detectGame(0);}
 }else if(id>=SETPOWER&&id<=SETAUTO)changeOption(1u<<(id-SETPOWER));
 else if(id==ADDGAME)chooseExe();
 else if(id>=REMOVE&&id<REMOVE+PAGE)removeGame(offset[GAMES]+id-REMOVE);
 else if(id==DRIVER)amdPanel();
 else if(id>=TAB&&id<TAB+6){
  page=id-TAB;
  if(page<=RAM)refreshApps();
  if(page==DISK)scan();
  else if(page==RAM)status(L"Показана память отдельных процессов с открытыми окнами.");
  else if(page==HELP)status(L"Anti-Lag настраивается в драйвере AMD.");
  else if(page==HOME)status(hotBind?L"Ctrl + Alt + G в игре добавит её в «Авто» и включит режим.":L"Ctrl + Alt + G занято. Добавьте игру на вкладке «Авто».");
  else if(page==GAMES)status(L"Pulse запоминает путь к игре и не запускает её самостоятельно.");
  else status(hotFx?L"Быстрый запуск из игры    Ctrl + Alt + F8":L"Ctrl + Alt + F8 занято. Выберите окно игры в списке.");
 }else if(page==DISK&&id==ALLFILES){
  int yes=chosenCount!=fileCount;
  for(int j=0;j<fileCount;j++)chooseFile(j,yes);
 }else if(page==DISK&&id>=ROW&&id<ROW+PAGE){
  int i=offset[DISK]+id-ROW;
  if(i<fileCount)chooseFile(i,!files[i].chosen);
 }else if(id>=ROW&&id<ROW+PAGE&&(page==RAM||(page==GAME&&!play.active))){
  int i=offset[page]+id-ROW;
  if(i<appCount){
   if(page==GAME)game=apps[i];else background=apps[i];
   status(page==GAME?L"Начните сеанс. Для выхода используйте Ctrl + Alt + F10.":L"Проверьте выбранное приложение перед действием.");
  }
 }else if(id>=MODEBTN&&id<MODEBTN+4&&!play.active)method=id-MODEBTN;
 else if(id==PREV||id==NEXT)paginate(id==PREV?-1:1);
 else if(id==TOGGLE)boost=!boost;
 else if(id==REFRESH){if(page==DISK)scan();else refreshApps();}
 else if(id==GAMEMODE){
  if((I)ShellExecuteW(mainwin,L"open",L"ms-settings:gaming-gamemode",0,0,1)<=32)warn(L"Откройте настройки игрового режима в параметрах Windows.");
 }else if(id==PRIMARY||id==SECONDARY){
  if(page==GAME)startSession();
  else if(page==RAM)memoryAction(id==SECONDARY);
  else if(page==DISK){if(id==PRIMARY)clean();else systemClean();}
 }
 hover=0;repaint();
}
#include "loop.h"
static I canvas(H w,U msg,I wp,I lp){
 if(msg==0x21)return 3;
 if(msg==0x100&&wp==27&&fx.demo){stopSession(L"Тест завершён.",1);return 0;}
 if(msg==0x201||msg==16){
  if(play.confirm&&msg!=16)keepMode();else stopSession(L"Сеанс завершён.",1);
  return 0;
 }
 if(msg==15){
  PAINT p;H d=BeginPaint(w,&p);RECT r;
  GetClientRect(w,&r);FillRect(d,&r,GetStockObject(4));
  if(play.confirm){
   W text[144];Q now=GetTickCount64();
   U sec=now>=play.deadline?0:(U)((play.deadline-now+999)/1000);
   wsprintfW(text,L"Подтвердить  •  щелчок здесь или Ctrl + Alt + F9  •  %u с",sec);
   SetBkMode(d,1);SetTextColor(d,rgb(GREEN));
   H font=CreateFontW(-15,0,0,0,600,0,0,0,1,0,0,5,0,L"Segoe UI");
   H old=SelectObject(d,font);
   DrawTextW(d,text,-1,&r,0x825);SelectObject(d,old);DeleteObject(font);
  }
  EndPaint(w,&p);return 0;
 }
 return DefWindowProcW(w,msg,wp,lp);
}
static I events(H w,U msg,I wp,I lp){
 static Q last;static int down;
 int x=(short)lp,y=(short)(lp>>16);
 switch(msg){
 case 0x14:return 1;
 case 15:{
  PAINT p;H out=BeginPaint(w,&p);RECT r;
  GetClientRect(w,&r);
  if(r.r>0&&r.b>0){
   dc=CreateCompatibleDC(out);H bitmap=CreateCompatibleBitmap(out,r.r,r.b),old=SelectObject(dc,bitmap);
   draw();BitBlt(out,0,0,r.r,r.b,dc,0,0,0xcc0020);
   SelectObject(dc,old);DeleteObject(bitmap);DeleteDC(dc);dc=0;
  }
  EndPaint(w,&p);return 0;
 }
 case 0x200:{
  int id=targetAt(x,y);
  SetCursor(LoadCursorW(0,RES(id?32649:32512)));
  if(hover!=id){hover=id;repaint();}
  return 0;
 }
 case 0x201:down=targetAt(x,y);return 0;
 case 0x202:
  if(!busy&&down&&down==targetAt(x,y)){busy=1;action(down);busy=0;}
  down=0;
  return 0;
 case 0x20a:if(!busy)paginate((short)(wp>>16)>0?-1:1);return 0;
 case 0x100:
  if(busy)return 0;
  if(wp==27&&play.active)stopSession(L"Сеанс завершён.",1);
  if(wp==32&&page==HOME&&!(lp&(1<<30)))action(BIG);
  if(wp==0x74&&page<=DISK)action(REFRESH);
  return 0;
 case 0x312:
  if(!busy){
   if(wp==1){stopSession(L"Сеанс завершён.",1);endMode(1);}
   if(wp==3)detectGame(1);
   if(wp==4){busy=1;renderHotkey();busy=0;}
   if(wp==5&&fx.running)x2=!x2;
   if(wp==6&&fx.running)hud=!hud;
   if(wp==2)keepMode();
  }
  return 0;
 case 0x113:{
  if(busy)return 0;
  watchdog();boostTick();
  Q now=GetTickCount64();
  if(!IsIconic(w)&&now-last>=1000){last=now;sample();repaint();}
  return 0;
 }
 case 0x7e:display();InvalidateRect(w,0,0);return 0;
 case 16:
  if(!busy){stopSession(L"",0);endMode(1);DestroyWindow(w);}
  return 0;
 case 0x11:stopSession(L"",0);endMode(1);return 1;
 case 2:
  UnregisterHotKey(w,1);UnregisterHotKey(w,2);UnregisterHotKey(w,3);UnregisterHotKey(w,4);UnregisterHotKey(w,5);UnregisterHotKey(w,6);PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(w,msg,wp,lp);
}
void start(void){
 H lock=CreateMutexW(0,0,L"Local\\Pulse64.desktop.1");
 if(lock&&GetLastError()==183){
  H old=FindWindowW(CLASSNAME,0);
  if(old){ShowWindow(old,9);SetForegroundWindow(old);}
  ExitProcess(0);
 }
 int com=CoInitializeEx(0,2);
 SetProcessDPIAware();
 instance=GetModuleHandleW(0);
 graphics();sample();
 H hdc=GetDC(0);
 scale=max2(60,min2(GetDeviceCaps(hdc,88)*100/96,min2((sw-30)*100/WIDTH,(sh-105)*100/HEIGHT)));
 ReleaseDC(0,hdc);
 CLASS c={.size=sizeof(CLASS),.proc=events,.instance=instance,.cursor=LoadCursorW(0,RES(32512)),.icon=LoadIconW(instance,RES(1)),.name=CLASSNAME};
 if(!RegisterClassExW(&c))ExitProcess(1);
 c.proc=canvas;c.name=OVERLAY;c.brush=GetStockObject(4);
 if(!RegisterClassExW(&c))ExitProcess(2);
 U style=0xca0000;
 RECT r={0,0,px(WIDTH),px(HEIGHT)};
 AdjustWindowRectEx(&r,style,0,0);
 int w=r.r-r.l,h=r.b-r.t;
 mainwin=CreateWindowExW(0,CLASSNAME,L"Pulse 64   •   Игровой режим   /   3.1 beta",style,(sw-w)/2,(sh-h)/2,w,h,0,0,instance,0);
 if(!mainwin){MessageBoxW(0,L"Не удалось создать окно.",APP,16);ExitProcess(3);}
 int dark=1;
 if(DwmSetWindowAttribute(mainwin,20,&dark,4)<0)DwmSetWindowAttribute(mainwin,19,&dark,4);
 hotFx=RegisterHotKey(mainwin,4,0x4003,0x77);
 hotX=RegisterHotKey(mainwin,5,0x4003,0x76);
 hotHud=RegisterHotKey(mainwin,6,0x4003,0x75);
 hotBind=RegisterHotKey(mainwin,3,0x4003,0x47);
 hotStop=RegisterHotKey(mainwin,1,0x4003,0x79);
 hotKeep=RegisterHotKey(mainwin,2,0x4003,0x78);
 if(!SetTimer(mainwin,1,250,0)){warn(L"Не удалось включить таймер возврата.");ExitProcess(4);}
 action(TAB+HOME);loadPrefs();
 ShowWindow(mainwin,1);UpdateWindow(mainwin);
 messageLoop();
 stopSession(L"",0);endMode(1);
 for(int j=0;j<COUNT(fonts);j++)for(int k=0;k<2;k++)if(fonts[j][k])DeleteObject(fonts[j][k]);
 if(com>=0)CoUninitialize();
 if(lock)CloseHandle(lock);
 ExitProcess(0);
}
