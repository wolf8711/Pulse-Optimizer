static U normalBrowser=32,scheme=123,refused,ended,available=1,battery,recoveryValue;
static int library,other,denyNice,secondRun;
static GUID plan;
static W gamePath[520];
U PowerGetActiveScheme(H root,GUID**out){plan.a=scheme;*out=&plan;return 0;}
H LocalFree(H ptr){return 0;}
U PowerSetActiveScheme(H root,const GUID*p){
 if(p->a==0x8c5e7fda){ if(refused)return 1;plan=*p;}
 scheme=p->a;return 0;
}
int GetSystemPowerStatus(void *buf){*(unsigned char*)buf=!battery;return 1;}
U WaitForSingleObject(H h,U t){CHECK(h==G||h==R);return h==G&&ended?0:258;}
int RegSetKeyValueW(H root,S key,S name,U type,const void*buf,U size){
 CHECK(type==3);
 if(!lstrcmpiW(name,L"Games"))lstrcpynW(gamePath,buf,520);
 if(!lstrcmpiW(name,L"RestorePlan"))recoveryValue=((const GUID*)buf)->a;
 return 0;
}
int RegGetValueW(H root,S k,S name,U flags,U*type,void*dest,U*size){
 if(!secondRun)return 2;
 if(!lstrcmpiW(name,L"Games")){lstrcpynW(dest,L"C:\\Game\\Rally.exe",520);return 0;}
 if(!lstrcmpiW(name,L"Settings")){*(U*)dest=11;return 0;}
 if(!lstrcmpiW(name,L"RestorePlan")){((GUID*)dest)->a=123;return 0;}
 return 2;
}
int GetOpenFileNameW(OFN*d){
 CHECK(d->size==152&&d->maxFile==520);
 if(!available)return 0;
 lstrcpynW(d->file,L"C:\\Game\\Rally.exe",520);return 1;
}
