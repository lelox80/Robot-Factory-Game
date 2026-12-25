// Bake the storm radiance lookup once. In-game the sky costs a single cube fetch.
import fs from 'node:fs';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
const dir=fileURLToPath(new URL('../AssetKits/Storm/',import.meta.url));
fs.mkdirSync(dir,{recursive:true});
const width=4096, height=width/2;
const table=new Float32Array(128**3);
let seed=0x5C0A11;
for(let k=0;k<table.length;k++){
  seed=(Math.imul(seed,1664525)+1013904223)>>>0;
  table[k]=seed/2147483648-1;
}
const smooth=t=>t*t*(3-2*t);
const mix=(a,b,t)=>a+(b-a)*t;
function field(x,y,z){
  const i=Math.floor(x),j=Math.floor(y),k=Math.floor(z);
  const u=smooth(x-i),v=smooth(y-j),w=smooth(z-k);
  const a=i&127,b=(i+1)&127,c=(j&127)<<7,d=((j+1)&127)<<7,e=(k&127)<<14,f=((k+1)&127)<<14;
  return mix(mix(mix(table[e+c+a],table[e+c+b],u),mix(table[e+d+a],table[e+d+b],u),v),
             mix(mix(table[f+c+a],table[f+c+b],u),mix(table[f+d+a],table[f+d+b],u),v),w);
}
function layer(x,y,z,count){
  let cloud=0, amp=.58;
  for(let n=0;n<count;n++){
    cloud+=amp*field(x,y,z);
    const nx=1.69*x-1.11*y+14.28;
    y=1.11*x+1.69*y+23.31;
    x=nx;
    z=2.027*z+18.96;
    amp*=.541;
  }
  return cloud;
}
const saturate=x=>Math.min(1,Math.max(0,x));
// A projected lower cloud deck and turbulent high layer share a unit direction.
// Longitude, both poles and cube-face boundaries evaluate the same continuous field.
function sky(x,y,z){
  const distance=1/Math.sqrt(z*z+.065);
  const u=distance*x, v=distance*y;
  const drift=layer(1.43*u,1.9*v,5.47+z,4);
  const high=layer(3.2*x+drift,4*y,3.8*z,6);
  const low=layer(2.42*u+drift,3.56*v+high*.74,9.13+drift*.64,7);
  const haze=1-smooth(saturate((z+.08)*2.65));
  const silver=Math.max(0, .51+.32*x-.27*y+.36*high);
  const veil=saturate(.6+low*.89+high*.34);
  const glow=(.019+.087*silver)*Math.exp(-2.1*veil);
  const under=.008+.006*(1+high)+.003*low;
  return mix(under+glow,.064+.007*high,haze)*(.24+.76*smooth(saturate((z+.22)*5.5)));
}
const file=fs.openSync(path.join(dir,'T_StormClouds.hdr'),'w');
fs.writeSync(file,'#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y '+height+' +X '+width+'\n');
const row=Buffer.alloc(width*4);
const scan=Buffer.alloc(4+4*(width+width/128));
scan.set([2,2,width>>8,width&255]);
const xLon=[],yLon=[];
for(let i=0;i<width;i++){
  const lon=(i+.5)*Math.PI*2/width;
  xLon.push(Math.cos(lon));yLon.push(Math.sin(lon));
}
let lo=1, hi=0;
for(let j=0;j<height;j++){
  const theta=(j+.5)*Math.PI/height, r=Math.sin(theta), z=Math.cos(theta);
  for(let i=0;i<width;i++){
    const radiance=sky(r*xLon[i],r*yLon[i],z);
    lo=Math.min(lo,radiance); hi=Math.max(hi,radiance);
    const exp=Math.floor(Math.log2(radiance*1.14))+1, s=radiance*2**(8-exp);
    row[i]=s*.69; row[width+i]=s*.88; row[width*2+i]=s*1.14; row[width*3+i]=exp+128;
  }
  let at=4;
  for(let t=0;t<row.length;t+=128){
    scan[at++]=128;
    row.copy(scan,at,t,t+128); at+=128;
  }
  fs.writeSync(file,scan);
}
fs.closeSync(file);
console.log({width,height,lo,hi});
