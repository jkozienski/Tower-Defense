// Run with Node 24 from the repository root.
const fs=require('node:fs'),z=require('node:zlib')
const dir='assets/textures/world/world_07_enemies_undead'
const names=['skeleton_warrior','bone_runner','skeleton_archer','fallen_knight','necromancer','wraith']
const sizes=[48,32,48,64,48,48], W=1536,H=4*sizes.reduce((a,b)=>a+b)
const atlas=Buffer.alloc(W*H*4)
const csv=['sheet,name,x,y,width,height,anchorX,anchorY']
const colors='191322 352638 714539 a56841 da9048 ffce72 775453 bb8964 eac28a ffe4ac fff4d5 30203d 522960 873d90 bd60bd eb98ff 393343 605663 948787 c5b3a5 fde6c8 2a2049 49306a 68529b 9284d2 52bdcf a6faff ffffff 9535e6'.split(' ').map(s=>parseInt(s+'ff',16))
const R=Math.round,S=Math.sin,C=Math.cos
function frame(id,d,k,f,n){
 const runner=id===1,arch=id===2,tank=id===3,mage=id===4,ghost=id===5,robe=id>=4
 const side=d===1||d===2,back=d===3,mirror=d===1
 const pixels=new Map()
 const put=(x,y,c)=>pixels.set((R(y)+100)*256+R(x)+100,c)
 function line(c,w,x,y,...p){
   while(p.length){
    let a=p.shift(),b=p.shift(),m=Math.max(1,Math.ceil(Math.hypot(a-x,b-y)*1.5))
    for(let i=0;i<=m;i++)for(let u=0;u<w;u++)for(let v=0;v<w;v++)
     put(x+(a-x)*i/m+u-(w>>1),y+(b-y)*i/m+v-(w>>1),c)
    x=a;y=b
   }
 }
 function oval(x,y,w,h,c,l=0){
  for(let j=-h;j<=h;j++)for(let i=-w;i<=w;i++){
    let a=i/w,b=j/h,t=a*a+b*b
    if(t<=1.09)put(x+i,y+j,c+(l?Math.max(0,Math.min(l,R(l*(.77-.37*((mirror?-a:a)+b)-.31*t)))):0))
  }
 }
 function poly(c,...p){
  let ys=p.filter((_,i)=>i%2)
  for(let y=Math.ceil(Math.min(...ys));y<=Math.max(...ys);y++){
   let xs=[]
   for(let i=0,j=p.length-2;i<p.length;j=i,i+=2){
    let a=p[i+1],b=p[j+1]
    if((a>y)!=(b>y))xs.push(p[i]+(y-a)*(p[j]-p[i])/(b-a))
   }
   xs.sort((a,b)=>a-b)
   for(let i=0;i<xs.length;i+=2)line(c,1,xs[i],y,xs[i+1],y)
  }
 }
 const walk=k===1,atk=k===2,dead=k===4,hit=k===3
 const t=f*Math.PI/3,step=walk?S(t+.52):0
 const pulse=atk?[0,-1,-2,3,2,1][f]:0
 const recoil=hit?(f?1:3):0
 const bounce=k===0?[0,-1,0,1][f]:walk?[0,1,-1,0,1,-1][f]:0
 const sink=dead?[0,2,5,9,13,16][f]:0
 const scale=runner?.66:tank?1.26:1
 const x=R((side?pulse-recoil:walk?step:0)+(runner&&side?1:0))
 const hip=-12+Math.min(sink,10),y=-22+bounce+sink+R((back?-1:1)*(side?0:pulse-recoil)*.6)+(runner?3:0)+(ghost?R(2*S(t)):0)
 const hx=x+(side?(runner?4:1):0),hy=y-8+(dead?f:0)
 const width=side?3:tank?8:5
 const trail=R(2*step)+bounce+(k===0&&f===2?1:0)
 function cloth(){
  let b=ghost?21:11,end=ghost?-5+bounce:-1
  if(tank||runner){
    let a=runner?y-5:y-4,e=runner?a-4+trail:-3+trail
    poly(12,x+4,a,x-5,a-2,-14,e-3,-17,e+1,-9,e-1,-11,e+2,x+4,runner?a+2:e)
    line(13,2,x-3,a,-10,e-3,-15,e-1)
    line(14,1,x-3,a-2,-10,e-4)
    if(runner)line(13,2,x-4,a,-12,e+3,-16,e+2+trail)
    return
  }
  let q=ghost?R(4*S(t+.6))+trail-3:0
  poly(b,x-6,y-3,x+6,y-3,9+q,end-2,6+q,end-3,7+q,end+1,q,end,-5+q,end-2,-10+q,end,-8+q,end-6)
  poly(b+1,x-5,y-2,x+3,y,x+1,y+8,q+4,end-2,q-3,end-1,q-2,end-8,q-9,end-2)
  line(b+2,2,x-4,y,x-3,y+8,q-6,end-3)
  line(b+2,1,x+3,y+4,q+5,end-3)
  if(ghost){
   line(23,3,q+5,end-6,q-1,end-2,q+2,end+1,q-1,end+3)
   line(25,2,q+4,end-6,q,end-2,q+2,end,q,end+2)
   line(26,1,q+3,end-4,q,end-2,q+1,end)
  }
 }
 if(robe||((tank||runner)&&!back))cloth()
 if(!robe)for(let s of [-1,1]){
  let a=s*step,l=side?R(a*6)+s*2:s*(tank?6:4),b=-1-R(Math.max(0,a)*3)
  let m=R(l*.8)+(side?2:0),j=R((hip+b)/2)-1
  line(1,tank?6:4,s*2,hip,m,j,l,b)
  line(tank?17:8,tank?4:2,s*2,hip,m,j,l,b)
  oval(m,j,tank?3:2,tank?3:1,tank?16:6,3)
  oval(l+(side?1:0),b,tank?4:2,1,tank?16:arch?2:6,3)
  line(tank?19:arch?4:10,1,l-1,b-1,l+1,b-1)
 }
 if(!robe){
  line(1,5,x,y,0,hip)
  oval(x,y+2,width+1,5,tank?16:arch?2:6,tank?3:2)
  if(!tank&&!arch){
   for(let i=0;i<3;i++){
    line(1,1,x-width+1,y+i*2,x,y+2+i*2,x+width-1,y+i*2)
    line(9,1,x-width+1,y+i*2-1,x,y+1+i*2,x+width-1,y+i*2-1)
   }
   line(8,1,x,y,x,y+6)
  }
  if(!runner){
   line(1,4,x-width+1,y-2,x+3,y+6)
   line(3,2,x-width+1,y-2,x+3,y+6)
   oval(x,y+2,1,1,5)
  }
  if(tank||arch)poly(13,-3,hip,3,hip,2,hip+7,0,hip+5,-2,hip+7)
  line(1,4,-4,hip,4,hip)
  line(3,2,-4,hip-1,4,hip-1)
  oval(0,hip,2,1,4,1);put(0,hip,2)
 }
 if((tank||runner)&&back)cloth()
 if(arch){
  let u=x-(back?-1:1)*9
  line(1,6,u,y-6,x,y+4);line(3,4,u,y-6,x,y+4)
  for(let i=-1;i<=1;i++){
   let a=u+2*i
   line(2,1,a,y-6,a+i,y-12)
   line(9,1,a+i,y-12,a+i,y-10)
  }
 }

 function arm(s){
  const sign=back?-s:s
  let a=x+sign*width,b=y+1
  let reach=atk?[0,-2,-3,4,3,1][f]:0
  let u=x+sign*(width+4)+(side?R(-s*step*3)+reach:0)
  let v=y+8+(k===0&&f===2?-1:0)+R(step*s*2)-recoil
  if(arch||mage||ghost)v-=3
  if(robe)v-=atk?[0,3,6,4,2,1][f]:0
  if(arch&&atk){v-=4;u=s===1?x+sign*(10+Math.max(0,reach)):x-sign*(atk?[0,2,3,-5,-3,0][f]:0)}
  if((s<0&&!arch&&!robe)||runner)v+=reach-2
  let j=R((a+u)/2)+sign*2
  line(1,robe||tank?7:4,a,b,j,b+4,u,v)
  line(robe?ghost?22:12:tank?17:8,robe||tank?5:2,a,b,j,b+4,u,v)
  if(robe)line(ghost?23:13,2,a,b-1,j,b+2,u,v-2)
  if(tank||(!runner&&!robe&&s<0)){
   oval(a,b-1,tank?5:3,tank?4:2,tank?16:2,3)
   line(tank?19:4,1,a-2,b-3,a+1,b-3)
   if(tank){line(2,1,a+1,b-2,a,b);put(a+2,b,4)}
  }
  if(ghost||mage&&s<0){
   oval(u,v,2,2,ghost?25:7,ghost?1:2)
   for(let i=-1;i<=1;i++)line(ghost?26:9,1,u+i*2,v,u+i*2+sign,v+2+(i===0?1:0))
   return
  }
  if(s>0&&!runner){
   if(mage){
    let h=v-14
    line(1,3,u-1,-1,u,v,u-1,h+6,u-4,h+3,u-3,h+1)
    line(3,1,u-2,-2,u-1,v,u-2,h+6,u-5,h+3,u-3,h)
    line(3,2,u-1,h+6,u+3,h+3,u+4,h+1)
    poly(28,u,h-4,u+3,h,u,h+5,u-3,h)
    line(atk?27:15,1,u,h-3,u,h+3);line(27,1,u-2,h,u+1,h)
   }else if(arch){
    if(back)u=x-9
    let pull=atk?[0,4,7,0,0,0][f]:0
    line(8,1,u-4,v-11,u-4-pull,v,u-4,v+11)
    for(let i=0;i<2;i++)line(i?4:1,i?1:3,u-4,v-11,u+1,v-7,u+3,v,u+1,v+7,u-4,v+11)
    line(2,2,u,v,u+3,v)
   }else{
    oval(u,v,tank?7:6,tank?9:7,16,3)
    if(tank)poly(17,u-7,v,u+7,v,u,v+13)
    oval(u,v,tank?5:4,tank?7:5,2,2)
    if(tank){
     poly(18,u-5,v-6,u,v-8,u+5,v-6,u+5,v+3,u,v+10,u-5,v+4)
     poly(12,u,v-5,u+3,v,u,v+6,u-3,v)
     line(19,1,u-5,v-6,u,v-8,u+4,v-6)
    }else{
     for(let i of [-2,1])line(2,1,u+i,v-4,u+i,v+4)
     oval(u,v,2,2,16,3);put(u-3,v+4,0)
    }
    return
   }
  }else if(!arch){
   let angle=atk?[-.3,-1.45,-2.35,.2,.96,.8][f]:.79+step*.16
   if(runner)angle=atk?angle*.7:.42+step*.22
   let dx=(runner?sign:back?-1:1)*S(angle),dy=C(angle),len=runner?6:tank?15:13
   if(side&&atk){dx=S(angle+1.05);dy=-C(angle+1.05);if(!runner&&f===2)u=-6}
   if(atk&&!side&&!runner){u=sign*Math.min(8,Math.abs(u));v=Math.min(v,-len)}
   let ex=u+dx*len,ey=v+dy*len
   let w=tank?2.5:1.5
   line(1,3,u-dy*3,v+dx*3,u+dy*3,v-dx*3)
   line(tank?18:4,1,u-dy*3,v+dx*3,u+dy*3,v-dx*3)
   poly(17,u-w*dy,v+w*dx,u+w*dy,v-w*dx,ex+w*dy-2*dx,ey-w*dx-2*dy,ex,ey,ex-w*dy-2*dx,ey+w*dx-2*dy)
   line(20,1,u+dx*2-dy,v+dy*2+dx,ex,ey)
   line(19,1,u+dx*2,v+dy*2,ex-dx,ey-dy)
   if(!runner)put(u+dx*5,v+dy*5,3)
  }
  oval(u,v,2,2,tank?16:6,3)
 }
 arm(-1);arm(1)
 if(mage)for(let i=-2;i<=2;i++)line(9,2,x+i*3,y-3-Math.abs(i),x+i*2,y+2-Math.abs(i)*2)
 if(runner)line(13,3,x-4,y-4,x+3,y-3)
 if(robe||arch){
  let base=arch?2:ghost?21:11
  poly(base+1,hx-8,hy,hx-5,hy-6,hx-10,hy-6,hx-4,hy-10,hx+2,hy-9,hx+8,hy,hx+2,hy+6,hx-5,hy+5)
  oval(hx,hy,7,7,base,2)
  line(base+3,1,hx-8,hy-7,hx-4,hy-9,hx,hy-8)
  if(!back)oval(hx+(side?3:1),hy+1,5,5,0)
 }
 let cx=hx+(side?3:0),cy=hy+1
 if(tank){
  oval(hx,hy,7,7,16,3)
  line(19,2,hx-5,hy-4,hx+5,hy-4)
  line(3,1,hx-4,hy-3,hx-3,hy-2,hx-3,hy)
  if(!back){
   line(0,3,cx-5,cy,cx+4,cy)
   line(16,3,cx,cy,cx,cy+5);line(19,1,cx-1,cy,cx-1,cy+4)
  }
 }else if(!ghost&&(!(arch||mage)||!back)){
  let r=arch||mage?4:6
  oval(hx+(side?1:0),hy-1,r,r,6,4)
  if(!back){
   oval(cx,cy+2,r-2,3,7,2)
   for(let i=-1;i<=1;i++)line(10,1,cx+2*i,cy+3,cx+2*i,cy+4)
   put(cx,cy+2,1)
  }
 }
 if(!back)for(let i of (side?[-1]:[-1,1])){
  let a=cx+i*(mage||arch?2:3)+(side?2:0)
  if(!tank&&!ghost){oval(a,cy,2,1,0);line(0,1,a-i,cy-1,a+i,cy-2)}
  if(!dead||f<2){put(a,cy,ghost?26:28);put(a+i,cy,ghost?25:15);if(ghost||tank)put(a,cy+1,ghost?25:28)}
 }
 const out=new Map()
 for(let [key,c] of pixels){
  let u=key%256-100,v=Math.floor(key/256)-100
  if(dead){
   if(f>=2){
    let p=(f-1)/4
    u+=R(p*(v+10)*.32)
    v=R(v*(1-p*.77)-p*3)
    if(f>=4&&((key*31)%17)<(f===4?3:10))continue
   }
  }
  for(let i=R(u*scale);i<Math.max(R(u*scale)+1,R((u+1)*scale));i++)
   for(let j=R(v*scale);j<Math.max(R(v*scale)+1,R((v+1)*scale));j++)
    out.set((j+100)*256+(mirror?-i:i)+100,c)
 }
 let pts=[...out.keys()],xs=pts.map(i=>i%256-100),ys=pts.map(i=>Math.floor(i/256)-100)
 let left=Math.min(...xs),right=Math.max(...xs),top=Math.min(...ys),bottom=Math.max(...ys)
 if(right-left>n-5||bottom-top>n-5)throw Error([id,d,k,f,left,right,top,bottom])
 let ox=Math.max(2-left,Math.min(n-3-right,n/2)),oy=Math.max(2-top,Math.min(n-3-bottom,n-4))
 if(walk&&ox!==n/2)console.log(id,d,k,f,ox-n/2);let buf=Buffer.alloc(n*n*4)
 for(let key of pts)for(let delta of [-256,256,1,-1])if(!out.has(key+delta))out.set(key+delta,0)
 for(let [key,c] of out)buf.writeUInt32BE(colors[c],4*((Math.floor(key/256)-100+oy)*n+key%256-100+ox))
 return buf
}

