"""Run the HLSL motion search and interpolation math with a CPU texture sampler."""
from pathlib import Path
import subprocess as sp
source=(Path(__file__).resolve().parents[1]/'render.hlsl').read_text()
math=source[source.index('float errorAt'):source.index('// 3 by 5')]
math=math.replace('[loop]','').replace(':SV_Target','').replace('.rgb','')
middle=source[source.index('float4 middle'):source.index('// Independent')]
middle=middle.replace(':SV_Target','').replace('.rgb','').replace('.xyz','')
code=r'''
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cassert>
using namespace std;
struct float2 {
 float x,y;
 float2(float a=0,float b=0):x(a),y(b){}
 float2 operator+(float2 b)const{return {x+b.x,y+b.y};}
 float2 operator-(float2 b)const{return {x-b.x,y-b.y};}
 float2 operator*(float2 b)const{return {x*b.x,y*b.y};}
 float2 operator*(float b)const{return {x*b,y*b};}
};
float dot(float2 a,float2 b){return a.x*b.x+a.y*b.y;}
struct float3 {
 float r,g,b,z;float2 xy;
 float3(float h=0):r(h),g(h),b(h),z(h),xy(0,0){}
 float3(float2 vec,float conf):r(vec.x),g(vec.y),b(conf),z(conf),xy(vec){}
 float3 operator-(float3 o)const{return r-o.r;}
 float3 operator+(float3 o)const{return r+o.r;}
 float3 operator*(float f)const{return r*f;}
 bool operator<(float f)const{return r<f;}
};
struct float4{
 float3 rgb;
 float4(float a,float b,float c,float d):rgb(float2(a,b),c){}
 float4(float2 a,float c,float d):rgb(a,c){}
 float4(float3 a,float d):rgb(a){}
};
float saturate(float f){return clamp(f,0.f,1.f);}
float luma(float3 c){return c.r;}
float3 abs(float3 a){return fabs(a.r);}
float3 lerp(float3 a,float3 b,float t){return a.r*(1-t)+b.r*t;}
float3 overlayText(float3 c,float2){return c;}
bool all(bool t){return t;}
float2 pixel(1,1); int lin=0;
struct Vertex {float2 uv;struct {float2 xy;} position;};
struct Plane{
 float shift;
 float3 SampleLevel(int,float2 p,int){return .5f+.31f*sin((p.x-shift)*.18f)+.17f*cos(p.y*.21f);}
}prevTex{0},nextTex{8};
struct Field{float3 v;float3 SampleLevel(int,float2,int){return v;}}fieldTex;
'''
code+=math+middle+r'''
int main(){
 int ok=0,both=0;
 for(int x=0;x<160;x++)for(int y=0;y<40;y++){
  Vertex i{{float(x),float(y)}};
  nextTex.shift=0;float4 stationary=flow(i);
  assert(stationary.rgb.xy.x==0&&stationary.rgb.xy.y==0);
  nextTex.shift=8;fieldTex.v=flow(i).rgb;
  float mid=middle(i).rgb.r;
  float start=prevTex.SampleLevel(0,i.uv,0).r, end=nextTex.SampleLevel(0,i.uv,0).r;
  Plane ref{4};float truth=ref.SampleLevel(0,i.uv,0).r;
  if(fabs(start-end)>.1&&fabs(truth-end)>.05){
    both++;ok+=fabs(mid-truth)<.02;
  }
 }
 printf("Synthetic 8px horizontal shift: %d / %d tested foreground samples agree with 4px reference (tolerance 0.02)\n",ok,both);
 assert(ok>both*.85&&both>500);
}
'''
Path('motion.cpp').write_text(code)
sp.run(['g++','-std=c++17','-O2','motion.cpp','-o','motion'],check=True)
sp.run(['./motion'],check=True)
