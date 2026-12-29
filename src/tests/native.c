// Real system calls and offscreen rendering. No changes to display, power or files.
#include <stdio.h>
#include "../pulse.c"

#define REQUIRE(expr) do { if(!(expr)) { \
    fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#expr); return 1; \
} } while(0)
#define HR(expr) do { int result=(expr); if(result<0){ \
    fprintf(stderr,"FAIL line %d: %s returned %08X\n",__LINE__,#expr,(U)result);return 1; \
} }while(0)

extern int D3D11CreateDevice(H,U,H,U,const U*,U,U,H*,U*,H*);
typedef struct {H data; U pitch,depth;} MAPPED;
enum { W_IN=320, H_IN=180, W_OUT=480, H_OUT=270 };

static int renderCheck(void){
    // WARP provides a software device on the build host, with no monitor required.
    U level=0xb000;
    HR(D3D11CreateDevice(0,5,0,32,&level,1,7,&fx.device,0,&fx.ctx));
    fx.demo=1;
    fx.view=(VIEWPORT){0,0,W_OUT,H_OUT,0,1};
    fx.small=(VIEWPORT){0,0,(W_IN+7)/8,(H_IN+7)/8,0,1};
    fx.params.dx=1.0f/W_IN;
    fx.params.dy=1.0f/H_IN;
    HR(initPipeline(W_IN,H_IN));
    REQUIRE(fx.pattern && fx.mid && fx.ps && fx.flow && fx.vs);
    VIEWPORT input={0,0,W_IN,H_IN,0,1};
    H color=0,staging=0;
    TEXDESC desc={W_OUT,H_OUT,1,1,87,1,0,0,32,0,0};
    HR(CALL(fx.device,5,&desc,(H)0,&color));
    HR(CALL(fx.device,9,color,(H)0,&fx.target));
    desc.usage=3; desc.bind=0; desc.cpu=0x20000;
    HR(CALL(fx.device,5,&desc,(H)0,&staging));
    static unsigned char previous[W_OUT*H_OUT];
    for(int pass=0;pass<3;pass++){
        if(pass<2){
            fx.index=pass;
            fx.params.demoFrame=pass;
            VOIDCALL(fx.ctx,48,fx.cb,0,(H)0,&fx.params,0,0);
            drawPass(fx.demoTarget[pass],fx.pattern,&input,0);
        }else drawPass(fx.fieldTarget,fx.flow,&fx.small,0);
        float clear[4]={0};
        VOIDCALL(fx.ctx,50,fx.target,clear);
        drawPass(fx.target,pass==2?fx.mid:fx.ps,&fx.view,pass==2);
        VOIDCALL(fx.ctx,47,staging,color);
        MAPPED map={0};
        HR(CALL(fx.ctx,14,staging,0,1,0,&map));
        REQUIRE(map.data && map.pitch>=W_OUT*4);
        int bright=0,changed=0;
        for(int y=0;y<H_OUT;y++){
            unsigned char *row=(unsigned char*)map.data+y*map.pitch;
            for(int x=0;x<W_OUT;x++){
                int green=row[x*4+1],pos=y*W_OUT+x;
                if(green>80)bright++;
                if(previous[pos]!=green)changed++;
                previous[pos]=(unsigned char)green;
            }
        }
        VOIDCALL(fx.ctx,15,staging,0);
        printf("D3D pass %d: %d bright, %d changed pixels\n",pass,bright,changed);
        REQUIRE(bright>200 && bright<W_OUT*H_OUT/2 && changed>20);
    }
    release(staging);release(color);
    shutdownFx();
    REQUIRE(!fx.device&&!fx.ctx);
    puts("PASS D3DCompile, WARP, moving scene, upscale, intermediate frame and readback");
    return 0;
}
static int modeCheck(void){
    // Exercise only this test process. No game, saved profiles or power changes.
    U pid=GetCurrentProcessId();
    H proc=OpenProcess(0x101200,0,pid);
    REQUIRE(proc);
    U before=GetPriorityClass(proc);
    REQUIRE(before && SetPriorityClass(proc,32));
    H owned=OpenProcess(0x101200,0,pid);
    REQUIRE(owned);
    flags=NICE;
    protectedGame=pid;
    beginMode(0);
    attachProcess(owned,pid,L"NativeTests.exe",1);
    REQUIRE(GetPriorityClass(proc)==0x8000 && verifyMode()==1);
    endMode(1);
    REQUIRE(!mode.on && GetPriorityClass(proc)==32);
    REQUIRE(SetPriorityClass(proc,before));
    REQUIRE(CloseHandle(proc));
    puts("PASS temporary priority and rollback on test process");
    return 0;
}
int main(void){
    Q idle,kernel,user;
    REQUIRE(GetSystemTimes(&idle,&kernel,&user));
    sample();
    REQUIRE(mem.total>0 && mem.total>=mem.avail && mem.load<=100);
    H proc=OpenProcess(0x1000,0,GetCurrentProcessId());
    REQUIRE(proc && born(proc) && GetPriorityClass(proc));
    REQUIRE(CloseHandle(proc));
    REQUIRE(allowGame(L"C:\\Game\\game.exe") && !allowGame(L"chrome.exe"));
    REQUIRE(!allowGame(L"steam.exe") && !allowGame(L"explorer.exe"));
    FILEINFO file={.low=20,.write={.low=1},.name=L"test.TMP"};
    Q week=7ULL*864000000000ULL;
    REQUIRE(eligible(&file,week+1) && !eligible(&file,week));
    REQUIRE(automaticTemp(file.name) && !automaticTemp(L"report.log") && !automaticTemp(L"crash.dmp"));
    file.flags=0x400;
    REQUIRE(!eligible(&file,week+1));
    file.flags=0;file.created.low=2;
    REQUIRE(!eligible(&file,week+1));
    RECT r=fit(800,600,1920,1080,0);
    REQUIRE(r.l==240&&r.r==1680&&r.b==1080);
    static const unsigned char csv[]="GPU;FPS\n89;30,5\n91;29,5\n92;30\n88;30\n99;30\n90;0";
    SCORE score={0};
    REQUIRE(parseLog(csv,sizeof csv-1,&score)&&score.n==5&&score.mean==300);
    REQUIRE(!parseLog(csv,14,&score));
    puts("PASS Win32 memory, CPU, process, selection, Temp, aspect ratio and AMD CSV");
    REQUIRE(modeCheck()==0);
    return renderCheck();
}