const int=i=>{let b=Buffer.alloc(4);b.writeUInt32BE(i);return b}
function chunk(type,...data){
 let b=Buffer.concat([Buffer.from(type),...data])
 return Buffer.concat([int(b.length-4),b,int(z.crc32(b))])
}
function png(path,w,h,frames){
 let chunks=[Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',int(w),int(h),Buffer.from([8,6,0,0,0]))]
 let seq=0
 if(frames.length>1)chunks.push(chunk('acTL',int(frames.length),int(0)))
 frames.forEach((b,i)=>{
  if(frames.length>1)chunks.push(chunk('fcTL',int(seq++),int(w),int(h),int(0),int(0),Buffer.from([0,1,0,9,0,0])))
  let raw=Buffer.alloc((4*w+1)*h)
  for(let y=0;y<h;y++)b.copy(raw,y*(4*w+1)+1,y*w*4,(y+1)*w*4)
  let data=z.deflateSync(raw)
  chunks.push(i?chunk('fdAT',int(seq++),data):chunk('IDAT',data))
 })
 fs.writeFileSync(path,Buffer.concat([...chunks,chunk('IEND')]))
}
let row=0
const preview=Array.from({length:96},()=>Buffer.alloc(960*512*4))
for(let [id,n] of sizes.entries()){
 for(let [d,direction] of ['south','west','east','north'].entries()){
  let col=0
  for(let [k,state] of ['idle','walk','attack','hit','death'].entries())for(let f=0;f<[4,6,6,2,6][k];f++,col++){
   let b=frame(id,d,k,f,n)
   csv.push([7,[names[id],direction,state,f].join('_'),col*n,row,n,n,n/2,n-3].join(','))
   for(let j=0;j<n;j++){
    b.copy(atlas,4*((row+j)*W+col*n),4*j*n,4*(j+1)*n)
    for(let i=0;i<n;i++)for(let v=0;v<4;v++)for(let u=0;u<4;u++){
     let a=4*((j+64-n)*4+v+Math.floor(id/3)*256)
     let X=(id%3)*320+160+(i-n/2)*4+u,Y=a/4
     if(Y>=0&&Y<512&&b[4*(j*n+i)+3])preview[d*24+col].writeUInt32BE(b.readUInt32BE(4*(j*n+i)),4*(Y*960+X))
    }
   }
  }
  row+=n
 }
}
png(dir+'.png',W,H,[atlas])
png('art/hollow-legion/preview.png',960,512,preview)
fs.writeFileSync(dir+'.csv',csv.join('\n')+'\n')

