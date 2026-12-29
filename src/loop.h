static void renderHotkey(void){
 if(play.active){stopSession(L"Рендер остановлен.",1);return;}
 H w=GetForegroundWindow();
 int oldPage=page;
 if(w==mainwin){action(TAB+GAME);method=FX;repaint();return;}
 page=GAME;refreshApps();
 for(int j=0;j<appCount;j++)if(apps[j].win==w){
  game=apps[j];method=FX;
  ShowWindow(mainwin,9);SetForegroundWindow(mainwin);
  startSession();return;
 }
 page=oldPage;if(page<=RAM)refreshApps();
 status(L"Не найдено доступное окно. Выберите его во вкладке «Рендер».");
}
static void messageLoop(void){
 MSG m;
 for(;;){
  if(!fx.running){
   if(GetMessageW(&m,0,0,0)<=0)break;
   TranslateMessage(&m);DispatchMessageW(&m);
   continue;
  }
  for(int j=0;j<24&&PeekMessageW(&m,0,0,0,1);j++){
   if(m.msg==18)return;
   TranslateMessage(&m);DispatchMessageW(&m);
   if(!fx.running)break;
  }
  if(!fx.running)continue;
  int r=renderStep();
  if(r<0){
   fxStats[0]=0;
   stopSession(L"Нет доступных кадров. Проверьте оконный режим или выберите «Вписать».",1);
  }else if(r>0)MsgWaitForMultipleObjectsEx(0,0,2,0x04ff,4);
 }
}
