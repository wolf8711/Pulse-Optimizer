#pragma once
static int min2(int a,int b){return a<b?a:b;}
static int max2(int a,int b){return a>b?a:b;}
static RECT fit(int w,int h,int sw,int sh,int integer){
 RECT r={0};
 if(w<=0||h<=0||sw<=0||sh<=0)return r;
 int dw=sw,dh=(I)sw*h/w;
 if(integer){
  int k=min2(sw/w,sh/h);
  if(!k)return r;
  dw=w*k;dh=h*k;
 }else if(dh>sh){dh=sh;dw=(I)sh*w/h;}
 r.l=(sw-dw)/2;r.t=(sh-dh)/2;r.r=r.l+dw;r.b=r.t+dh;
 return r;
}
static Q ticks(FT f){return ((Q)f.high<<32)|f.low;}
static Q bytes(FILEINFO *f){return ((Q)f->high<<32)|f->low;}
static int eligible(FILEINFO *f,Q now){
 Q last=ticks(f->write);
 if(ticks(f->created)>last)last=ticks(f->created);
 if(!last||last>now||now-last<7ULL*864000000000ULL||!bytes(f))return 0;
 if(f->flags&(0x1|0x2|0x4|0x10|0x40|0x400|0x1000))return 0;
 int n=lstrlenW(f->name);
 if(n<5)return 0;
 for(int k=0;k<n;k++)if(f->name[k]=='/'||f->name[k]=='\\'||f->name[k]==':'||f->name[k]=='?'||f->name[k]=='*')return 0;
 S ext=f->name+n-4;
 return !lstrcmpiW(ext,L".tmp")||!lstrcmpiW(ext,L".log")||!lstrcmpiW(ext,L".dmp");
}
static int sameMode(MODE *m,int w,int h,MODE *base){
 return m->w==(U)w&&m->h==(U)h&&m->bits==base->bits&&m->orientation==base->orientation&&
 !(m->flags&2)&&m->hz>=50&&m->hz<=base->hz;
}
static int cpuPercent(Q idle,Q kernel,Q user){
 Q total=kernel+user;
 return total&&idle<=total?(int)(100*(total-idle)/total):0;
}
