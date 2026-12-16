#include <cstdio>
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstdint>
#include <thread>
#include <cstdlib>
#include <atomic>
using namespace std;
typedef float V __attribute__((ext_vector_type(3)));
struct alignas(16) Ray {float x,y,z,tmin,dx,dy,dz,tm,tmax;unsigned mask,id,flags;};
struct alignas(16) Hit {float nx,ny,nz,u,v;unsigned prim,geo,inst[6];};
struct alignas(16) RH {Ray r;Hit h;};
using P=void*;
extern "C"{
P rtcNewDevice(const char*);
P rtcNewScene(P);
P rtcNewGeometry(P,int);
void rtcCommitGeometry(P);
void rtcReleaseGeometry(P);
void rtcReleaseScene(P);
void rtcCommitScene(P);
unsigned rtcAttachGeometry(P,P);
void rtcIntersect1(P,RH*,P);
void rtcOccluded1(P,Ray*,P);
P rtcSetNewGeometryBuffer(P,int,unsigned,unsigned,size_t,size_t);
void rtcSetSceneBuildQuality(P,int);
}
V vec(float x,float y,float z){return V{x,y,z};}
V vec(float a){return vec(a,a,a);}
float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V norm(V a){return a* (1.f/sqrtf(max(1e-15f,dot(a,a))));}
V cross(V a,V b){return a.yzx*b.zxy-a.zxy*b.yzx;}
V mix(V a,V b,float n){return a+(b-a)*n;}
float sat(float a){return min(1.f,max(0.f,a));}
float sq(float a){return a*a;}
float sm(float a,float b,float x){float p=sat((x-a)/(b-a));return p*p*(3-2*p);}
Ray ray(V o,V d,float t=999){return {o.x,o.y,o.z,.001f,d.x,d.y,d.z,0,t,~0u,0,0};}
