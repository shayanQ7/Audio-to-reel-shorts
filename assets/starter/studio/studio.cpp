#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
#include "emb.hpp"
constexpr bool floodScene=false; // Enable only with the reference animation
#include <chrono>
using namespace std::chrono;
using Clock=steady_clock;
struct Mat{float a[16];V axis(int j)const{return vec(a[j*4],a[j*4+1],a[j*4+2]);}V apply(V v)const{return v.x*axis(0)+v.y*axis(1)+v.z*axis(2);}};
struct Vertex{float x,y,z,nx,ny,nz,u,v,id,q;};
struct Surface{int a,b,c;V pigment;int k;};
struct Idx{unsigned a,b,c;};
vector<Mat> m;
vector<Vertex> vs;
vector<Surface> ts;
vector<V> ns;
V *ps;
V pos,sun,ship,light,lantern1,lantern2;
Mat cam;
P device,world;
float t,day,dusk,focus,lens;
int W,H;
const float edge=26.25f;
float max3(V a){return max(a.x,max(a.y,a.z));}
float min3(V a){return min(a.x,min(a.y,a.z));}
float lum(V a){return dot(a,vec(.23,.65,.12));}
V vmax(V a,float b){return vec(max(a.x,b),max(a.y,b),max(a.z,b));}
float sqrlen(V v){return dot(v,v);}
V col(float a,float b,float c){return vec(a,b,c);}
float rand1(unsigned i){i^=i>>16;i*=0x7feb352du;i^=i>>15;i*=0x846ca68bu;i^=i>>16;return (i&65535u)/65535.f;}
float fract(float x){return x-floorf(x);}
float table[512][512];
float noise(float x,float y){
 int i=floorf(x),j=floorf(y);float u=x-i,v=y-j;u=u*u*(3-2*u);v=v*v*(3-2*v);
 float *a=table[j&511],*b=table[(j+1)&511];
 int h=(i+1)&511;i&=511;return (a[i]+(a[h]-a[i])*u)*(1-v)+(b[i]+(b[h]-b[i])*u)*v;
}
float fbm(float x,float y){return .53f*noise(x,y)+.27f*noise(-y*2.1f,x*2.1f)+.132f*noise(x*4.3f,y*4.3f)+.068f*noise(-y*9,x*9);}
float fifth(float a){return a*a*a*a*a;}
float power(float a,int n){while(n-->0)a*=a;return a;}
float st(float x,float y){
 int i=floorf(x),j=floorf(y);float k=table[i&511][j&511];if(k<.922)return 0;
 float r=sq(fract(x)-.5f)+sq(fract(y)-.5f);
 return (1+.32f*sinf(3*t+k*900))*(.001f/(r+.003f)+5.f*sm(.0029f,.0002f,r))*(.17f+.83f*fract(k*64));
}
#include <cstring>
#include <array>
struct Tex{
 int w=0,h=0;vector<unsigned char> buf;
 V sample(float u,float v,float& alpha){
 int ix=min(w-1,int(sat(u)*w)),iy=min(h-1,int(sat(1-v)*h));
 auto p=buf.data()+4*(iy*w+ix);
 alpha=p[3]*(1.f/255.f);
 V c=vec(p[0],p[1],p[2])*(1.f/255.f);return c*c;
 }
};
struct Part {int shape,stage,kind,map;float c[3],ux,uy;V color(){return vec(c[0],c[1],c[2]);}};
struct Raw{float x,y,z,nx,ny,nz,u,v;};
struct MeshData{vector<Raw> p;vector<Idx> i;};
struct Geo{V n;float u,v;};
struct Face{Idx q;int part;};
vector<Geo> geo;
vector<Face> faces;
vector<Tex> textures;
vector<Part> pieces;
vector<MeshData> shapes;
FILE* stream;
int stage,frm;
void readn(void* p,size_t size){if(size&&fread(p,1,size,stream)!=size)abort();}
int number(){int x;readn(&x,4);return x;}
float value(){float x;readn(&x,4);return x;}
template<class T>void readarr(vector<T>& a,int n){a.resize(n);readn(a.data(),n*sizeof(T));}
void raster(Tex& tex){tex.w=number();tex.h=number();readarr(tex.buf,4*tex.w*tex.h);}
unsigned char plates[14][1024*1024*3];
V samplePlate(int id,float u,float v){
 auto a=plates[id]+3*((int(floorf(1024*v))&1023)*1024+(int(floorf(1024*u))&1023));
 return vec(a[0],a[1],a[2])*.00392157f;
}
void init(){
 auto fp=fopen("surfaces.bin","rb");if(!fp||fread(plates,1,sizeof plates,fp)!=sizeof plates)abort();fclose(fp);
 device=rtcNewDevice("threads=2");
 for(int i=0;i<512;i++)for(int j=0;j<512;j++)table[i][j]=rand1(i*512+j);
 stream=fopen("movie.bin","rb");if(!stream)abort();
 int n=number(),p=number(),s=number();shapes.resize(n);textures.resize(s);
 for(auto& g:shapes){int v=number(),i=number();readarr(g.p,v);readarr(g.i,i);}
 readarr(pieces,p);
}
void step(bool build){
 frm=number();stage=number();t=frm/30.f;
 int parts=number(),tx=number();
 readn(&cam,64);lens=tanf(value()*.008726646f)/H;pos=cam.axis(3);
 focus=value();
 for(int i=0;i<tx;i++){int id=number();raster(textures[id]);}
 if(!build){fseek(stream,parts*68,SEEK_CUR);return;}
 struct Instance{float id;Mat m;};
 vector<Instance> batch;readarr(batch,parts);
 int vc=0,fc=0;
 for(auto &inst:batch){auto &g=shapes[pieces[int(inst.id)].shape];vc+=g.p.size();fc+=g.i.size();}
 world=rtcNewScene(device);rtcSetSceneBuildQuality(world,0);
 P group=rtcNewGeometry(device,0);
 ps=(V*)rtcSetNewGeometryBuffer(group,1,0,0x9003,16,vc);
 auto tris=(Idx*)rtcSetNewGeometryBuffer(group,0,0,0x5003,12,fc);
 geo.resize(vc);faces.resize(fc);
 int vi=0,fi=0;
 for(auto &inst:batch){
  int id=inst.id;auto &g=shapes[pieces[id].shape];auto& m=inst.m;
  V scale=vec(1/sqrlen(m.axis(0)),1/sqrlen(m.axis(1)),1/sqrlen(m.axis(2)));
  for(auto i:g.i){
   i.a+=vi;i.b+=vi;i.c+=vi;
   tris[fi]=i;faces[fi++]={i,id};
  }
  for(auto a:g.p){
   V local=vec(a.x,a.y,a.z);
   if(floodScene&&pieces[id].kind==48&&t>28&&t<29.95){
    float jaw=sm(28,28.23,t)*(1-sm(29.68,29.95,t))*(.5f+.35f*sin(t*28)+.15f*sin(t*45));
    local.y-=.146f*jaw*sm(1.7f,.54f,a.y)*sm(.87,1.95,a.z);
   }
   ps[vi]=m.axis(3)+m.apply(local);
   if(pieces[id].kind==26&&vc>0&&g.p.size()>6000){
    auto &q=ps[vi];
    float wave=sin(q.x*7+q.z*2+t*3)+.65f*cos(q.z*10+t*4-q.x*5);
    q.y+=wave*.022f+.073f*sin(q.x*1.44+q.z*1.74+t*2.4)+.055f*sin(q.z*2.38-q.x*.54+t*2.06);
   }
   if(pieces[id].kind==52){
     auto &q=ps[vi];
     const float offset=sin(id*12.f)*4,down=sqrtf(max(.001f,-q.y));
     float strength=sm(0,.42f,down);
     q.z+=strength*(.007f*sin(offset+29*down-21*t)+.004f*cos(offset*5+63*down-47*t));
     q.x+=strength*.014f*sin(offset*3+41*down-33*t);
   }
   if(pieces[id].kind==46&&a.y>.4f&&ps[vi].z>1.24f){
     auto &q=ps[vi];
     q.y+=.024f*sin(13*t+id)+.012f*sin(q.z*37+17*t);
   }
   geo[vi++]={norm(m.apply(vec(a.nx,a.ny,a.nz)*scale)),a.u,a.v};
  }
 }
 rtcCommitGeometry(group);rtcAttachGeometry(world,group);rtcReleaseGeometry(group);rtcCommitScene(world);
#ifdef COLONY_EXAMPLE
 dusk=sm(7.18,8.34,t)*(1-sm(9.42,10.65,t));
#else
 dusk=.25f+float(floodScene)*.32f*sm(20.2,21.3,t);
#endif
}
float intersect(V o,V d,RH& rh,float lim=155){
 rh.r=ray(o,d,lim);rh.h.geo=-1;rtcIntersect1(world,&rh,0);return rh.h.geo==~0u?10000.f:rh.r.tmax;
}
float vapor(float x,float y){
 float u=fbm(x,y);return .88f*u+.088f*fbm(x*13,y*13)+.032f*noise(x*74,y*74);
}
V cosmos(V ro,V d){
 float y=d.y+.11f;
 V sky=mix(vec(.7,.857,1.09),vec(.019,.104,.33),sm(-.06,.50,y));
 float x=atan2f(d.x,-d.z);
 float u=4.5f*x+15.23f+t*.0025f,v=y*6.2f+3.11f;
 float puff=vapor(u,v),edge=vapor(u-.041f,v+.079f);
 float mask=sm(.442,.57,puff)*sm(.02,.26,y);
 float shade=sm(-.045,.041,puff-edge);
 V cloud=mix(vec(.43,.55,.76),vec(3.2,2.65,1.84),shade);
 sky=mix(sky,cloud,mask);
 float sun=power(sat(dot(d,norm(vec(-.47,.39,-.91)))),3);
 sky+=vec(.37,.213,.09)*sun;
 sky=mix(sky,vec(1.22,1.05,.88),.75f*sm(.16,0,abs(d.y)));
  float evening=0.f;
 float radius=sqrlen(d-norm(vec(.183,.105,-1)));
 sky=mix(sky,sky*vec(1.32,.55,.34)+vec(.52,.143,.043)*expf(-radius*4.f)+vec(8,4.2,1.26)*sm(.0017,.0014,radius),evening);
 return sky;
}

