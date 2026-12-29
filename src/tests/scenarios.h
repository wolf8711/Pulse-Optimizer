static void checkMode(void){
 const U fast=0x8c5e7fda;
 draw("home.svg");
 fg=M;click(251,251);CHECK(scheme==fast&&priority==32&&normalBrowser==0x4000&&recoveryValue==123);
 draw("ready.svg");click(251,251);CHECK(scheme==123&&normalBrowser==32&&!recoveryValue);
 battery=1;click(250,250);CHECK(scheme==123);click(250,250);battery=0;
 refused=1;click(250,250);CHECK(scheme==123&&normalBrowser==0x4000);click(250,250);refused=0;
 click(250,250);scheme=987;normalBrowser=64;click(250,250);CHECK(scheme==987&&normalBrowser==64);scheme=123;normalBrowser=32;
 available=0;click(830,380);CHECK(!gamePath[0]);available=1;
 click(410,111);CHECK(gamePath[0]);draw("saved.svg");
 click(708,395);fg=G;other=1;step(1800);CHECK(scheme==123);other=0;
 step(1800);CHECK(scheme==fast&&priority==32768);draw("on.svg");
 fg=R;step(1800);CHECK(scheme==fast&&priority==32768);
 scheme=123;priority=32;normalBrowser=32;draw("noop.svg");CHECK(mask);scheme=fast;priority=32768;normalBrowser=0x4000;
 fg=G;click(252,248);step(2000);CHECK(scheme==123&&priority==32&&normalBrowser==32);
 fn(M,0x312,3,0);CHECK(scheme==fast&&priority==32768);
 ended=1;priority=32;step(500);CHECK(scheme==123&&priority==32&&normalBrowser==32);ended=0;
 click(338,30);click(870,128);step(2000);CHECK(scheme==123);
 click(501,162);CHECK(!gamePath[0]);click(870,128);click(238,34);
 library=1;click(250,250);CHECK(scheme==fast&&priority==32768);
 fn(M,0x312,1,0);CHECK(scheme==123&&priority==32);library=0;
 denyNice=1;fn(M,0x312,3,0);CHECK(priority==32&&scheme==fast);
 click(251,251);denyNice=0;
 click(337,33);click(460,160);click(241,30);fg=M;
 click(875,166);click(875,241);click(250,250);CHECK(normalBrowser==0x4000&&scheme==123);
 click(250,250);click(875,166);click(875,241);
 printf("PASS: one-click boost, battery, unavailable scheme, user overrides, saved EXE, autofocus, Alt+Tab, stop lock, process exit, opt out, Steam, permissions, switches\n");
}
