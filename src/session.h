static void stopSession(S reason,int reveal){
 if(!play.active)return;
 play.active=0;
 if(play.mode==FX)shutdownFx();
 int failed=0;
 if(play.thumbnail)DwmUnregisterThumbnail(play.thumbnail);
 if(play.overlay)DestroyWindow(play.overlay);
 if(play.changed&&ChangeDisplaySettingsW(&play.saved,0)!=0){
  if(ChangeDisplaySettingsW(0,0)!=0)failed=1;
 }
 if(play.position&&live(&play.game)){
  RECT r=play.oldRect;
  if(!SetWindowPos(play.game.win,play.top?TOPMOST:(H)-2,r.l,r.t,r.r-r.l,r.b-r.t,0x4010))failed=1;
 }
 if(play.boost&&GetPriorityClass(play.process)==0x8000&&!SetPriorityClass(play.process,play.oldPriority))failed=1;
 if(play.process)CloseHandle(play.process);
 play=(SESSION){0};
 display();
 if(reveal){ShowWindow(mainwin,9);SetForegroundWindow(mainwin);}
 if(page<=RAM)refreshApps();
 if(fxStats[0]){status(fxStats);fxStats[0]=0;}else status(reason);
 if(failed&&reveal)warn(L"Не всё удалось вернуть. Проверьте разрешение в параметрах дисплея Windows и перезапустите игру.");
}
static int chooseMode(MODE *out,int w,int h,MODE *base){
 MODE m;U best=0;
 for(U i=0;i<4096;i++){
  m=(MODE){.size=sizeof(MODE)};
  if(!EnumDisplaySettingsW(0,i,&m))break;
  if(sameMode(&m,w,h,base)&&m.hz>best){*out=m;best=m.hz;if(best==base->hz)break;}
 }
 return best&&ChangeDisplaySettingsW(out,2)==0;
}
static void failSession(S why){stopSession(L"Сеанс не запущен.",1);warn(why);}
static void startSession(void){
 RECT r;MODE target={0};POINT origin={0};
 if(play.active){stopSession(L"Сеанс завершён.",1);return;}
 if(!live(&game)||!GetClientRect(game.win,&r)){refreshApps();warn(L"Сначала выберите окно игры в списке слева.");return;}
 if(method!=PRIORITY&&!hotStop){warn(L"Ctrl + Alt + F10 занято другой программой. Освободите сочетание и перезапустите Pulse.");return;}
 if(IsIconic(game.win)||!IsWindowVisible(game.win)||IsHungAppWindow(game.win)){
  warn(L"Разверните игру из панели задач и вернитесь в Pulse. Окно должно отвечать.");return;
 }
 display();
 game.w=r.r;game.h=r.b;
 if(method!=PRIORITY&&(r.r<160||r.b<100||r.r>sw||r.b>sh||IsZoomed(game.win))){
  warn(L"Переведите игру в обычный оконный режим с разрешением меньше экрана.");return;
 }
 int change=method==EXCLUSIVE&&(sw!=r.r||sh!=r.b);
 if(method==EXCLUSIVE){
  if(GetSystemMetrics(80)!=1){warn(L"Для смены разрешения нужен один активный монитор. Попробуйте «Вписать».");return;}
  if(!currentMode(&play.saved)||!GetWindowRect(game.win,&play.oldRect)||!ClientToScreen(game.win,&origin))return warn(L"Windows не сообщила параметры экрана.");
  if(change){
   if(!hotKeep)return warn(L"Ctrl + Alt + F9 занято. Выберите «Вписать» или освободите сочетание.");
   if(!chooseMode(&target,r.r,r.b,&play.saved))return warn(L"Точный режим для размера окна не найден. Задайте в игре 1280 × 720 либо выберите «Вписать».");
   W msg[360];
   wsprintfW(msg,L"Временно переключить экран на %u × %u, %u Гц?\n\nПодтвердите картинку за 15 секунд клавишами Ctrl + Alt + F9. Без подтверждения вернётся исходный режим.\n\nЗавершить сеанс — Ctrl + Alt + F10.",target.w,target.h,target.hz);
   if(!ask(msg))return;
  }
 }
 if(method==FX){
  if(!ask(L"Запустить рендер окна через Direct3D 11?\n\nДля клавиатуры или геймпада. Щелчок по экрану завершит показ. Возможны задержка и артефакты.\n\nCtrl + Alt + F7 — генерация, F6 с теми же клавишами — счётчик. Выход — Ctrl + Alt + F10."))return;
 }
 if(method==FIT||method==INTEGER){
  RECT dest=fit(r.r,r.b,sw,sh,method==INTEGER);
  if(dest.r-dest.l<=r.r)return warn(L"Для увеличения нужно меньшее окно. Для целого ×2 уменьшите обе стороны минимум вдвое.");
  if(!ask(L"Режим для клавиатуры или геймпада. Курсор не пересчитывается.\n\nВыход — Ctrl + Alt + F10 или щелчок по изображению. При чёрном экране переключитесь на «Экран».\n\nНачать?"))return;
 }
 H p=verified(&game,0x200);
 if(!p&&method!=PRIORITY)p=verified(&game,0);
 if(!p)return warn(L"Нет доступа к окну. Выберите обычную игру без защиты от внешнего управления.");
 play.active=1;play.process=p;play.game=game;play.mode=method;play.start=GetTickCount64();
 if(boost||method==PRIORITY){
  play.oldPriority=GetPriorityClass(p);
  if(play.oldPriority==0x20||play.oldPriority==0x4000||play.oldPriority==0x40)
   play.boost=SetPriorityClass(p,0x8000);
  if(method==PRIORITY&&!play.boost)return failSession(L"Приоритет уже повышен или игра запрещает изменение.");
 }
 if(method==EXCLUSIVE){
  play.top=!!(GetWindowLongW(game.win,-20)&8);
  if(change){
   if(ChangeDisplaySettingsW(&target,4)!=0)return failSession(L"Драйвер отклонил смену режима.");
   play.changed=1;display();
   if(sw!=r.r||sh!=r.b)return failSession(L"Разрешение отличается от выбранного. Выполнен откат.");
  }
  RECT old=play.oldRect;
  play.position=1;
  if(!SetWindowPos(game.win,TOPMOST,old.l-origin.x,old.t-origin.y,old.r-old.l,old.b-old.t,0x4010))
   return failSession(L"Игра не разрешила переместить окно.");
  if(change){
   play.confirm=1;play.deadline=GetTickCount64()+15000;
   play.overlay=CreateWindowExW(0x08000088,OVERLAY,0,0x80000000,(sw-472)/2,16,472,56,0,0,instance,0);
   if(!play.overlay)return failSession(L"Не удалось показать панель подтверждения.");
  }
 }else if(method==FX){
  play.overlay=CreateWindowExW(0x08000088,OVERLAY,0,0x80000000,0,0,sw,sh,0,0,instance,0);
  if(!play.overlay)return failSession(L"Не удалось создать окно рендера.");
  if(!initFx())return failSession(fxFailure);
 }else if(method!=PRIORITY){
  RECT dest=fit(r.r,r.b,sw,sh,method==INTEGER);
  play.overlay=CreateWindowExW(0x08000088,OVERLAY,0,0x80000000,0,0,sw,sh,0,0,instance,0);
  THUMB t={.flags=1|4|8|16,.dest=dest,.opacity=255,.visible=1,.client=1};
  if(!play.overlay||DwmRegisterThumbnail(play.overlay,game.win,&play.thumbnail)<0||DwmUpdateThumbnailProperties(play.thumbnail,&t)<0)
   return failSession(L"Windows не смогла масштабировать это окно. Используйте «Экран».");
 }
 SetForegroundWindow(game.win);
 ShowWindow(mainwin,6);
 if(play.overlay&&method!=FX)SetWindowPos(play.overlay,TOPMOST,0,0,0,0,0x53);
 status(play.boost?L"Сеанс активен. Приоритет повышен. Выход — Ctrl + Alt + F10.":L"Сеанс активен. Приоритет без изменений. Выход — Ctrl + Alt + F10.");
}
static void keepMode(void){
 if(!play.active||!play.confirm)return;
 play.confirm=0;DestroyWindow(play.overlay);play.overlay=0;SetForegroundWindow(play.game.win);
}
static void watchdog(void){
 if(!play.active)return;
 Q now=GetTickCount64();
 if(fx.demo){
  if(now-play.start>1500&&GetForegroundWindow()!=play.overlay)stopSession(L"Тест завершён.",0);
  return;
 }
 H w=play.game.win;
 if(!live(&play.game)||!IsWindowVisible(w))return stopSession(L"Окно игры закрыто. Сеанс завершён.",1);
 if(play.confirm){
  if(now>=play.deadline)return stopSession(L"Нет подтверждения. Разрешение восстановлено.",1);
  InvalidateRect(play.overlay,0,0);
 }
 if(play.mode==PRIORITY||now-play.start<1500)return;
 RECT r;POINT pt={0};
 if(IsIconic(w)||GetForegroundWindow()!=w)return stopSession(L"Масштабирование остановлено при смене окна.",0);
 if(!GetClientRect(w,&r)||r.r!=play.game.w||r.b!=play.game.h||
  (play.mode==EXCLUSIVE&&(!ClientToScreen(w,&pt)||pt.x<-2||pt.x>2||pt.y<-2||pt.y>2)))
  stopSession(L"Размер или позиция окна изменились. Попробуйте другой режим.",1);
}

static void startDemo(void){
 if(play.active||!hotStop)return;
 if(!ask(L"Запустить тест на 30 кадров/с без игры?\n\nCtrl + Alt + F7 — сравнить с генерацией и без неё. Щелчок или Ctrl + Alt + F10 — выход.\n\nТест проверяет рендер и счётчик. Скорость игры он не измеряет."))return;
 play.active=1;play.mode=FX;play.game.w=960;play.game.h=540;fx.demo=1;
 play.overlay=CreateWindowExW(0x88,OVERLAY,0,0x80000000,0,0,sw,sh,0,0,instance,0);
 if(!play.overlay)return failSession(L"Нет окна для проверки.");
 if(!initFx())return failSession(fxFailure);
}
