import fs from 'node:fs';import {loadImage} from '@napi-rs/canvas';
import { path } from "./camera.mjs";

import * as T from "three";
import { RoundedBoxGeometry } from "three/addons/geometries/RoundedBoxGeometry.js";
const { sin, cos, PI, abs, max, min, pow } = Math,
  V = T.Vector3;
const sat = (u) => max(0, min(1, u)),
  sm = (x) => ((x = sat(x)), x * x * (3 - 2 * x)),
  mix = (a, b, u) => a + (b - a) * u;
export async function make() {
  let t = 0,
    seed = 76;
  const rnd = () => (seed = (seed * 16807) % 2147483647) / 2147483647,
    E = (a, b) => sm((t - a) / (b - a)),
    P = (a, b, c) => E(a, b) * (1 - E(b, c));
  const scene = new T.Scene(),
    cam = new T.PerspectiveCamera(51, 9 / 16, 0.01, 120),
    root = new T.Group();
  scene.add(root);
  const teal = 0x087f83,
    dark = 0x132c39,
    cream = 0xf4e4ba,
    brass = 0xf4ad46,
    ink = 0x1b0f21,
    red = 0xf44927,
    white = 0xfffaf1;
  function place(p, o, x = 0, y = 0, z = 0) {
    p.add(o);
    o.position.set(x, y, z);
    return o;
  }
  const group = (p, ...v) => place(p, new T.Group(), ...v);
  let mats = new Map(),
    shapes = new Map();
  function mat(c, k = 0) {
    const key = [c, k] + "";
    if (!mats.has(key)) {
      let m = new T.MeshPhongMaterial({ color: c });
      m.userData.mode = k;
      mats.set(key, m);
    }
    return mats.get(key);
  }
  function mesh(p, g, x, y, z, c, k = 0) {
    return place(
      p,
      new T.Mesh(g, typeof c === "object" ? c : mat(c, k)),
      x,
      y,
      z,
    );
  }
  function box(p, x, y, z, w, h, d, c, r = 0, k = 0) {
    let key = [w, h, d, r] + "";
    if (!shapes.has(key))
      shapes.set(
        key,
        r ? new RoundedBoxGeometry(w, h, d, 1, r) : new T.BoxGeometry(w, h, d),
      );
    return mesh(p, shapes.get(key), x, y, z, c, k);
  }
  let sphere = new T.SphereGeometry(1, 18, 12),
    grain = new T.DodecahedronGeometry(1, 0);
  function oval(p, x, y, z, w, h, d, c, k = 0, g = sphere) {
    let o = mesh(p, g, x, y, z, c, k);
    o.scale.set(w, h, d);
    return o;
  }
  function cyl(p, x, y, z, r, h, c, k = 0, n = 36) {
    return mesh(p, new T.CylinderGeometry(r, r, h, n), x, y, z, c, k);
  }
  function ring(p, x, y, z, r, w, c, k = 0, n = 60) {
    let o = mesh(p, new T.TorusGeometry(r, w, 8, n), x, y, z, c, k);
    o.rotation.x = PI / 2;
    return o;
  }
  const spine = new T.CylinderGeometry(1, 1, 1, 7);
  function bend(o, a, b, r) {
    let q = new V(...a),
      d = new V(...b).sub(q);
    o.position.copy(q).addScaledVector(d, 0.5);
    o.scale.set(r, d.length(), r);
    o.quaternion.setFromUnitVectors(new V(0, 1, 0), d.normalize());
  }
  function rod(p, a, b, r, c, k = 0) {
    let o = mesh(p, spine, 0, 0, 0, c, k);
    bend(o, a, b, r);
    return o;
  }
  function tex(w, h, draw, k = 8) {
    let el = document.createElement("canvas");
    el.width = w;
    el.height = h;
    draw(el.getContext("2d"));
    let m = new T.MeshBasicMaterial({ map: new T.CanvasTexture(el) });
    m.userData.mode = k;
    return m;
  }
  function sign(p, x, y, z, w, h, s, color = "#fff0c4") {
    const m = tex(768, 154, (c) => {
      c.textAlign = "center";
      c.font = "bold 111px Arial";
      c.fillStyle = color;
      c.fillText(s, 384, 116, 725);
    });
    return mesh(p, new T.PlaneGeometry(w, h), x, y, z, m);
  }
const B=box,O=oval,R=rod,G=group,C=cyl,steel=0x97aab1,iron=0x293943,yellow=0xf6ad2d,rust=0xa44525,coal=0x171f27,blue=0x265571,lit=0xffc16d
const shop=G(root),field=G(root),night=0x253743,oak=0xa85c32,gold=0xe6aa52
function plane(g,x,y,z,w,h,m){return mesh(g,new T.PlaneGeometry(w,h),x,y,z,m)}
function art(c){
const dark='#1c1626'
c.lineCap=c.lineJoin='round'
function end(f,w,s=dark){if(f){c.fillStyle=f;c.fill()}if(w){c.lineWidth=w;c.strokeStyle=s;c.stroke()}}
function path(d,f,w,s){let p=new Path2D(d);if(f){c.fillStyle=f;c.fill(p)}if(w){c.lineWidth=w;c.strokeStyle=s||dark;c.stroke(p)}}
function dot(x,y,r,f,w,h=r){c.beginPath();c.ellipse(x,y,r,h,0,0,7);end(f,w)}
function grad(x,y,a,b,...colors){let g=c.createLinearGradient(x,y,a,b);colors.forEach((v,i)=>g.addColorStop(i/(colors.length-1),v));return g}
return [path,dot,grad,dark]}
function character(p,id,x,y,z){
let m=tex(720,1080,c=>{},60),o=plane(p,x,y+1.14,z,1.52,2.28,m),c=m.map.image.getContext('2d')
let rival=id==1,boss=id==2
let last=''
return {o,draw(pose,look=1){
let key=pose+look+Math.floor(t*15)
if(last===key)return
last=key
c.resetTransform();c.clearRect(0,0,720,1080);c.scale(1.8,1.8);c.translate(200,0);c.scale(look,1)
let [line,dot,grad,K]=art(c),air=pose=='air',work=pose=='work',sick=pose=='sick',angry=pose=='shout',fear=pose=='panic', happy=pose=='joy', blink=sin(t*3.1+id)>.995
let puzzle=pose=='puzzle',sail=id===3
let base=boss?'#102644':rival?'#424958':'#08736f',hi=boss?'#345284':rival?'#8197a2':'#47d7bd'
let a=sin(t*4)*(rival?28:8)*(1-E(46,47))*(1-P(29.48,30.09,30.8))
for(let s of [-1,1]){
 let X=s*(air?73:39),Y=air?549+s*a*E(21.58,22)+33*(1-E(21.48,21.75)+E(46,47)):582
 line('M'+s*28+' 400 Q'+(air?s*52:sick?s*50:s*30)+' 489 '+X+' '+Y+' l'+(s*23+8)+' 3',null,13)
}
c.translate(0,2*sin(t*3));if(sick)c.rotate(.20+.07*sin(t*12))
let tunic='M-40 242 Q-82 258 -79 382 Q-78 431 -33 433 L41 431 Q87 428 76 362 Q67 263 35 248Z'
line(tunic,grad(-70,270,72,400,hi,base,'#182132'),10)
c.save();c.clip(new Path2D(tunic))
for(let i=-90;i<=90;i+=6)line('M'+i+' 245l18 190',null,1,'#ffffff32')
if(sail){for(let j=0;j<5;j++)line('M-82 '+(311+j*16)+'h169',null,7,'#ecddbf')}
line('M-48 252L8 333L59 250','#fffcde',5)
line('M-5 293L9 327L21 292','#cb3d29',3)
for(let i of [-1,1])for(let j=0;j<3;j++)dot(i*22+4,337+j*17,4,'#ffbc40',1)
line('M-90 383Q0 401 90 382',null,24);line('M-90 383Q0 401 90 382',null,13,'#8d4f36')
line('M-9 380h33v21h-33Z','#f0b74d',4)
line('M-4 386h22v9h-22Z',K)
for(let i=0;i<3;i++)dot(6,311+i*23,4,'#fcb95b',2)
line('M19 312l10 4 10-4 -3 6 -7 4 -7-4Z','#ffdb7b',1)
c.restore()
let arm=puzzle?'M-57 299Q-115 362 -46 381 M61 305Q141 355 128 205':air?'M-57 296Q-130 277 -119 201 M64 295Q125 282 119 201':work?'M-60 293Q-115 341 -23 359 M60 292 Q111 334 92 360':angry?'M-64 302Q-125 340 -74 386 M63 295L128 312 179 252':sick?'M-65 291Q-94 372 0 370 M65 302L97 389': 'M-57 299Q-128 341 -70 385 M62 299 Q132 337 75 382'
line(work?'M-59 292 Q-120 346 -62 384':arm,null,12)
if(air){for(let x of [-119,119])dot(x,201,12,K)}

if(angry)line('M178 255l11 -20',null,9)
line('M-52 258Q-8 303 53 262L59 285Q0 311 -62 278Z',rival?'#f6bc4c':boss?'#393d29':'#df4327',5)
c.translate(sick?53:work?12:0,169+(work?12:0));c.rotate((sick?.85:work?.14:angry?-.15:air?-.09:-.055)+sin(t*2)*.025)
dot(0,0,112,grad(0,-12,-30,112,'#fffdf4','#fbf4ec','#d4bdd0'),10,109)
line('M-101 45Q-147 -55 -49 -104Q49 -143 102 -53L43 -73Q-29 -75 -77 -12L-90 47Z','#37232b',6)
if(sail){
 line('M-110 -42 Q-110 -111 -28 -123Q65 -146 107 -53L103 -30 Q2 -76 -110 -42Z',grad(0,-115,0,-50,'#e15a30','#8c2219'),7)
 for(let j=-2;j<=2;j++)line('M'+(j*31)+' -60 Q'+(j*33)+' -100 '+(j*12)+' -119',null,2,'#6a241d')
 line('M-110 -61Q0 -95 108 -52L111 -26Q0 -64 -110 -35Z','#b53923',6)
 dot(-80,-54,11,'#f5bd49',3)
 line('M-104 -34Q0 -191 101 -35',null,12,K)
 dot(-99,-6,19,'#233848',6,36);dot(100,-5,19,'#233848',6,36)
 dot(-101,-5,10,'#d6a15a',3,21);dot(103,-5,10,'#d6a15a',3,21)
 if(puzzle||fear){let b=sin(6*t)*4;dot(-73,30+b,7,'#6ed9f4',2,12);dot(-54,9+b,4,'#86e0ff',2,7)}
}else{
line('M-108 -53L-133 -100Q-35 -164 110 -112L131 -94L92 -57Z',grad(-30,-128,0,-58,boss?'#38516d':'#fffbee',boss?'#102337':'#a6b2ca'),8)
line('M-105 -61Q2 -91 108 -63L134 -42Q77 -22 -105 -41Z',K,6)
line('M-105 -60Q8 -82 108 -60',null,6,'#ecac36')
dot(16,-88,21,'#233650',4);dot(16,-88,16,'#fbba3e',2)
line('M16 -98v20M7 -86Q16 -69 25 -86M10 -92h12',null,3)
}let Y=work?19:0
for(let s of [-1,1]){
 let X=23+s*38
 c.save();c.translate(X,Y);c.rotate(puzzle?s*.31:s*(angry||work?-.28:fear?.32:0))
 line('M-16 -26Q-3 -32 16 -26',null,8)
 if(blink||happy||sick)line('M-13 4Q0 -13 14 4',null,6)
 else if(puzzle&&s>0)line('M-15 1L0 -3 15 3',null,6)
 else if(fear||puzzle){dot(0,2,16,'white',4,22);dot(5+7*sin(t*9),5,6,K)}
 else{dot(4,3,9,K,0,13);line('M-17 -4L19 -4',null,6)}
 c.restore()
}
if(boss)line('M24 22Q6 10 -25 38Q5 46 24 31Q40 44 73 33Q45 14 24 22','#655748',4)
if(angry||fear)dot(27,56,16,K,3,angry?13+9*sin(34*t):15)
else if(puzzle)line('M6 54Q15 42 24 52T43 49',null,6)
else if(happy||rival)line('M2 42Q30 60 54 37Q34 87 2 42',K,4)
else line('M15 60Q26 53 39 56',null,6)
c.restore?.();m.map.needsUpdate=true
}}}
// Replace this short calibration scene before production.
const actor=character(root,3,0,0,0)
B(root,0,-.1,0,12,.2,12,oak,.035,20)
B(root,0,2,-2,12,5,.2,iron,.01,43)
for(let i=-3;i<=3;i++)C(root,i,1.7,-1.6,.055,3.4,gold,54)
const focus={distance:4}
function draw(time){
 t=time
 actor.draw(t<.25?'puzzle':'joy')
 const i=path.findIndex(k=>k[0]>t)
 const a=path[i-1],b=path[i],u=sm((t-a[0])/(b[0]-a[0]))
 const [,x,y,z,d,r,e,l]=a.map((v,j)=>mix(v,b[j],u))
 cam.position.set(x+d*sin(r)*cos(e),y+d*sin(e),z+d*cos(r)*cos(e))
 cam.lookAt(x,y,z);cam.rotateZ(l);focus.distance=d
}
return {draw,engine:{scene,cam,focus,sets:[root]}}
}
