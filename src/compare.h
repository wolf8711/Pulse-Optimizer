// Parse only explicitly chosen local performance logs. Keep two aggregates in memory.
typedef struct {U n,mean;Q hash;} SCORE;
static SCORE runs[2];
static int comparePage;
#define FILEA 82
#define FILEB 83
#define SHOWCSV 84
static int asciiEquals(const char *s,const char *t){
 while(*s&&*t)if(*s++!=*t++)return 0;
 return !*s&&!*t;
}
static U readFPS(const char *v){
 U y=0,d=0;
 if(!*v)return 0;
 while(*v>='0'&&*v<='9'){y=10*y+*v++-'0';if(y>5000)return 0;}
 if(*v=='.'||*v==','){
  v++;
  if(*v>='0'&&*v<='9')d=*v-'0';
  while(*v>='0'&&*v<='9')v++;
 }
 return !*v||asciiEquals(v,"FPS")?10*y+d:0;
}
static int parseLog(const unsigned char *data,U length,SCORE *score){
 if(length<3)return 0;
 Q hash=1469598103934665603ULL,sum=0;
 for(U i=0;i<length;i++)hash=(hash^data[i])*1099511628211ULL;
 int wide=data[0]==255&&data[1]==254;
 U pos=wide?2:(data[0]==239&&data[1]==187&&data[2]==191?3:0);
 int sep=0,field=-1,expected=-1;U n=0,lines=0;
 while(pos<length){
  char cell[80];int k=0,quote=0,col=0,bad=0;U value=0;
  if(!sep){
   int delim=',';
   for(U j=pos;j<length&&data[j]!=10&&data[j]!=13;j+=1+wide)
    if(data[j]==';'||data[j]==9){delim=data[j];break;}
   sep=delim;
  }
  while(1){
   int c=pos<length?data[pos]:10;
   if(wide&&pos+1<length&&data[pos+1])c='?';
   pos+=1+wide;
   if(c==34){quote=!quote;continue;}
   if((!quote&&c==sep)||c==10||c==13){
    cell[k]=0;
    if(field<0&&(asciiEquals(cell,"FPS")||asciiEquals(cell,"FPS(FPS)")||asciiEquals(cell,"FPS[FPS]")||asciiEquals(cell,"FRAMERATE(FPS)")||asciiEquals(cell,"FRAMERATE")))field=col;
    else if(field==col)value=readFPS(cell);
    k=0;col++;
    if(c==10||c==13){
     if(c==13&&pos<length&&data[pos]==10)pos+=1+wide;
     if(quote)bad=1;
     break;
    }
   }else if(c!=' '&&c!=9){
    if(k<79)cell[k++]=c>='a'&&c<='z'?c-32:c;
    else if(field==col)bad=1;
   }
  }
  if(field<0){if(++lines>20)return 0;sep=0;continue;}
  if(expected<0){expected=col;continue;}
  if(!bad&&col==expected&&value){sum+=value;n++;}
 }
 if(n<5)return 0;
 score->n=n;score->mean=(U)((sum+n/2)/n);score->hash=hash;return 1;
}
static void importLog(int slot){
 W path[520]={0},folder[300]={0};
 if(!SHGetFolderPathW(0,0x1c,0,0,folder))lstrcatW(folder,L"\\AMD\\CN");
 OFN dlg={.size=sizeof(OFN),.owner=mainwin,.filter=L"AMD CSV\0*.csv\0",.index=1,
 .file=path,.maxFile=COUNT(path),.dir=folder,.caption=slot?L"Замер с режимом":L"Замер без режима",.flags=0x8180c};
 if(!GetOpenFileNameW(&dlg))return;
 H f=CreateFileW(path,0x80000000,1,0,3,0x80,0);
 if(f==(H)-1)return warn(L"Завершите запись и выберите доступный CSV.");
 Q size=0;U got=0;SCORE v={0};int ok=0;
 if(GetFileSizeEx(f,&size)&&size>0&&size<=16*MB){
  H data=HeapAlloc(GetProcessHeap(),0,size);
  if(data){
   if(ReadFile(f,data,(U)size,&got,0)&&got==size)ok=parseLog(data,got,&v);
   HeapFree(GetProcessHeap(),0,data);
  }
 }
 CloseHandle(f);
 if(!ok)return warn(L"Нужен CSV до 16 МБ со столбцом FPS и минимум пятью положительными значениями.");
 if(v.hash==runs[1-slot].hash)return warn(L"Данные совпадают с другим замером. Выберите второй журнал.");
 runs[slot]=v;status(L"Усреднены положительные значения FPS из выбранного файла.");
}
static void comparePanel(void){
 box(24,78,902,364,18,CARD);
 head(48,100,581,L"Сравнение журналов AMD");
 btn(SHOWCSV,737,95,164,39,L"К настройкам AMD",0);
 txt(48,146,810,L"Запишите одну сцену дважды, с одинаковыми настройками, длительностью и интервалом замера.");
 txt(48,170,815,L"Ctrl + Shift + L — запись AMD. Включите метрику FPS. Отключите рендер Pulse на время сравнения.");
 for(int j=0;j<2;j++){
  int x=48+438*j;W line[92];
  box(x,217,414,114,12,SOFT);
  label(x+17,228,215,26,15,1,SUB,0,j?L"С игровым режимом":L"Без игрового режима");
  btn(FILEA+j,x+261,231,135,36,L"Выбрать CSV",2);
  if(runs[j].n)wsprintfW(line,L"%u,%u FPS   •   %u замеров",runs[j].mean/10,runs[j].mean%10,runs[j].n);
  else COPY(line,L"Нет данных");
  label(x+17,270,380,42,19,1,FG,0,line);
 }
 W info[160];int ready=runs[0].n&&runs[1].n;
 if(ready){
  int delta=(int)runs[1].mean-(int)runs[0].mean;
  U d=delta<0?-delta:delta;
  wsprintfW(info,L"Разница средних     %s%u,%u FPS",delta<0?L"−":delta?L"+":L"",d/10,d%10);
 }else COPY(info,L"Для сравнения выберите два журнала");
 label(48,351,836,36,21,1,ready?SKY:FG,0,info);
 txt(48,392,845,L"Среднее по положительным отсчётам. Разница между двумя прогонами может быть случайной.");
}
