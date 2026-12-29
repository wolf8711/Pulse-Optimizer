/* Model the WGC/Direct3D ABI and a 30 Hz source. Does not execute Windows DLLs. */
static int videoRun,started,finish,copies,drawCalls,presents,period,clockInit,closes,reads,NoFrames,rateCheck;
static Q qpc;
static H methods[16][56],*object[16];
#define OBJ(n) (&object[n])
enum {DEVIC,CONTEXT,SWAP,DX,INTER,ITEM,FACTORY,POOL,SESSION_,FRAME,SURFACE,ACCESS,TEXTURE,BLOB,CLOSER,OTHER};
static int simple(void){return 0;}
static int query(H o,const GUID *guid,H *out){
 *out=guid->a==0x30d5a829?OBJ(CLOSER):guid->a==0xa9b3d012?OBJ(ACCESS):OBJ(DX);return 0;
}
static int make4(H o,H a,H b,H *out){*out=OBJ(OTHER);return 0;}
static int make3(H o,H a,H *out){*out=OBJ(OTHER);return 0;}
static int make5(H o,H a,Q b,H c,H *out){CHECK(b==11);*out=OBJ(OTHER);return 0;}
static int makeItem(H o,H w,const GUID*id,H*out){CHECK(w==G&&id->a==0x79c3f95b);*out=OBJ(ITEM);return 0;}
static int extent(H o,POINT*s){*s=(POINT){1296,759};return 0;}
static int makePool(H o,H d,U fmt,int n,Q wh,H*out){
 CHECK(fmt==87&&n==2&&wh==(((Q)759<<32)|1296));*out=OBJ(POOL);return 0;
}
static int makeSession(H o,H i,H*out){CHECK(i==OBJ(ITEM));*out=OBJ(SESSION_);return 0;}
static int waitFrame(H o,H*out){
 if(NoFrames||reads>=43||qpc<(reads+1)*33333ULL){*out=0;return 0;}
 reads++;*out=OBJ(FRAME);return 0;
}
static int getTime(H o,Q*t){*t=qpc*10;return 0;}
static int getSurf(H o,H*out){*out=OBJ(SURFACE);return 0;}
static int getTex(H o,const GUID*id,H*out){CHECK(id->a==0x6f15aaf2);*out=OBJ(TEXTURE);return 0;}
static int getDesc(H o,U*d){d[0]=1296;d[1]=759;d[4]=87;return 0;}
static int copyTexture(H o,H target,U sub,U x,U y,U z,H src,U index,U *box){
 CHECK(src==OBJ(TEXTURE)&&box[0]==8&&box[1]==31&&box[3]==1288&&box[4]==751&&box[5]==1);copies++;return 0;
}
static int setParams(H o,H h,U i,H b,U *v,U j,U k){
 if(qpc>=1050000&&!rateCheck){
  CHECK(v[4]>=29&&v[4]<=31&&v[5]>=57&&v[5]<=61&&v[6]>=28&&v[6]<=31&&v[7]);
  printf("PASS: mock WGC timing, IN=%u OUT=%u FG=%u\n",v[4],v[5],v[6]);rateCheck=1;
 }
 if(reads>=40)CHECK(!v[7]);
 return 0;
}
static int present(H o,U sync,U flags){CHECK(sync==1);presents++;return 0;}
static int drawTri(H o,U count,U start){CHECK(count==3&&start==0);drawCalls++;return 0;}
static int closeRTMock(H o){closes++;return 0;}
static Q blobSize(H o){return 11;}
static H blobData(H o){return (H)"mock shader";}
static void setupMock(void){
 for(int i=0;i<16;i++){
  object[i]=methods[i];for(int j=0;j<56;j++)methods[i][j]=(H)simple;
  methods[i][0]=(H)query;
 }
#define F(i,j,f) methods[i][j]=(H)f
 F(DEVIC,3,make4);F(DEVIC,5,make4);F(DEVIC,7,make4);F(DEVIC,9,make4);
 F(DEVIC,12,make5);F(DEVIC,15,make5);F(DEVIC,23,make3);
 F(CONTEXT,13,drawTri);F(CONTEXT,46,copyTexture);F(CONTEXT,48,setParams);
 F(SWAP,9,make4);F(SWAP,8,present);F(INTER,3,makeItem);F(ITEM,7,extent);
 F(FACTORY,6,makePool);F(POOL,10,makeSession);F(POOL,7,waitFrame);
 F(FRAME,6,getSurf);F(FRAME,7,getTime);F(FRAME,8,extent);F(ACCESS,3,getTex);
 F(TEXTURE,10,getDesc);F(BLOB,3,blobData);F(BLOB,4,blobSize);F(CLOSER,6,closeRTMock);
#undef F
}
int D3D11CreateDeviceAndSwapChain(H a,U b,H c,U d,const U*f,U count,U ver,const void*s,H*swap,H*device,U*level,H*ctx){
 CHECK(*f==0xb000&&ver==7&&d==32);setupMock();*swap=OBJ(SWAP);*device=OBJ(DEVIC);*ctx=OBJ(CONTEXT);return 0;
}
int RoInitialize(U kind){clockInit++;return 0;}
void RoUninitialize(void){clockInit--;}
int CreateDirect3D11DeviceFromDXGIDevice(H d,H*out){*out=OBJ(DX);return 0;}
int WindowsCreateString(S s,U n,H*out){*out=(H)s;return 0;}
int RoGetActivationFactory(H n,const GUID*id,H*out){*out=id->a==0x589b103f?OBJ(FACTORY):OBJ(INTER);return 0;}
int D3DCompile(const void*src,Q len,const char*u,H a,H b,const char*e,const char*profile,U flags,U f,H*out,H*err){
 CHECK(len>3000&&profile[3]=='5');*out=OBJ(BLOB);return 0;
}
int QueryPerformanceCounter(Q *q){*q=qpc;return 1;}
int QueryPerformanceFrequency(Q*q){*q=1000000;return 1;}
U timeBeginPeriod(U p){period++;return 0;}
U timeEndPeriod(U p){period--;return 0;}
int PeekMessageW(MSG*m,H w,U a,U b,U remove){
 qpc+=1000;
 if(videoRun==2&&qpc>1250000){canvas(O,0x201,0,0);return 0;}
 if(reads>=35&&!finish){finish=presents;fn(M,0x312,5,0);fn(M,0x312,6,0);}
 if(qpc>1570000)NoFrames=1;
 CHECK(qpc<7500000);return 0;
}
static int simulateVideo(MSG*m){
 if(!started){
  started=1;fg=G;
  if(videoRun==2){click(434,36);click(840,437);CHECK(overlay&&priority==32);}
  else{fn(M,0x312,4,0);CHECK(overlay&&!thumb&&priority==32768);}*m=(MSG){0};return 1;
 }
 if(videoRun==2){reset();CHECK(!period&&!clockInit&&!reads&&presents>=72&&rateCheck);
  printf("PASS: synthetic scene, independent renderer and click exit\n");return 0;
 }
 reset();CHECK(!period&&!clockInit&&reads==43&&copies==43&&closes==45&&rateCheck);
 CHECK(presents==77&&drawCalls==111);
 printf("PASS: %d captures, %d presents, %d draws, HUD and x2 toggles, timeout teardown\n",reads,presents,drawCalls);return 0;
}