bool blocked(V o,V d,float dist){
 for(int i=0;i<6;i++){
 RH h;float q=intersect(o,d,h,dist);if(q>=dist)return false;
 auto &f=faces[h.h.prim];auto &m=pieces[f.part];if(m.map<0)return true;
 float u=h.h.u,v=h.h.v,w=1-u-v,alpha=1;
 auto &a=geo[f.q.a],&b=geo[f.q.b],&c=geo[f.q.c];
 textures[m.map].sample(a.u*w+b.u*u+c.u*v,a.v*w+b.v*u+c.v*v,alpha);
 if(alpha>.47f)return true;
 o+=d*(q+.0002f);dist-=q+.0002f;if(dist<=.001f)return false;
 }
 return false;
}
V traceColor(V ro,V d,float &z,int bounce=0,int skip=0){
 RH h;z=intersect(ro,d,h);
 if(z>900)return ro.x>390?vec(.018,.028,.048):cosmos(ro,d);
 auto& f=faces[h.h.prim];auto& piece=pieces[f.part];
 auto &a=geo[f.q.a],&b=geo[f.q.b],&c=geo[f.q.c];
 float u=h.h.u,v=h.h.v,w=1-u-v;
 V p=ro+d*z;
 V n=norm(a.n*w+b.n*u+c.n*v);
 if(dot(n,d)>0)n=-n;
 float x=a.u*w+b.u*u+c.u*v,y=a.v*w+b.v*u+c.v*v;
 int kind=piece.kind;
 V al=piece.color();
 if(piece.map!=-1){
  auto &tex=textures[piece.map];
  float alpha=1;
  if(tex.w){
   V sample=tex.sample(fract(x*piece.ux),fract(y*piece.uy),alpha);
   if(alpha<.47f&&skip<6){
     float extra=0; V base=traceColor(p+d*.00012f,d,extra,bounce,skip+1);
     z+=extra;return base;
   }

   al*=sample;
  }
 }
 if(kind==14&&skip<10){
   float extra; V through=traceColor(p+d*.00012f,d,extra,bounce,skip+1);
   z+=extra;
   float band=.24f*sm(.21f,.012f,abs(x-y*.34f-.11f))+.32f*sm(.056f,0,abs(x-y*.34f-.371f));
   return through*vec(.988,.996,1)+vec(.055,.089,.105)*band;
 }
 if(kind==21)return mix(mix(vec(2,1.87,1.17),vec(.26,1.22,2.1),sat(p.y*.17)),vec(.014,.043,.18),dusk);
 if(floodScene&&kind==13&&p.z< -13)return al*.92f;
 if(kind==13)return al*(p.y>5.9?1.8f:5.f);
 if(kind==4)return al*1.8f;
 if(kind==7)return al*.26f;
 if(kind==8)return al*1.46f;
 if(kind==81)return vec(.014,.137,.206)+vec(.46,.92,1)*(.41*sat(n.y)+.72*power(1-sat(-dot(d,n)),1));
 if(kind==60&&ro.x>390)return al*vec(1.45,.995,.76)*(.81+.27*y)+al*vec(.06,.19,.38)*x;
 if(kind==60)return (1-.59f*0.f)*al*(1.16f+.55f*sm(.02,.92,y))*(vec(1,.973,.954)+vec(-.10,-.033,.075)*x);
 if(kind==61)return al*(.93f+.12f*noise(300*x,140*y));
 if(kind==67)return vec(.056,.117,.212)*(.38f+.97f*sm(1,4,p.y)+.33f*noise(4*p.x,4*p.y));
 if(kind==62)return al*3.5f;
 float nd=sat(-dot(n,d)),rim=fifth(1-nd);
 V rr=d+2*nd*n;
 float X=p.x+p.z*.47f,Y=p.y-p.z*.93f;
 if(kind==20)al*=.48f+fbm(X*1.4,Y*30);
 if(kind==22||kind==23){
 float grain=noise(X*143,Y*143);
 float rough=fbm(X*37,Y*37);
 al*=.32f+.86f*fbm(X*3,Y*9)+.86f*(rough-.32f)+.44f*(grain-.42f);
 al+=vec(.32,.21,.096)*sm(.74,.93,rough)*grain;
 if(kind==23)al*=1.7f;
 }
 if(kind==24)al*=.68f+.5f*noise(X*176,Y*176);
 if(kind==30||kind==31){
   float k=noise(X*212,Y*212);
   al*=.52f+.38f*k;
   if(kind==30)al*=.73f+.33f*noise(X*76,Y*76);
   else n=norm(n+vec(.16*(k-.5),0,.15*(noise(X*132,Y*164)-.5)));
 }
 if(kind==28){
   float g=noise(440*x,310*y)-.5;
   al*=1+.135f*g+.065f*noise(x*1024,y*6);
   n=norm(n+vec(.035*g,0,.035*(noise(x*230,y*340)-.5)));
 }
 if(kind==27||kind==29){
   float g=noise(135*x,83*y)-.5;
   al*=1+.21f*g;
   n=norm(n+vec(.03*g,.025*(noise(126*x,y*146)-.5),0));
 }
 if(kind==32)return vec(1.84,.79,.14)*(.38f+rim);
 if(kind==44)return mix(vec(10,4.4,1),vec(.062,.081,.11),float(floodScene)*sm(21.19,21.51,t));
 int idx=kind==41?0:kind==40?2:kind==15?4:kind==47||kind==45?6:kind==20?8:kind==43?12:-1;
 if(idx>=0){
   bool wall=abs(n.z)>.61f,side=abs(n.x)>.61f;
   float k=idx==0?.33f:idx==2?.425f:idx==4?1.67f:idx==6?2.2f:.7f;
   float u=(side?p.z:p.x)*k,v=(wall||side?-p.y:p.z)*k;
   if(idx==6||idx==8){u=x*.622f+.13f;v=y*.712f;}
   V diff=samplePlate(idx,u,v),q=samplePlate(idx+1,u,v)*2.f-1.f;
   if(idx==0)al=diff*diff*.82f;
   else if(idx==2)al*=.09f+3.08f*sq(lum(diff));
   else if(idx==4)al*=.42f+1.12f*lum(diff);
   else al*=.342f+1.65f*lum(diff);
   float strength=idx==0?.65f:idx==4?.31f:idx==2?.24f:.39f;
   n=norm(n+strength*(side?vec(0,q.y,q.x):wall?vec(q.x,q.y,0):vec(q.x,0,q.y)));
   nd=sat(-dot(n,d));rr=d+2*nd*n;
 }
 if(kind==42&&fract(2.5*(p.y+p.x))<.46f)al=vec(.032,.033,.027);
 if(kind==45)al*=.79f+.22f*noise(42*X,42*Y)+.136f*cos(483*x)*sin(251*y);
 if(kind==53)return vec(.085,.25,.33)+vec(.61,.8,.91)*(rim*.51f+sat(n.y)*.46f);
 if(kind==46||kind==52){
 bool falling=kind==52, pipe=p.z>.28f&&p.z<1.245f&&p.y<-1.89f;
 float a=pipe?p.y:p.z,b=pipe?p.z:p.y;
 float speed=falling?1.95f:pipe?.95f:.29f;
 float along=b+speed*t;
 float eddy=noise(a*11+1.6*t,b*6+t);
 float turbulence=fbm(22*a+eddy*1.4f,along*(falling?2.4f:7.2f));
 float fine=noise(a*104+eddy*4,along*(falling?12:40));
 float top=pipe?0.f:sm(.961,1,y);
 float side=sat(5*min(x,1-x));
 float bubbles=sm(.69,.85,turbulence*.57f+fine*.43f);
 V tint=mix(vec(.009,.048,.067),vec(.055,.241,.278),turbulence);
 tint*=.48f+.52f*side;
 float shine=power(sat(.58f*eddy+.58f*fine),4);
 if(falling){
    float ripple=sin(37*p.y+43*t+32*a);
    return tint*(.74f+.48f*eddy)+vec(.52,.75,.85)*(shine+(.44f+.28f*ripple)*bubbles+(.23f+.21f*ripple)*rim+.054f*noise(130*a,22*along));
   }
 return tint+vec(.49,.75,.84)*(top*(.18f+fine*.26f)+shine*.47f+bubbles*.27f);
}

 if(kind==50)return vec(.044,.057,.063)+vec(.75,.77,.81)*(.19f*sm(.01,.61,rr.y)+.4f*sm(.06,.019,abs(rr.y-.19f)));
 if(floodScene&&kind==26&&p.x>.843&&p.x<1.76&&p.z>1.219&&p.z<1.801&&t<41.8&&!bounce){float dist;V grate=traceColor(p+d*.183f,d,dist,1);return grate*.6f+vec(.035,.104,.135);}
 if(kind==72)return vec(.65,.84,1.02)*(.38f+.95f*noise(p.x*37,p.z*38));
 if(kind==26){
 if(bounce)return vec(.014,.109,.137);
 float a=p.x,b=p.z+t*1.28;
 float W=fbm(a*1.6,b*3.1)-.5f,M=noise(a*9+t,b*18)-.5f;
 float big=cos(a*1.44+p.z*1.74+t*2.4);
 n=norm(vec(-.106*big+.29*W+.087*M,1,-.129*big-.134*cos(p.z*2.38-a*.54+t*2.06)+.4*W+.1*M));
 V r=d-2*dot(n,d)*n;
 float dist;V refl=traceColor(p+n*.003f,r,dist,1);
 float glitter=power(sat(dot(r,norm(vec(-.39,.27,-.91)))),7);
 float crest=sm(.21,.43,W+.21f*M+.32f*p.y);
 V body=vec(.004,.068,.099)*(.72f+.69f*W+2.4f*p.y)+vec(.037,.205,.222)*crest;
 float F=.085+.66*fifth(1-sat(-dot(n,d)));
 return mix(body+F*refl+vec(3,1.92,.9)*glitter,vec(.64,.77,.84),sm(35,85,z));
 }
 V lk=norm(vec(.68,.57,.45));
 float nl=sat(dot(lk,n)),shadow=1;
 if(nl>0&&!bounce){
 Ray s=ray(p+n*.00045f,lk,6.7f);if(blocked(p+n*.00045f,lk,6.7f))s.tmax=-1;
 if(s.tmax<0)shadow=.083f;
 if(false&&kind!=60&&z<12){
 float sum=shadow;
 for(int j=0;j<6;j++){
  V dir=norm(lk+vec(.056*cos(j*1.047),.046*cos(j*1.047),.079*sin(j*1.047)));
  sum+=blocked(p+n*.0006f,dir,6.7f)?.083f:1.f;
 }
 shadow=sum/7;
 }
 }
 V key=mix(vec(2.38,1.31,.57),vec(.74,.88,1.19),dusk);
 V ambient=mix(vec(.42,.43,.53),vec(.24,.36,.56),dusk)*(.87f+.26f*n.y);
 ambient*=vec(.25,.32,.50);
 key*=vec(.91,.94,1.02);
 V fill=vec(.042,.034,.059);
 if(floodScene&&!bounce&&p.z<4.4f&&p.y>-.1f){
 V light=(p.y>4.8f?vec(-1.1f,6.55f,1.23f):vec(p.x<0?-2.64f:2.64f,2.98f,.5f))-p;
 float length=sqrtf(dot(light,light));
 V ld=light/length;
 float amount=sat(dot(ld,n));
 if(amount>.001f){
 Ray rayLight=ray(p+n*.0012f,ld,max(.001f,length-.31f));rtcOccluded1(world,&rayLight,0);
 if(rayLight.tmax>=0)fill=vec(1,.511,.204)*amount*(p.y>4.8f?3.08f:13.6f)/(.64f+length*length);
 }
 }
 float hallway=float(floodScene)*sm(.73,-2.25,p.z);
 float pool=.45f+.55f*sq(cosf((p.z+1.7f)*1.309f));
 fill+=vec(.93,.56,.26)*hallway*pool*(.28f+.72f*sat(n.y))*(.38f+.62f*sat(p.y*.47));
 float edge=sat(dot(n,norm(vec(.38,.42,-.88))));
 float warm=float(floodScene)*sm(3.42,.1,abs(p.z))*(.32f+.68f*sm(.1,2,p.y));
 fill+=vec(1.02,.464,.156)*edge*warm;
 if(kind==48){al*=vec(1.23,1.05,.91);ambient+=vec(.109,.083,.066);}
 // warm ceiling pools and reflected light at the open bay
 fill+=hallway*pool*(vec(.66,.37,.16)*sat(n.y+.25f)+vec(.43,.31,.24)*sat(n.z+.28f));
 fill+=vec(.32,.42,.81)*sat(n.z)*sm(-7,.5,p.z)*sm(2,-.2,p.z);
 if(floodScene&&p.y<-.05f && t>41.6f&&t<49.4f){
 float cut=float(floodScene)*sm(41.62,42.33,t)*(1-sm(48.91,49.36,t));
 fill+=cut*(vec(1.54,.85,.38)*sm(2.4,.01,abs(p.z-1.53f)+abs(p.y)*.44f)+vec(.34,.57,.93)*sm(1.54,0,abs(p.z)));
 }
 if(floodScene&&kind==40&&n.y>.8f){
 float track=sm(.115,.089,abs(abs(p.x)-.69f))*sm(3,0,p.z);
 al*=1-track*(.095f+.16f*sm(.3,.38,fract(10*p.z+abs(p.x)*2)))*noise(p.x*63,p.z*3);
 }
 if(!floodScene)fill+=vec(.27,.15,.09)*sat(dot(n,norm(vec(.59,.63,-.48))))+vec(.059,.095,.15)*sat(n.z);
 if(false){
 for(int j=-1;j<=1;j++){
 V to=vec(j*2.54f,j?2.3f:2.9f,-1.5f)-p;
 float dist=dot(to,to);
 fill+=vec(1.0,.414,.091)*sat(dot(n,norm(to)))*3.6f/(.34f+dist);
 }
 float warm=sm(3.14,2.9,p.y)*sm(2.1,2.96,p.y)*sm(-2,-3,p.z);
 fill+=vec(1.75,.58,.11)*warm;
 fill+=vec(.68,.32,.11)*sm(1.28,.1,abs(p.x-1.5))*sm(2.5,.85,p.y);
 }
 if(kind==20&&p.y<.01)al*=.39f;
 if(kind==63){al*=.78f+.24f*noise(x*185,y*317);fill+=vec(.23,.14,.08)*(.5f+.5f*n.y);}
 if(kind==65)al*=.37f+.8f*fbm(p.x*12,p.y*19+p.z*12);
 if(kind==66)al*=.23f+.88f*fbm(p.x*1.9,p.z*2.43);
 if(kind==64){
 float grain=fbm(.78*p.x,25*(p.z-p.y)+.8*noise(p.x*.99,p.z*3));
 al*=.43f+grain*grain*2.3f+.33f*noise(p.x*8,125*(p.y+p.z));
 }
 V base=al*(ambient+fill+key*nl*shadow);
 bool clothing=kind==47||kind==48||kind==5||kind==45;
 if(clothing)base+=al*vec(.31,.186,.115)*sat(-n.z+.3f);
 if(clothing)base+=al*vec(.33,.41,.53)*sat(n.y*.55f+.41f)*.18f;

 bool gloss=kind==27||kind==25||kind==26||kind==2||kind==5||kind==15;
 float spot=power(sat(dot(rr,lk)),6);
 float edgeLight=power(sat(dot(rr,norm(vec(.79,.56,-.47)))),4);
 float strip=sm(.17,.02,abs(rr.y-.48f))*sm(.6,.3,abs(rr.x+.52f));
 base+=key*(spot*(gloss?.81f:.082f)*shadow+strip*(clothing?.072f:gloss?.34f:0.f));
 base+=vec(.56,.92,1.12)*(clothing?0.f:1.f)*(edgeLight*(gloss?.61f:.11f)+rim*(gloss?.296f:.026f));
 if(kind==23)base+=vec(.061,.03,.013);if(kind==27||kind==29||kind==28){
   float w=sm(.28,.2,abs(rr.x+.41))*sm(.4,.33,abs(rr.y-.48));
   float shine=power(sat(dot(rr,lk)),7);
   float g=kind==28?.14f:kind==29?.85f:.41f;
   base=al*(ambient+fill+key*nl*shadow)+vec(.88,.93,1)*(w*.39f+shine+edgeLight*.38f+rim*.38f+strip*.49f)*g;
   if(kind==27)base+=vec(.034,.012,.003)*sq(1-nd);
 }
 if(kind==54||kind==15||kind==2||kind==28||kind==43){
 float polish=kind==54?.73f:kind==15?.48f:kind==2?.64f:.19f;
 float band=rr.y+.14f*rr.z;
 V env=mix(vec(.36,.17,.068),vec(.18,.42,1.12),sm(-.34,.38,band));
 env+=vec(3.8,1.89,.52)*sm(.16,.018,abs(band+.19f));
 env+=vec(1.66,2.26,3.2)*sm(.093,.019,abs(band-.48f));
 env+=vec(3,2.1,1.15)*sm(.14,.045,abs(rr.z+.58f))*sm(-.16,.32,band);
 if(!bounce&&(kind==54||kind==15)){
 float dist;V mirror=traceColor(p+n*.002f,rr,dist,1);
 env=mix(env,mirror/(vec(1)+mirror*.21f),.33f);
 }
 base=mix(base,env*((kind==54&&al.x>al.z*1.45f)?vec(1.25,.67,.16):(.58f+.42f*al)),polish);
 }
 if(kind==31||kind==30){
  float glint=power(sat(dot(rr,lk)),7)*shadow;
  base=al*(vec(.67,.665,.66)+key*.54f*nl*shadow)*(1-.57f*dusk)+vec(1,.97,.91)*(glint*2.1f+edgeLight*.18f+rim*.12f);
 }
 if(kind==25||kind==26)base+=al*.32f;
 if(floodScene&&p.z<2&&p.z> -7){
 float light=sat(1.f-abs(abs(p.x)-2.65f)*.5f)*sat(1.f-abs(p.y-2.95f)*.34f)*sat(1.f-abs(p.z)*.55f);
 base+=al*vec(1.48,.62,.173)*light;
 if(p.y>4.87&&p.y<6.88)base+=al*vec(.366,.187,.086)*sat(n.y+.23f);
 }
 if(floodScene&&kind==40&&n.y>.85f&&p.z>-.36f&&p.z<7&&!bounce&&p.y>-.33f){
 float dist;V ref=traceColor(p+n*.004f,rr,dist,1);
 float puddle=sm(.31,.57,noise(p.x*2.7,p.z*4.3)+.15f*noise(p.x*27,p.z*39));
 float wetness=sm(-.35,.95,p.z);
 base=mix(base*(.86f-.36f*puddle*wetness),ref/(vec(1)+ref*.264f),(.082f+.438f*rim)*(.29f+.71f*puddle)*(.34f+.66f*wetness));

 }
 if(kind==40&&!bounce&&n.y>.83f&&p.y>-.1f&&p.z<6.5f){
  float occ=0;
  for(int j=0;j<3;j++){
    V dir=j==0?vec(.12,.99,-.06):j==1?vec(-.45,.86,.19):vec(.26,.86,.44);
    Ray r=ray(p+vec(0,.009,0),dir,1.24f);rtcOccluded1(world,&r,0);
    if(r.tmax<0)occ+=.22f;
  }
  base*=vec(1)-vec(1,.92,.7)*occ;
 }
 if(kind==0||kind==28||kind==42||kind==43){
  float weather=noise(31*X,51*Y)*.54f+noise(133*X,95*Y)*.46f;
  base*=.77f+.34f*weather;
  if(kind==42||kind==43)base=mix(base,vec(.108,.078,.051),.77f*sm(.738,.94,weather));
 }
 if(kind==45){
 float stitch=abs(fract(x*39)-.5f);
 base*=.77f+.26f*noise(x*410,y*228)+.26f*stitch;
 base+=vec(.028,.016,.009)*power(sat(1-nd),2);
 }
 if(kind==41||kind==40)base*=.83f+.2f*noise(p.x*22,p.y*1.4+p.z);
 if(kind==15||kind==43||kind==28){
  base+=vec(1,.52,.225)*power(sat(dot(rr,norm(vec(.69,.64,-.42)))),5)*.72f;
  base+=vec(.44,.64,.92)*power(sat(dot(rr,norm(vec(-.55,.37,.51)))),5)*.35f;
 }
 if(kind==63){
 float band=power(sat(dot(rr,norm(vec(-.49,.84,-.33)))),4);
 float silk=power(sat(dot(rr,norm(vec(.48,.67,-.38)))),3);
 float yarn=.54+.46*noise(x*386,y*197);
 base+=vec(1,.84,.59)*(.64f*band+.104f*silk+.38f*rim)*yarn;
 base+=al*(.5f*band+.39f*silk);
 base*=.72f+.28f*sm(.0,.063,min(x,1-x));
 }
 if(kind==64&&!bounce){
 float dist; V mirror=traceColor(p+n*.002f,rr,dist,1);
 base+=mirror/(vec(1)+mirror*.42f)*(.062f+.16f*rim);
 base+=vec(1,.57,.24)*power(sat(dot(rr,norm(vec(-.3,.6,-.84)))),4)*.5f;
 }
 if(kind==28||kind==54)base+=vec(1,.67,.25)*sm(.064,.003,abs(rr.y-.12f))*.44f;
 if(kind==64&&n.y>.77f){
 float dim=0;
 for(int j=-2;j<=2;j++){
 V dir=norm(vec(j*.16,1,.21*sin(j*2)));
 if(blocked(p+n*.0006f,dir,.23))dim+=.116f;
 }
 base*=1-dim;
 }
 if(kind==70||kind==71){
 float plating=fract(21*x+floor(y*6)*.5f);
 float rough=.91f+.07f*noise(345*x,4*y)+.1f*noise(900*x,132*y);
 base*=rough*(.81f+.19f*sm(.0,.026,min(plating,fract(y*6))));
 base+=vec(.26,.35,.44)*(.25f*rim+.11f*sm(.14,.0,abs(rr.y-.12f)));
 if(p.y<.265f)base=mix(vec(.23,.031,.014),base,sm(.2,.265,p.y));
 }
 if(kind==20&&p.y>2.38&&p.y<3.12&&abs(n.y)>.82){
 float delta=false?expf(-sq((p.x+.74)*2)-sq((p.z-6.71)*10)):0;
 base*=1.f-.78f*sat(delta+expf(-sq(p.x*5.8)-sq((p.z-6.71)*10)));
 }
 if(kind==60)return base;
 if(kind==80){
 float q=fbm(1.68*p.x+.76*p.z+t*.19,2*p.z+t*.32);
 float caustic=sm(.12,.007,abs(q-.48))*sat(n.y);
 base=base*vec(.22,.72,.96)+vec(.027,.19,.22)*caustic+vec(.03,.28,.32)*rim;
 }
 float fog=0.f;
 float air=sm(1,65,z-focus*.65f);
 base=mix(base,vec(.48,.59,.69),min(.93f,.49f*air+.69f*fog*sm(1,32,z)));
 return base;
}
struct Pixel{V color;float z;};
vector<Pixel> img;
void trace(int x,int y){
 float shift=0;
 V d=norm(cam.axis(0)*((2*x+1-W+shift)*lens)+cam.axis(1)*((H-1-2*y)*lens)-cam.axis(2));
 auto &px=img[y*W+x];
 px.color=traceColor(pos,d,px.z);
 px.z=min(160.f,px.z);
}

