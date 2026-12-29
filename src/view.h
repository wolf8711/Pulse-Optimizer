#define BG 0x101216
#define CARD 0x1a1e24
#define SOFT 0x252b34
#define EDGE 0x303743
#define FG 0xf1f4fa
#define SUB 0xa2adbe
#define GREEN 0xb9f678
#define VIOLET 0xb7a6ff
#define SKY 0x77d7ed
#define INK 0x14200e
#define DARKGREEN 0x273b2a
#define CENTER 1
#define RIGHT 2
#define TAB 10
#define ROW 20
#define MODEBTN 30
#define PREV 41
#define NEXT 42
#define REFRESH 43
#define TOGGLE 44
#define PRIMARY 45
#define SECONDARY 46
#define GAMEMODE 47
#define ALLFILES 48
typedef struct {int id,x,y,w,h;} HIT;
static HIT hits[40];static int nhits;
static H dc,fonts[36][2];
static int px(int v){return (v*scale+50)/100;}
static U rgb(U c){return (c>>16)|(c&0xff00)|((c&255)<<16);}
static void hit(int id,int x,int y,int w,int h){
 if(id&&nhits<COUNT(hits))hits[nhits++]=(HIT){id,px(x),px(y),px(w),px(h)};
}
static int targetAt(int x,int y){
 for(int i=nhits-1;i>=0;i--){
  HIT a=hits[i];if(x>=a.x&&x<a.x+a.w&&y>=a.y&&y<a.y+a.h)return a.id;
 }
 return 0;
}
static void box(int x,int y,int w,int h,int radius,U color){
 if(w<1||h<1)return;
 H brush=CreateSolidBrush(rgb(color));
 RECT r={px(x),px(y),px(x+w),px(y+h)};
 if(radius){
  H old=SelectObject(dc,brush),pen=SelectObject(dc,GetStockObject(8));
  if(radius*2>=w&&w==h)Ellipse(dc,r.l,r.t,r.r+1,r.b+1);
  else RoundRect(dc,r.l,r.t,r.r+1,r.b+1,px(radius*2),px(radius*2));
  SelectObject(dc,pen);SelectObject(dc,old);
 }else FillRect(dc,&r,brush);
 DeleteObject(brush);
}
static void line(int x,int y,int x1,int y1,int thick,U color){
 H p=CreatePen(0,max2(1,px(thick)),rgb(color)),old=SelectObject(dc,p);
 MoveToEx(dc,px(x),px(y),0);LineTo(dc,px(x1),px(y1));SelectObject(dc,old);DeleteObject(p);
}
static void label(int x,int y,int w,int h,int size,int bold,U color,int align,S text){
 H *font=&fonts[size][bold];
 if(!*font)*font=CreateFontW(-px(size),0,0,0,bold?600:400,0,0,0,1,0,0,5,0,L"Segoe UI");
 H old=SelectObject(dc,*font);
 RECT r={px(x),px(y),px(x+w),px(y+h)};
 SetTextColor(dc,rgb(color));
 DrawTextW(dc,text,-1,&r,align|0x20|4|0x800|0x8000);
 SelectObject(dc,old);
}
static void txt(int x,int y,int w,S s){label(x,y,w,22,14,0,SUB,0,s);}
static void head(int x,int y,int w,S s){label(x,y,w,26,19,1,FG,0,s);}
static void btn(int id,int x,int y,int w,int h,S name,int style){
 U bg=style==1?GREEN:style==2?DARKGREEN:SOFT,fg=style==1?INK:style==2?GREEN:FG;
 if(!id){bg=SOFT;fg=0x83909f;}
 if(id&&hover==id)bg=style==1?0xd4ff9f:style==2?0x355236:0x36404e;
 box(x,y,w,h,9,bg);
 label(x+3,y,w-6,h,style==1?16:14,1,fg,CENTER,name);
 hit(id,x,y,w,h);
}
#include "compare.h"
#include "home.h"
static void header(void){
 box(24,16,36,36,11,GREEN);
 int a[]={30,35,36,35,40,25,45,43,49,32,55,32};
 for(int j=2;j<12;j+=2)line(a[j-2],a[j-1],a[j],a[j+1],3,INK);
 label(71,12,105,42,24,1,FG,0,L"PULSE");
 label(151,17,40,28,15,1,GREEN,0,L"64");
 S tabs[]={L"Режим",L"Авто",L"Рендер",L"Память",L"Очистка",L"AMD"};
 int ids[]={HOME,GAMES,GAME,RAM,DISK,HELP};
 for(int i=0;i<6;i++){
  int x=191+i*98,id=ids[i];
  label(x,10,98,46,16,1,page==id||hover==TAB+id?FG:SUB,CENTER,tabs[i]);
  if(page==id)box(x+27,57,44,3,1,GREEN);
  hit(TAB+id,x,9,98,50);
 }
 int liveNow=mode.on||play.active;
 box(800,18,126,32,16,liveNow?DARKGREEN:SOFT);
 box(814,30,8,8,4,liveNow?GREEN:SKY);
 label(828,18,91,32,13,1,liveNow?GREEN:FG,CENTER,mode.process?L"В игре":mode.on?L"Жду игру":play.active?L"Масштаб":L"Готов");
}
static void stats(int dy){
 W s[160],a[40],b[40];
 box(24,dy+74,243,98,15,CARD);box(281,dy+74,316,98,15,CARD);box(611,dy+74,315,98,15,CARD);
 txt(44,dy+88,198,L"Загрузка процессора");
 if(samples)wsprintfW(s,L"%u%%",cpu);else COPY(s,L"—");
 label(43,dy+111,90,44,29,1,FG,0,s);
 for(int j=0;j<4;j++)box(135,dy+117+j*10,110,1,0,EDGE);
 for(int j=max2(1,51-samples);j<50;j++)line(135+(j-1)*110/49,dy+148-history[j-1]*32/100,135+j*110/49,dy+148-history[j]*32/100,2,SKY);
 txt(302,dy+88,220,L"Оперативная память");
 wsprintfW(s,L"%u%%",mem.load);
 label(509,dy+88,66,22,14,1,mem.load>=90?0xffb77e:VIOLET,RIGHT,s);
 amount(a,mem.total-mem.avail);amount(b,mem.total);
 wsprintfW(s,L"%s  из  %s",a,b);
 label(302,dy+108,276,32,20,1,FG,0,s);
 box(302,dy+146,274,6,3,EDGE);box(302,dy+146,274*mem.load/100,6,3,mem.load>=90?0xffb77e:VIOLET);
 txt(632,dy+88,277,gpu);
 wsprintfW(s,L"%u × %u",sw,sh);
 label(631,dy+113,179,40,24,1,FG,0,s);
 if(hz>1)wsprintfW(s,L"%u Гц",hz);else COPY(s,L"Экран");
 box(824,dy+119,80,30,8,DARKGREEN);
 label(824,dy+119,80,30,14,1,GREEN,CENTER,s);
}
static void listPanel(void){
 int count=page==DISK?fileCount:appCount,base=offset[page];
 box(24,187,492,375,16,CARD);
 head(44,203,306,page==GAME?L"Выберите окно игры":page==RAM?L"Приложения с окнами":L"Временные файлы");
 btn(REFRESH,388,201,108,32,page==DISK?L"Поиск":L"Обновить",0);
 if(!count){
  label(40,327,460,34,18,1,FG,CENTER,page==DISK?(scanned?L"Подходящих файлов нет":L"Проверка папки Temp"):L"Подходящих окон нет");
  label(40,362,460,28,14,0,SUB,CENTER,page==DISK?L"Нажмите «Поиск», чтобы проверить папку.":L"Запустите игру или приложение и обновите список.");
 }
 W val[160];
 for(int j=0;j<PAGE&&j+base<count;j++){
  int y=244+j*52,idx=base+j;
  if(page==DISK){
   TEMP *f=files+idx;
   amount(val,f->size);
   if(hover==ROW+j)box(36,y,468,49,10,SOFT);
   box(49,y+16,16,16,4,f->chosen?GREEN:SUB);
   if(!f->chosen)box(51,y+18,12,12,2,CARD);
   else{line(52,y+24,56,y+28,2,INK);line(56,y+28,62,y+20,2,INK);}
   label(76,y,304,48,14,0,FG,0,f->name);
   hit(ROW+j,36,y,468,49);
   label(388,y,103,48,14,1,SUB,RIGHT,val);
  }else{
   APPWIN *a=apps+idx;
   int selected=(page==RAM?background.win:game.win)==a->win;
   if(selected||hover==ROW+j)box(36,y,468,49,10,selected?DARKGREEN:SOFT);
   box(49,y+17,15,15,8,selected?GREEN:0x647185);
   box(51,y+19,11,11,6,selected?DARKGREEN:CARD);
   if(selected)box(54,y+22,5,5,3,GREEN);
   label(76,y+2,283,24,15,1,FG,0,a->title);
   label(76,y+24,283,21,13,0,SUB,0,a->name);
   if(page==RAM){if(a->work)amount(val,a->work);else COPY(val,L"—");}
   else if(IsIconic(a->win))COPY(val,L"Свёрнуто");
   else wsprintfW(val,L"%u × %u",a->w,a->h);
   label(359,y,126,48,14,1,selected?GREEN:SUB,RIGHT,val);
   hit(ROW+j,36,y,468,49);
  }
  if(j<PAGE-1)box(48,y+50,444,1,0,0x242a31);
 }
 if(count)wsprintfW(val,L"%u – %u   из   %u",base+1,min2(count,base+PAGE),count);
 else COPY(val,L"Список пуст");
 txt(46,520,182,val);
 if(page==DISK&&count)btn(ALLFILES,242,516,154,30,chosenCount==count?L"Снять выделение":L"Выбрать все",0);
 btn(base?PREV:0,416,516,36,30,L"‹",0);
 btn(base+PAGE<count?NEXT:0,460,516,36,30,L"›",0);
}
#define DEMO 79
#define FXBTN 75
#define SWITCHFX 76
#define SWITCHHUD 77
#define OLDMODES 78
static void gamePanel(void){
 if(method==FX){
  head(552,203,220,L"Рендер Direct3D 11");
  btn(play.active?0:OLDMODES,790,202,116,31,L"Ещё режимы",0);
  W size[112];
  if(game.win){
   RECT r=fit(game.w,game.h,sw,sh,0);
   wsprintfW(size,L"%u × %u    →    %u × %u",game.w,game.h,r.r-r.l,r.b-r.t);
  }else COPY(size,L"Выберите окно игры слева");
  label(552,241,358,29,17,1,SKY,0,size);
  toggleRow(SWITCHFX,552,278,354,L"Генерация кадров ×2",hotX?L"Ctrl + Alt + F7    •    Вкл. / выкл.":L"Сочетание занято",x2);
  toggleRow(SWITCHHUD,552,342,354,L"Счётчик FPS поверх игры",hotHud?L"Ctrl + Alt + F6    •    IN / OUT / FG":L"Сочетание занято",hud);
  box(552,410,354,1,0,EDGE);
  txt(552,416,206,L"В игре — окно 1280 × 720");
  txt(552,438,206,L"Щелчок завершает показ");
  btn(play.active||!hotStop?0:DEMO,759,421,147,40,L"Тест без игры",2);
  btn(game.win||play.active?PRIMARY:0,552,485,354,54,play.active?L"Остановить":x2?L"Запустить рендер ×2":L"Запустить рендер",1);
  return;
 }
 btn(play.active?0:FXBTN,771,200,137,32,L"Рендер ×2",2);

 head(552,203,216,L"Масштабирование");
 S styles[]={L"Экран",L"Вписать",L"Целый ×",L"Только приоритет"};
 for(int i=0;i<4;i++)
  btn(play.active?0:MODEBTN+i,552+181*(i%2),244+44*(i/2),173,37,styles[i],i==method?2:0);
 S h1[]={L"Для мыши и клавиатуры. Разрешение",L"Пропорции сохраняются. Для геймпада",L"Увеличение в 2, 3 или более раз.",L"Только приоритет «Выше среднего»."};
 S h2[]={L"экрана временно совпадёт с окном.",L"или клавиатуры. Щелчок — выход.",L"Фильтр Windows. Щелчок — выход.",L"Разрешение и размер окна сохранятся."};
 txt(552,335,358,h1[method]);txt(552,356,358,h2[method]);
 W buf[134];
 if(!game.win)COPY(buf,L"Запустите игру в оконном режиме");
 else if(method==PRIORITY)COPY(buf,game.name);
 else if(IsIconic(game.win))COPY(buf,L"Сначала разверните игру");
 else{
  RECT dst=fit(game.w,game.h,sw,sh,method==INTEGER);
  if(method==EXCLUSIVE)wsprintfW(buf,L"Режим экрана   %u × %u",game.w,game.h);
  else if(dst.r-dst.l<=game.w)COPY(buf,L"Уменьшите окно для увеличения");
  else wsprintfW(buf,L"%u × %u   →   %u × %u",game.w,game.h,dst.r-dst.l,dst.b-dst.t);
 }
 label(552,383,354,24,14,1,SKY,0,buf);
 box(552,420,354,1,0,EDGE);
 int on=boost||method==PRIORITY;
 label(552,433,288,34,15,1,FG,0,L"Повысить приоритет игры");
 box(860,438,46,24,12,on?GREEN:EDGE);
 box(864+22*on,442,16,16,8,on?INK:FG);
 if(!play.active&&method!=PRIORITY)hit(TOGGLE,552,430,356,39);
 btn(game.win||play.active?PRIMARY:0,552,485,354,54,play.active?L"Завершить сеанс":method==PRIORITY?L"Повысить приоритет":L"Увеличить окно",1);
}
static void memoryPanel(void){
 W v[56];amount(v,mem.avail);
 head(552,203,336,L"Доступно для игры");
 label(552,238,350,48,32,1,VIOLET,0,v);
 txt(552,295,352,L"Выберите фоновое приложение.");
 txt(552,317,352,L"Освобождение памяти действует временно");
 txt(552,339,352,L"и может замедлить возврат в приложение.");
 box(552,379,354,1,0,EDGE);
 label(552,388,354,33,15,1,FG,0,background.win?background.name:L"Приложение не выбрано");
 btn(background.win?PRIMARY:0,552,431,354,49,L"Освободить память",1);
 btn(background.win?SECONDARY:0,552,490,354,49,L"Попросить закрыть окно",0);
}
static void diskPanel(void){
 W v[90],size[44];amount(v,fileBytes);
 head(552,203,350,L"Выбрано для очистки");
 label(552,238,354,48,32,1,SKY,0,scanned?v:L"—");
 txt(552,295,354,L"Файлы старше 7 дней из папки Temp.");
 txt(552,317,354,L"Файлы .tmp уже отмечены.");
 txt(552,339,354,L"Файлы .log и .dmp выбирайте вручную.");
 box(552,379,354,1,0,EDGE);
 amount(size,diskAvail);
 wsprintfW(v,L"Свободно на диске Temp   %s",size);
 label(552,388,354,33,15,1,FG,0,diskAvail?v:L"Папка пользователя Temp");
 if(chosenCount)wsprintfW(v,L"В корзину  •  %u шт.",chosenCount);
 else COPY(v,L"В корзину");
 btn(chosenCount?PRIMARY:0,552,431,354,49,v,1);
 btn(SECONDARY,552,490,354,49,L"Открыть очистку диска Windows",0);
}
static void draw(void){
 nhits=0;SetBkMode(dc,1);
 box(0,0,WIDTH,HEIGHT,0,BG);header();
 if(page==HOME||page==GAMES||page==HELP){
  if(page==HOME)homePanel();
  else if(page==GAMES)savedPanel();
  else if(comparePage)comparePanel();else helpNew();
  stats(385);
 }else{
  stats(0);
  box(532,187,394,375,16,CARD);
  listPanel();
  if(page==GAME)gamePanel();
  if(page==RAM)memoryPanel();
  if(page==DISK)diskPanel();
 }
 box(26,589,8,8,4,hotStop?GREEN:0xffae76);
 label(44,573,636,39,14,0,SUB,0,notice);
 label(680,573,246,39,14,1,hotStop?FG:0xffae76,RIGHT,hotStop?L"Выключить    Ctrl + Alt + F10":L"Ctrl + Alt + F10 занято");
}
