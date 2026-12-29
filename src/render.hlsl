// Pulse 3 / SDR. Motion is estimated at the midpoint between two captures.
Texture2D<float4> prevTex : register(t0);
Texture2D<float4> nextTex : register(t1);
Texture2D<float4> fieldTex : register(t2);
SamplerState lin : register(s0);
cbuffer Params : register(b0) {
 float2 pixel;
 float2 outOrigin;
 uint inputRate;
 uint outputRate;
 uint synthRate;
 uint hud; uint demoFrame; uint3 unusedData;
};
struct Vertex { float4 position:SV_POSITION; float2 uv:TEXCOORD0; };
Vertex vs(uint id:SV_VertexID) {
 Vertex v;
 v.uv=float2((id<<1)&2,id&2);
 v.position=float4(v.uv*float2(2,-2)+float2(-1,1),0,1);
 return v;
}
float luma(float3 c){return dot(c,float3(.25,.6,.15));}
float errorAt(float2 p,float2 v) {
 float2 d=v*pixel*.5;
 return abs(luma(prevTex.SampleLevel(lin,p-d,0).rgb)-luma(nextTex.SampleLevel(lin,p+d,0).rgb));
}
float cost(float2 p,float2 v){
 float2 a=pixel*float2(2,2),b=float2(a.x,-a.y);
 return (errorAt(p-a,v)+errorAt(p+a,v)+errorAt(p+b,v)+errorAt(p-b,v)+errorAt(p,v))*.2
       + dot(v,v)*.000025;
}
float4 flow(Vertex i):SV_Target {
 float2 p=i.uv, best=float2(0,0);
 float zero=cost(p,best),err=zero;
 if(zero<.009) return float4(0,0,1,1);
 [loop] for(int stepSize=8;stepSize>0;stepSize/=2){
  float2 center=best;
  [loop] for(int j=0;j<8;j++){
   int idx=j+(j>=4?1:0);
   float2 d=center+float2(idx%3-1,idx/3-1)*stepSize;
   float e=cost(p,d);
   if(e<err){best=d;err=e;}
  }
 }
 float confidence=saturate(1.0-err*6.0);
 return float4(best,confidence,1);
}
// 3 by 5 bitmap glyphs. IN, OUT and FG count frames actually consumed/submitted.
uint digit(uint n){
 if(n==0)return 31599; if(n==1)return 29850; if(n==2)return 29671;
 if(n==3)return 31207; if(n==4)return 18925; if(n==5)return 31183;
 if(n==6)return 31695; if(n==7)return 18727; if(n==8)return 31727;
 return 31215;
}
uint glyph(uint k,uint group){
 if(group==0)return k==0?29847u:(k==1?23549u:0u);
 if(group==1)return k==0?31599u:(k==1?31597u:9367u);
 return k==0?4815u:(k==1?31567u:0u);
}
float3 overlayText(float3 c,float2 at){
 float2 q=at-outOrigin-float2(10,10);
 if(hud==0||any(q<0)||q.x>=286||q.y>=31)return c;
 uint x=(uint)q.x, y=(uint)q.y, g=x/96;
 uint v=min(999u,g==0?inputRate:(g==1?outputRate:synthRate));
 float3 bg=c*.13+float3(.025,.038,.06);
 if(x%96<7||y<8||y>=23)return bg;
 uint cell=(x%96-7)/12, dx=((x%96-7)%12)/3;
 if(dx>=3||cell>=7)return bg;
 uint mask=0;
 if(cell<3)mask=glyph(cell,g);
 if(cell==4&&v>=100)mask=digit(v/100);
 if(cell==5&&v>=10)mask=digit((v/10)%10);
 if(cell==6)mask=digit(v%10);
 bool on=((mask>>(((y-8)/3)*3+dx))&1u)!=0;
 return on?(cell<3?float3(.60,.78,.9):float3(.75,1,.43)):bg;
}
float3 sharpen(float2 p,float3 c){
 float2 x=float2(pixel.x,0),y=float2(0,pixel.y);
 float3 m=(nextTex.SampleLevel(lin,p+x,0).rgb+nextTex.SampleLevel(lin,p-x,0).rgb
          +nextTex.SampleLevel(lin,p+y,0).rgb+nextTex.SampleLevel(lin,p-y,0).rgb)*.25;
 return saturate(c+clamp(.24*(c-m),-.034,.034));
}
float4 original(Vertex i):SV_Target {
 float3 c=nextTex.SampleLevel(lin,i.uv,0).rgb;
 return float4(overlayText(sharpen(i.uv,c),i.position.xy),1);
}
float4 middle(Vertex i):SV_Target {
 float2 p=i.uv;
 float3 motion=fieldTex.SampleLevel(lin,p,0).xyz;
 float2 shift=motion.xy*pixel*.5;
 float3 a=prevTex.SampleLevel(lin,p-shift,0).rgb;
 float3 b=nextTex.SampleLevel(lin,p+shift,0).rgb;
 float3 refColor=nextTex.SampleLevel(lin,p,0).rgb;
 float3 past=prevTex.SampleLevel(lin,p,0).rgb;
 float3 diff=abs(a-b);
 float trust=saturate(motion.z)*saturate(1.15-max(diff.r,max(diff.g,diff.b))*2.7);
 // Preserve static text, suppress ghosts on cuts and disocclusions.
 if(all(abs(refColor-past)<.018))trust=0;
 return float4(overlayText(lerp(refColor,(a+b)*.5,trust),i.position.xy),1);
}
// Independent 30 Hz test input. Exercises the interpolation and output passes only.
float3 marker(float2 p, float speed, float time, float3 color){
 float2 d=float2(frac((p.x-time*speed)/368.0+.5)*368.0-184.0,p.y);
 float r=length(d);
 float3 c=color*(.13*exp(-r*r/3600.0)+.7*saturate(1.0-abs(r-42.0)*.5));
 c+=color*saturate(36.0-r)*(.7+.24*cos((d.x+d.y)*.17));
 c+=float3(.65,.75,.9)*saturate(2.0-abs(d.x+abs(d.y)*.78-7.0))*saturate(14.0-abs(d.y));
 return c;
}
float4 pattern(Vertex i):SV_Target {
 float2 p=i.uv*float2(960,540);
 float t=demoFrame/30.0;
 float3 c=float3(.035,.056,.09);
 float2 grid=abs(frac(p/40.0)-.5);
 c+=.035*saturate(1.0-50.0*min(grid.x,grid.y));
 c+=marker(p-float2(0,151),120,t,float3(.66,.95,.32));
 c+=marker(p-float2(0,283),240,t,float3(.22,.82,.97));
 c+=marker(p-float2(0,415),-360,t,float3(.69,.53,.99));
 float2 b=p-float2(438,40);
 if(all(b>=0)&&all(b<float2(80,25))){
  uint index=(uint)b.x/20, x=((uint)b.x%20)/5;
  uint ch=index==1?29391u:(index==2?31183u:9367u);
  if(x<3&&((ch>>(3*((uint)b.y/5)+x))&1u)!=0)c=float3(.85,.94,1);
 }
 return float4(c,1);
}