template<class F>void rows(int n,F fn){
 atomic<int> next(0);vector<thread> pool;
 for(int i=0;i<3;i++)pool.emplace_back([&](){int y;while((y=next++)<n)fn(y);});
 for(auto& th:pool)th.join();
}
int clip(int x,int w){return min(w-1,max(0,x));}
Pixel get(int x,int y){return img[clip(y,H)*W+clip(x,W)];}
struct Buf{
 vector<V> a;int w,h;
 V& at(int x,int y){return a[clip(y,h)*w+clip(x,w)];}
 void init(int X,int Y){w=X;h=Y;a.resize(w*h);}
 V fetch(float x,float y){
 int x0=floorf(x),y0=floorf(y);float u=x-x0,v=y-y0;
 return mix(mix(at(x0,y0),at(x0+1,y0),u),mix(at(x0,y0+1),at(x0+1,y0+1),u),v);
 }
 void down(Buf& src){
 init((src.w+1)/2,(src.h+1)/2);
 rows(h,[&](int y){for(int x=0;x<w;x++){
 int i=x*2,j=y*2;at(x,y)=(src.at(i,j)+src.at(i+1,j)+src.at(i,j+1)+src.at(i+1,j+1))*.25f;
 }});
 }
 void blur(){
 vector<V> b(w*h);
 rows(h,[&](int y){for(int x=0;x<w;x++)b[y*w+x]=(at(x-1,y)+at(x+1,y)+2.f*at(x,y))*.25f;});
 a.swap(b);
 rows(h,[&](int y){for(int x=0;x<w;x++)b[y*w+x]=(at(x,y-1)+at(x,y+1)+2.f*at(x,y))*.25f;});
 a.swap(b);
 }
};
V film(V a){
 a=vmax(a,0);
 V c=a*(1.61f*a+.19f)/(a*(1.59f*a+.68f)+.213f);
 return c;
}
vector<unsigned char> output;
Buf layer[7];
void post(){

 layer[0].init(W,H);
 rows(H,[&](int y){for(int x=0;x<W;x++){
 int p=y*W+x;auto a=img[p];float z=a.z;
 float occl=0;
 if(z<29){
 float r=H*.021f*min(2.f,5.f/z),h=rand1(p)*6.28f;
 float xx=cos(h),yy=sin(h);
 for(int i=0;i<4;i++){
 int ix=roundf(xx*r*(.086+.228*i)),iy=roundf(yy*r*(.086+.228*i));
 float q1=z-get(x+ix,y+iy).z,q2=z-get(x-ix,y-iy).z;
 float u=sm(.004,.026,q1+q2)*sm(.42,.08,abs(q1))*sm(.42,.08,abs(q2));
 occl+=u;
 float copy=xx;xx=.216f*xx-.976f*yy;yy=.976f*copy+.216f*yy;
 }
 }
 layer[0].a[p]=a.color*(1.f-.167f*occl);
 }});
 
 output.resize(W*H*3);
 rows(H,[&](int y){for(int x=0;x<W;x++){
 int idx=y*W+x;
 V c=layer[0].a[idx];
 V avg=(layer[0].at(x-1,y)+layer[0].at(x+1,y)+layer[0].at(x,y-1)+layer[0].at(x,y+1))*.25f;
 float contrast=abs(lum(c-avg));
 if(contrast>.055f)c=mix(c,avg,.195f*sm(.055f,.22f,contrast));
 c*=.948f;
 float rr=sq(x*2.f/W-1)+sq(y*2.f/H-1);
 c*=.885f*(1.f-.139f*rr);
 c=film(c);c=mix(vec(lum(c)),c,1.122f);
 float grain=(rand1(idx)-.5f)*.007f;
 c=vec(sqrtf(sat(c.x)),sqrtf(sat(c.y)),sqrtf(sat(c.z)))+grain;
 c=mix(vec(.081,.097,.17),c,1.069f);
 for(int j=0;j<3;j++)output[idx*3+j]=sat(c[j])*255+.5f;
 }});
}
Tex previous;
void frameImage(){
 img.resize(W*H);
 rows(H,[&](int y){for(int x=0;x<W;x++)trace(x,y);});
 post();
 rtcReleaseScene(world);
}
int main(int argc,char** argv){
#ifdef _WIN32
 _setmode(_fileno(stdout),_O_BINARY);
#endif
 W=atoi(argv[1]);H=W*16/9;
 bool movie=argv[2][0]=='v';int first=movie?atoi(argv[3]):0,last=movie?atoi(argv[4]):atoi(argv[argc-1])+1;
 init();auto a=Clock::now();
 for(int i=0;i<last;i++){
 bool req=movie&&i>=first;
 if(!movie)for(int j=2;j<argc;j++)req|=i==atoi(argv[j]);
 bool needed=req;
 step(needed);if(!needed)continue;
 frameImage();
 if(req){
  if(movie)fwrite(output.data(),1,output.size(),stdout);
  else{char file[80];snprintf(file,80,"studio/test%d.ppm",i);FILE* f=fopen(file,"wb");fprintf(f,"P6\n%d %d\n255\n",W,H);fwrite(output.data(),1,output.size(),f);fclose(f);}
 }
 if(!movie||i%20==0)fprintf(stderr,"%d %.2fs\n",i,duration<double>(Clock::now()-a).count());
 }
}
