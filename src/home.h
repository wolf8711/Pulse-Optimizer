#define BIG 50
#define SETPOWER 51
#define SETNICE 52
#define SETQUIET 53
#define SETAUTO 54
#define ADDGAME 55
#define REMOVE 60
#define DRIVER 71
#define GOLIST 72
#define GOHOME 73
#define SETUP 74
static void toggleRow(int id,int x,int y,int width,S title,S desc,int state){
 if(id&&hover==id)box(x-10,y-2,width+20,61,10,SOFT);
 label(x,y+3,width-56,25,16,1,FG,0,title);
 label(x,y+27,width-50,24,14,0,SUB,0,desc);
 box(x+width-44,y+15,44,24,12,state?(id?GREEN:0x527943):0x414951);
 box(x+width-40+(state?20:0),y+19,16,16,8,state&&id?INK:FG);
 hit(id,x-7,y-1,width+14,60);
}
static void outlineCircle(int cx,int cy,int r,int width,U color,U inside){
 box(cx-r,cy-r,r*2,r*2,r,color);
 r-=width;box(cx-r,cy-r,r*2,r*2,r,inside);
}
static void hero(int applied){
 int on=mode.on,cx=248,cy=251;
 U accent=applied?GREEN:0xffb77e;
 box(24,78,448,364,20,0x191f24);
 label(35,97,426,35,25,1,FG,CENTER,L"Игровой режим");
 outlineCircle(cx,cy,106,1,on?0x38553a:0x2d3d44,0x1b2428);
 outlineCircle(cx,cy,97,2,on?0x658951:0x3e555d,0x202d2d);
 U center=on?0x203728:(hover==BIG?0xd4ff9f:GREEN);
 outlineCircle(cx,cy,86,3,on?GREEN:center,center);
 U ink=on?GREEN:INK;
 outlineCircle(cx,cy-15,26,6,ink,center);
 box(cx-13,cy-44,27,15,0,center);
 box(cx-3,cy-49,6,32,3,ink);
 label(cx-81,cy+21,162,28,18,1,ink,CENTER,on?L"Выключить":L"Включить");
 hit(BIG,cx-85,cy-85,170,170);
 W detail[180];
 if(mode.process)wsprintfW(detail,L"%s  •  %u мин",mode.name,(U)((GetTickCount64()-mode.since)/60000));
 else if(on)COPY(detail,hotBind?L"Если игра не найдена, нажмите Ctrl + Alt + G":L"Добавьте игру на вкладке «Авто»");
 else if((flags&AUTO)&&totalSaved)COPY(detail,L"Ожидание игры из списка «Авто»");
 else COPY(detail,L"Сначала включите режим, затем откройте игру");
 label(37,367,422,24,17,1,on?accent:FG,CENTER,on?(!mode.process?L"Жду окно игры":applied?L"Настройки применены":L"Нет подтверждённых изменений"):L"Режим выключен");
 label(37,394,422,24,14,0,SUB,CENTER,detail);
}
static void homePanel(void){
 int applied=verifyMode();hero(applied);
 box(488,78,438,364,20,CARD);
 head(513,98,340,mode.on?L"Что работает":L"На время игры");
 if(mode.on){
  W tag[56];wsprintfW(tag,L"Изменено  %u из 3",applied);
  label(730,99,172,26,13,1,applied?GREEN:0xffb77e,RIGHT,tag);
 }
 W b[100];
 int on=mode.on;
 S a1=L"План «Высокая производительность»";
 S a2=L"Приоритет выше среднего";
 if(on){
  a1=mode.plan>0&&!verifiedPower?L"План больше не подтверждён":mode.plan==1?L"Высокая производительность":mode.plan==2?L"Уже был активен":mode.plan==-2?L"На батарее оставлен прежний план":mode.plan<0?L"План недоступен":L"Без изменений";
  a2=mode.raised>0&&!verifiedNice?L"Изменение не подтверждено":!mode.process?L"Ожидание игры":mode.raised==1?L"Приоритет повышен":mode.raised==2?L"Уже был повышен":mode.raised<0?L"Игра запретила изменение":L"Без изменений";
 }
 if(on)wsprintfW(b,L"Процессов с низким приоритетом  •  %u",verifiedBrowsers);
 else COPY(b,L"Снизить приоритет, сохранив вкладки");
 toggleRow(on?0:SETPOWER,513,142,388,L"Питание ПК",a1,on?verifiedPower>0:!!(flags&POWER));
 toggleRow(on?0:SETNICE,513,208,388,L"Приоритет игры",a2,on?verifiedNice>0:!!(flags&NICE));
 toggleRow(on?0:SETQUIET,513,274,388,L"Браузеры в фоне",b,on?verifiedBrowsers>0:!!(flags&QUIET));
 box(513,342,388,1,0,EDGE);
 label(513,354,235,26,16,1,FG,0,L"Автоматический режим");
 if(!totalSaved)COPY(b,L"Добавьте первую игру");
 else wsprintfW(b,L"%s  •  Игр в списке  %u",(flags&AUTO)?L"Включён":L"Выключен",totalSaved);
 txt(513,380,217,b);
 btn(GOLIST,741,359,161,44,totalSaved?L"Мои игры   ›":L"+  Добавить игру",2);
}
static void savedPanel(void){
 box(24,78,534,364,18,CARD);
 head(48,99,294,L"Мои игры");
 btn(totalSaved<MAXSAVED?ADDGAME:0,359,94,175,40,L"+  Выбрать EXE",1);
 if(!totalSaved){
  label(40,203,502,33,20,1,FG,CENTER,L"Добавьте игру один раз");
  label(40,242,502,25,15,0,SUB,CENTER,L"Выберите файл .exe или нажмите");
  label(40,269,502,25,16,1,GREEN,CENTER,hotBind?L"Ctrl + Alt + G в окне игры":L"«Выбрать EXE»");
 }
 int base=offset[GAMES];
 for(int i=0;i<PAGE&&base+i<totalSaved;i++){
  int y=144+48*i;
  S path=saved[base+i];
  label(48,y,350,24,16,1,FG,0,filename(path));
  int n=lstrlenW(path);
  label(48,y+21,369,20,12,0,SUB,0,path+max2(n-51,0));
  btn(REMOVE+i,432,y+4,102,34,L"Убрать",0);
 }
 W buf[64];wsprintfW(buf,L"Добавлено   %u из %u",totalSaved,MAXSAVED);
 txt(48,397,268,buf);
 btn(base?PREV:0,455,392,36,32,L"‹",0);
 btn(base+PAGE<totalSaved?NEXT:0,498,392,36,32,L"›",0);
 box(574,78,352,364,18,CARD);
 toggleRow(SETAUTO,597,100,306,L"Автовключение",L"Для игр из списка",flags&AUTO);
 box(597,174,306,1,0,EDGE);
 head(597,193,303,L"Как это работает");
 txt(597,232,305,L"Оставьте Pulse открытым или сверните.");
 txt(597,256,305,L"Откройте игру как обычно.");
 txt(597,280,305,L"При выходе настройки вернутся.");
 txt(597,315,305,L"Выбирайте файл игры, а не лаунчера.");
 btn(GOHOME,597,365,305,52,L"К игровому режиму",2);
}
static void helpNew(void){
 box(24,78,440,364,18,CARD);box(480,78,446,364,18,CARD);
 head(48,101,375,L"Radeon Anti-Lag");
 label(48,139,371,22,14,1,SKY,0,L"RX 560    /    DirectX 9, 11, 12");
 txt(48,182,390,L"Откройте AMD Software и выберите «Игры».");
 txt(48,206,390,L"В профиле игры включите Radeon Anti-Lag.");
 txt(48,230,390,L"Проверьте, что Radeon Chill выключен.");
 label(48,273,380,25,16,1,FG,0,L"Alt + L    •    сочетание AMD по умолчанию");
 btn(SHOWCSV,48,309,391,40,L"Сравнить FPS из двух журналов AMD",2);
 btn(DRIVER,48,365,391,52,L"Открыть AMD Software",1);
 head(504,101,383,L"Для i5-3570S и 8 ГБ ОЗУ");
 txt(504,148,398,L"На Full HD начните с окна 1280 × 720.");
 txt(504,172,398,L"Во вкладке «Рендер» включите ×2 и FPS.");
 txt(504,196,398,L"Для мыши выбирайте «Экран» без ×2.");
 txt(504,220,398,L"Ctrl + Alt + F9 подтвердит смену разрешения.");
 box(504,263,389,1,0,EDGE);
 txt(504,284,395,L"Ctrl + Alt + F10 выключает режим и масштаб.");
 txt(504,308,395,L"Проверьте также игровой режим самой Windows.");
 btn(GAMEMODE,504,365,396,52,L"Настройки игрового режима Windows",0);
}
