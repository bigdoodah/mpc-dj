const fs=require('fs'),sharp=require('sharp');
let s='',links=[],outlinks=[],current=0;
const W=1280,H=800,white='#f4f6f8',text='#dce1e6',gray='#adb5c0',dim='#8d98a6',line='#50565e',panel='#282c31',black='#0d1015',red='#ff5363',orange='#ffb35b',blue='#61b6ff',green='#68e3b0',bg='#17191c';
const names=['Fresh','Ahhh','Hit It','Snare','Missy','Horn','Break','Yeah'],colors=[red,'#f6cf55','#5edad0','#6caeff','#bc90ff','#ff9858','#69ccfc','#8dde83'];
const tabs=['Deck','Scratch','Samples','Studio','Settings'];
const add=x=>s+=x;
function box(x,y,w,h,fill,r=0,stroke='none',sw=1,a=1){add(`<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${r}" fill="${fill}" stroke="${stroke}" stroke-width="${sw}" opacity="${a}"/>`)}
function circle(x,y,r,fill,stroke='none',sw=1){add(`<circle cx="${x}" cy="${y}" r="${r}" fill="${fill}" stroke="${stroke}" stroke-width="${sw}"/>`)}
function path(d,c,w=2,f='none',a=1){add(`<path d="${d}" stroke="${c}" fill="${f}" stroke-width="${w}" stroke-linecap="round" stroke-linejoin="round" opacity="${a}"/>`)}
function rule(x,y,x2,y2,c=line,w=1){path(`M${x} ${y} L${x2} ${y2}`,c,w)}
function label(x,y,t,size=23,c=white,weight=700,align='start',spacing=0){add(`<text x="${x}" y="${y+size*.346}" font-family="Roboto,DejaVu Sans" font-size="${size}" font-weight="${weight}" text-anchor="${align}" fill="${c}" letter-spacing="${spacing}">${String(t).replaceAll('&','&amp;').replaceAll('<','&lt;')}</text>`)}
function cap(x,y,t,c=gray,size=17,align='start'){label(x,y,t.toUpperCase(),size,c,700,align,1.25)}
function mid(x,y,t,size=23,c=white,weight=700){label(x,y,t,size,c,weight,'middle')}
function end(x,y,t,size=23,c=white,weight=700){label(x,y,t,size,c,weight,'end')}
const legacyMetal=new Map();
function image(f,x,y,w,h){add(`<image x="${x}" y="${y}" width="${w}" height="${h}" xlink:href="data:image/png;base64,${(legacyMetal.get(f)||fs.readFileSync(f)).toString('base64')}"/>`)}
// Only remap large, flat background fills of the legacy screen artwork.
// Color-coded indicators and the original text, boundaries and controls are retained.
async function prepareLegacyMetal(){
 for(const j of [6,7,8,9,10,11]){
  const f=base+orig.tabs[j].componentDefinition.backgroundData.focussed.image;
  if(legacyMetal.has(f))continue;
  const {data,info}=await sharp(f).ensureAlpha().raw().toBuffer({resolveWithObject:true});
  const counts=new Map();
  for(let i=0;i<data.length;i+=4){const k=data.readUInt32BE(i);counts.set(k,(counts.get(k)||0)+1)}
  const fills=new Map();
  for(const [k,n] of counts){const r=k>>>24,g=(k>>>16)&255,b=(k>>>8)&255,a=k&255;
   if(a===255&&n>info.width*info.height*.025&&Math.max(r,g,b)<75){
    const lum=.2126*r+.7152*g+.0722*b;
    fills.set(k,Math.round(41+(lum-20)*1.15));
   }
  }
  for(let y=0;y<info.height;y++){
   const shade=6*Math.cos(y/info.height*Math.PI*2.2)+((y%4===0)?2.5:-.8);
   for(let x=0;x<info.width;x++){
    const i=(y*info.width+x)*4,k=data.readUInt32BE(i);if(!fills.has(k))continue;
    const c=Math.max(25,Math.min(82,Math.round(fills.get(k)+shade+5*x/info.width)));
    data[i]=c;data[i+1]=c+3;data[i+2]=c+7;
   }
  }
  legacyMetal.set(f,await sharp(data,{raw:info}).png().toBuffer());
 }
}
function link(x,y,w,h,dest){links.push([x,y,w,h,dest])}
function g(t){add(`<g transform="${t}">`)}function close(){add('</g>')}
const icons={
  menu:'M3 5h18M3 12h18M3 19h18',folder:'M2 19V5a1 1 0 0 1 1-1h6l2.5 3H21a1 1 0 0 1 1 1v11a1 1 0 0 1-1 1H3a1 1 0 0 1-1-1ZM3 10h18',save:'M4 3h12l5 5v13H3V3ZM7 3v6h9V3M7 21v-7h10v7',down:'M5 9l7 7 7-7',right:'M9 5l7 7-7 7',left:'M15 5l-7 7 7 7',play:'M5 3.5L20 12 5 20.5Z',stop:'M5 5h14v14H5Z',skip:'M5 4v16M20 4L8 12l12 8Z',sync:'M20 9A8.5 8.5 0 0 0 5 6L3 9M3 4v5h5M4 15a8.5 8.5 0 0 0 15 3l2-3M21 20v-5h-5',edit:'M14.5 5.5l4 4M4 16L17 3a1.5 1.5 0 0 1 2 0l2 2a1.5 1.5 0 0 1 0 2L8 20l-5 1Z',star:'M12 2l3 6.6 7.3.8-5.5 5 1.6 7.2L12 18l-6.4 3.6 1.6-7.2-5.5-5L9 8.6Z',check:'M4 12l5.5 5.5L20 6.5',vol:'M3 9h4l5-5v16l-5-5H3ZM16 9q3 3 0 6M19 6q6 6 0 12',reverse:'M12 5l-9 7 9 7ZM22 5l-9 7 9 7Z',wave:'M2 10v4M6 6v12M10 2v20M14 8v8M18 4v16M22 9v6',export:'M12 15V3M7 8l5-5 5 5M3 14v5a2 2 0 0 0 2 2h14a2 2 0 0 0 2-2v-5',record:'M12 2a10 10 0 1 1 0 20 10 10 0 1 1 0-20ZM12 8a4 4 0 1 0 0 8 4 4 0 1 0 0-8Z',disc:'M12 2a10 10 0 1 1 0 20 10 10 0 1 1 0-20M12 8a4 4 0 1 1 0 8 4 4 0 0 1 0-8M5.5 12a6.5 6.5 0 0 1 6.5-6.5M18.5 12a6.5 6.5 0 0 1-6.5 6.5',grid:'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z',sliders:'M3 6h5m4 0h9M3 12h11m4 0h3M3 18h3m4 0h11M8 4v4h4V4ZM14 10v4h4v-4ZM6 16v4h4v-4Z',controller:'M2 5h20v14H2ZM6 9h3v3H6zM14 9h4M14 13h4M6 16h3',reset:'M3 10a9 9 0 1 1 1 7M3 4v6h6',info:'M12 2a10 10 0 1 1 0 20 10 10 0 1 1 0-20ZM12 11v6M12 7v.3',fx:'M3 12h4l3-9 4 18 3-9h4',plus:'M12 4v16M4 12h16',cut:'M4 5h16M4 19h16M6 2v6M17 16v6M6 12h12',clip:'M3 5h4v14H3M21 5h-4v14h4M10 9v6M13.5 7v10',tempo:'M3 20h18L15 4H9ZM12 16l6-10',effect:'M2 9v6M6 5v14M10 8v8M14 10v4M18 7v10M22 9v6',pen:'M4 19v-5l12-12 5 5-12 12H4ZM13 5l5 5M3 22h18',trim:'M3 4h4v16H3M21 4h-4v16h4M10 9v6M14 7v10'};
function icon(k,x,y,size=24,c=white,bold=2,fill=false){g(`translate(${x-size/2} ${y-size/2}) scale(${size/24})`);path(icons[k],c,bold,fill?c:'none');close()}
function button(x,y,w,h,t,opt={}){let {fill='url(#key)',edge='#49505a',c=white,fs=21,ic='',is=23,r=8,offset=0,solid=false}=opt;box(x,y+2,w,h,'#07090d',r);box(x,y,w,h,fill,r,edge,1.4);if(fill==='url(#key)')rule(x+7,y+3,x+w-7,y+3,'#8a9096',.65);let ix=x+w/2+offset;if(ic){let wid=t.length*fs*.56;icon(ic,ix-(wid+10)/2,y+h/2,is,c,2,solid);ix+=(is+10)/2}mid(ix,y+h/2,t,fs,c)}
function active(c=orange){return {fill:c,c:'#101317',edge:c}}
function defs(){
add(`<defs>
<linearGradient id="key" x2="0%" y2="100%"><stop stop-color="#575d64"/><stop offset=".08" stop-color="#41464c"/><stop offset=".52" stop-color="#292e33"/><stop offset="1" stop-color="#1b1e22"/></linearGradient>
<linearGradient id="pad" x2="0%" y2="100%"><stop stop-color="#41464d"/><stop offset=".10" stop-color="#353a40"/><stop offset="1" stop-color="#202429"/></linearGradient>
<linearGradient id="metal" x2="35%" y2="100%"><stop stop-color="#777e85"/><stop offset=".23" stop-color="#555b62"/><stop offset=".49" stop-color="#626970"/><stop offset=".82" stop-color="#42484f"/><stop offset="1" stop-color="#343a40"/></linearGradient>
<linearGradient id="faceplate" x2="24%" y2="100%"><stop stop-color="#626970"/><stop offset=".18" stop-color="#485057"/><stop offset=".46" stop-color="#555d64"/><stop offset=".72" stop-color="#3a4148"/><stop offset="1" stop-color="#2c3238"/></linearGradient>
<linearGradient id="panelmetal" x2="20%" y2="100%"><stop stop-color="#515960"/><stop offset=".16" stop-color="#41484e"/><stop offset=".48" stop-color="#3c434b"/><stop offset=".85" stop-color="#30363c"/><stop offset="1" stop-color="#292f35"/></linearGradient>
<linearGradient id="padmetal" x2="0%" y2="100%"><stop stop-color="#555d65"/><stop offset=".07" stop-color="#494f56"/><stop offset=".4" stop-color="#353c43"/><stop offset=".85" stop-color="#2a3036"/><stop offset="1" stop-color="#20252a"/></linearGradient>
<linearGradient id="bezelmetal" x2="0%" y2="100%"><stop stop-color="#c5cbd0"/><stop offset=".25" stop-color="#75818a"/><stop offset=".53" stop-color="#515b64"/><stop offset=".8" stop-color="#858c92"/><stop offset="1" stop-color="#3b4147"/></linearGradient>
<linearGradient id="chassis" x2="25%" y2="100%"><stop stop-color="#303439"/><stop offset=".48" stop-color="#23272b"/><stop offset="1" stop-color="#181b1e"/></linearGradient>
<linearGradient id="recess" x2="0%" y2="100%"><stop stop-color="#0a0c0f"/><stop offset="1" stop-color="#171b1e"/></linearGradient>
<linearGradient id="ring" x2="100%" y2="100%"><stop stop-color="#e3e7eb"/><stop offset=".27" stop-color="#858a90"/><stop offset=".5" stop-color="#31363a"/><stop offset=".77" stop-color="#c2c6c9"/><stop offset="1" stop-color="#5d6268"/></linearGradient>
<linearGradient id="steel" x2="100%" y2="100%"><stop stop-color="#e7ebf4"/><stop offset=".23" stop-color="#828893"/><stop offset=".48" stop-color="#f0f3f6"/><stop offset=".79" stop-color="#939da7"/><stop offset="1" stop-color="#5a626f"/></linearGradient>
<linearGradient id="tone" x2="100%" y2="65%"><stop stop-color="#42454d"/><stop offset=".53" stop-color="#252935"/><stop offset="1" stop-color="#333b43"/></linearGradient>
<linearGradient id="rubber" x2="100%" y2="0%"><stop stop-color="#101316"/><stop offset=".3" stop-color="#43494e"/><stop offset=".68" stop-color="#272b30"/><stop offset="1" stop-color="#0e1116"/></linearGradient>
<pattern id="brushed" width="4" height="4" patternUnits="userSpaceOnUse"><path d="M0 0H4M0 2H4" stroke="#fff" stroke-width=".45" opacity=".11"/></pattern>
</defs>`)}
function shellRim(){
 box(3,3,1274,622,'none',12,'#969da4',1.3);box(6,6,1268,616,'none',10,'#262c32',1.1);
 for(const [x,y] of [[9,9],[1271,9],[9,619],[1271,619]]){
  circle(x,y,3.5,'#656d74','#b3b9bf',.8);rule(x-1.5,y+1.5,x+1.5,y-1.5,'#292f35',.9);
 }
}
function metalPlate(x,y,w,h,r=10,kind='panelmetal'){
 box(x,y+2,w,h,'#171b1e',r);
 box(x,y,w,h,'url(#bezelmetal)',r,'#20252a',1);
 box(x+2,y+2,w-4,h-4,'url(#'+kind+')',Math.max(2,r-2),'#20262b',.7);
 box(x+3,y+3,w-6,h-6,'url(#brushed)',Math.max(2,r-3));
 rule(x+8,y+3,x+w-8,y+3,'#abb2b9',.65);
}
function metalDisplay(x,y,w,h,r=9){
 metalPlate(x,y,w,h,r,'panelmetal');
 box(x+5,y+5,w-10,h-10,'url(#recess)',Math.max(2,r-3),'#181b1e',1);
}
function deck(){
 // turntable
 box(12,12,660,604,'#07090c',16,'#050609',2);box(12,10,660,605,'url(#metal)',14,'#aeb4ba',2);
 box(18,16,648,593,'none',11,'#25292d',1.3);
 box(12,10,660,605,'url(#brushed)',14);
 for(let [x,y] of [[28,27],[655,27],[28,526],[655,526]]){circle(x,y,5,'#535a65','#b5bdc6',1);rule(x-2,y+2,x+2,y-2,'#262b30',1.5)}
 let cx=294,cy=278;
 circle(cx+2,cy+4,268,'#101215');circle(cx,cy,268,'url(#ring)','#c2c7cc',1.5);
 image('native/skin_m7g/record_base.png',28,12,532,532);
 circle(cx,cy,236,'none','#33363c',1);
 for(let i of [108,111,120,148,149,151,172,188,189,218,220,232])circle(cx,cy,i,'none','#1c1d20',1.7)
 for(let i=0;i<39;i++){let a=(i-19)/55;let x=(d,t)=>cx+Math.cos(a+t)*d,y=(d,t)=>cy+Math.sin(a+t)*d;for(let t of [-.97,2.17])path(`M${x(112,t)} ${y(112,t)}L${x(235,t)} ${y(235,t)}`,'#ddddf0',2.2,'none',.003*(20-Math.abs(i-19)))}
 // Battle Edition: an original armless performance deck with engraved branding.
 box(564,48,90,76,'#22262b',6,'#a0a5aa',1.2);
 mid(609,65,'MPC DJ',18,white);mid(609,84,'BATTLE',14,red);
 mid(609,102,'EDITION',12,gray);rule(575,111,643,111,'#575e65',1);
 let ink='#f3f5f7';
 cap(607,166,'Pitch',ink,17,'middle');
 box(580,196,26,247,'url(#recess)',4,'#a3aab6',1);box(589,201,8,237,'#050608',4);
 for(let i=0;i<=32;i++){let yy=208+7*i;rule(613,yy,613+(i%4?6:13),yy,ink,2)}
 [[211,'+8'],[320,'0'],[432,'−8']].forEach(([y,t])=>end(651,y,t,16,ink));
 circle(629,319,4,green,ink,1.5);button(562,466,88,52,'RESET',{fs:17,edge:'#434851'});
 rule(26,548,659,548,'#525a65',1);rule(26,549,659,549,'#a5acb3',1)
}
function scratchShape(x,y,idx,c){
 let shapes=['0,23 10,1 20,23 30,1 40,23 50,1 60,23 70,1 80,23','0,23 18,2 22,23 40,2 44,23 62,2 66,23 84,2','0,23 12,3 35,23 46,3 71,23 83,3','0,22 14,2 26,7 40,22 55,2 68,7 82,22','0,23 9,1 19,23 38,13 48,1 58,23 74,13 84,1','0,22 24,1 42,22 66,1 84,22','0,22 10,1 14,22 24,1 28,22 39,1 43,22 53,1 57,22 67,1 71,22 82,1','0,23 10,3 19,23 31,14 38,3 48,23 60,14 67,3 77,23 84,14'];
 g(`translate(${x} ${y}) scale(0.86 0.86)`);
 add(`<polyline points="${shapes[idx%8]}" stroke="${c}" fill="none" stroke-width="3" stroke-linecap="round" stroke-linejoin="round" />`);close()
}

const base='native/skin_m7g/',output='art/',read=f=>JSON.parse(fs.readFileSync(f)),orig=read(base+'TUI.json').pageData,ql=read(base+'Q-Links.json'),ps=read('native/params.json'),sub=[],imgs=new Map();
let list=[],handle='',selector=0,sections=[];
const h=p=>typeof p=='string'?p:'Parameter '+p;
function paint(name,w,ht,draw){
 if(imgs.has(name))return name;let prev=s;s='';defs();draw();
 imgs.set(name,`<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" width="${w}" height="${ht}">${s}</svg>`);
 s=prev;return name;
}
function widget(type,name,b,d,focus=true){
 let bounds={version:2,acceptsHWFocus:focus?'Yes':'No',showWhenDataModelInvalid:'Show',whenVisible:'Always',boundsType:'Absolute',bounds:b.map(Math.round).join(' '),additionalInvalidatingHandles:['IndexedEnabling/'+selector+'/'+sections.length+'/'+handle]};
 let a={version:2,componentData:{version:1,name,type,data:d},'handle remapping':{version:1,map:[]},bounds};list.push(a);return a
}
function pic(b,img,p,n){
 let d={version:2,imageType:n?'FilmStrip':'Regular',colour:'0',image:img};
 if(n)Object.assign(d,{numFrames:n,handleName:h(p)});
 widget('Image',img,b,d,false)
}
function ts(size,c,aline='left'){return {version:1,font:{version:1,name:'Roboto',style:'Bold',height:Math.max(22,size)},colour:'ff'+c.slice(1),justification:aline+' verticallyCentred',case:'Original'}}
function txt(p,x,y,w,hg=38,size=24,c=white,al='left'){
 widget('Label','Read '+p,[x,y,w,hg],{version:1,textStyle:ts(size,c,al),type:'Value',handleName:h(p)},false)
}
function val(p,x,y,w,ht=55,size=23,c=white,al='horizontallyCentred'){
 widget('Knob','Set '+p,[x,y,w,ht],{version:5,knobType:'ValueSlider',textStyle:ts(size,c,al),dragOrientation:'Vertical',handleName:h(p)})
}
function btn(p,x,y,w,hg,t,id=1,n=1,opts={}){
 const baseName='k'+String(p).replaceAll('/','_')+'_'+id+'_'+w+'_'+hg+'_'+String(t).replace(/[^a-zA-Z0-9]/g,'')+'_'+(opts.tag||'');
 let frames=[false,true].map(on=>!t?(on?'press.png':'empty.png'):paint(baseName+(on?'1':'0')+'.png',w,hg,()=>{
 button(1,1,w-2,hg-4,t,{fs:20,...opts,...(on?active(opts.selected||orange):{})})}));
 let handleName=h(p);if(opts.hold)handleName='ResetOnGestureEnd/'+handleName;
 widget('Button',t||'Tap '+p,[x,y,w,hg],{version:2,onImage:frames[1],offImage:frames[0],buttonId:id,numButtonsInGroup:n,handleName,gestureBehaviour:opts.hold?'Hold':'Instant'})
}
function go(i,x,y,w,hg,t,o={}){btn(handle,x,y,w,hg,t,i,sections.length,o)}
function tap(p,x,y,w,hg,t,o={}){btn(p,x,y,w,hg,t,1,2,o)}
function slide(p,x,y,w,hg,img='kn.png',vertical=false){
 widget('Slider','Drag '+p,[x,y,w,hg],{version:3,sliderType:'TrackAndThumb',direction:vertical?'Vertical':'Horizontal',thumbImage:img,thumbTrackVisible:false,revealedImage:'',handleName:h(p)})
}
function view(id,draw){
 selector=id;let ix=list.length;let name='p'+sub.length+'_'+id+'.png';pic([0,0,1280,628],name);
 paint(name,1280,628,()=>{const isDeck=sub.length===1&&id<2;box(0,0,1280,628,isDeck?'url(#chassis)':'url(#faceplate)');box(0,0,1280,628,'url(#brushed)');if(!isDeck)shellRim();draw()});
 if(list.length==ix+1)throw Error('empty '+name)
}
function setup(i,arr){
 sections=arr;list=[];handle='Local/'+arr.length+'/mode'+i;
 const a=structuredClone(orig.tabs[0]);a.tabName=tabs[i].toUpperCase();a.fnKeyIndex=i;a.fnKeySubIndex=0;
 a.componentDefinition.componentsData=list;for(let key of ['focussed','unfocussed'])a.componentDefinition.backgroundData[key].image='blank.png';sub.push(a)
}
function old(j,ret=0,y=9,x=15){
 let tab=structuredClone(orig.tabs[j]).componentDefinition;
 image(base+tab.backgroundData.focussed.image,0,0,1280,628);shellRim();
 for(let a of tab.componentsData){const c=a.componentData;if(c.data.textStyle)c.data.textStyle.font.height=Math.max(22,c.data.textStyle.font.height);let w=widget(c.type,c.name,a.bounds.bounds.split(' ').map(Number),c.data,a.bounds.acceptsHWFocus=='Yes');w['handle remapping']=a['handle remapping']}
 box(0,0,j==6?1280:j==7?955:j==9?832:j==12||j==13?810:1280,j==6?104:j==8?131:70,'url(#faceplate)');
 if(j==6){label(374,36,'Select a file to audition or load',22,gray,400);rule(18,85,1262,85)}
 if(j==8){label(27,94,'Legacy banks store the eight main record slots. Use a portable kit for linked cues.',23,gray,400);box(19,546,1242,62,'#182328');label(40,573,'Save a project copy before loading a bank.',21,gray)}
 go(ret,x,y,145,54,'BACK',{ic:'left',fs:18});
 cap(184,35,tab===undefined?'':orig.tabs[j].tabName,white,20)
}
function head(t,ret=0){
 metalPlate(12,10,1256,72,9);go(ret,18,14,148,58,'BACK',{ic:'left'});label(190,43,t,29);txt(385,832,18,418,47,22,orange,'right');rule(18,87,1262,87)
}
function field(p,x,y,w,t,ht=103,sz=26){
 metalPlate(x,y,w,ht,8,'padmetal');cap(x+14,y+23,t,gray,16);icon('down',x+w-24,y+ht*.65,18,gray);val(p,x+10,y+32,w-50,Math.max(48,ht-36),sz,text,'left')
}
function row(p,x,y,w,t){
 label(x,y,t,23,text);box(x+w-545,y-7,394,14,'url(#bezelmetal)',5,'#24292e',1);box(x+w-543,y-4,390,8,black,4,'#090c0e');
 slide(p,x+w-556,y-25,416,50);txt(p,x+w-132,y-25,132,50,24,white,'right')
}
function meter(x,y,w,hg,num,p,clr){
 const f=paint('bars'+num+'.png',32,64*32,()=>{
  for(let i=0;i<32;i++){
   let r=i*.93+.5;
   for(let q=0;q<3;q++)box(1+q*10.4,i*64+32-r,8,2*r,clr,2)
  }});
 for(let i=0;i<num;i++)pic([Math.round(x+i*w/num),y,Math.ceil(w/num),hg],f,p+i,32)
}
// Pixel columns on a fixed dark field. Each high frame draws red from the
// signed upper peak down; its paired low frame masks below the lower peak.
// Markers/cursor/grid are later layers; all precision widgets are read-only.
function precisionDisplay(x,y,w,hg,first,tag){
 const frames=hg+1,fh=tag==='deck'?hg:80,bg='#101316';
 box(x,y,w,hg,bg);
 const hi=paint('prec-'+tag+'-hi.png',2,fh*frames,()=>{
  for(let i=0;i<frames;i++){let top=fh*(1-i/(frames-1));if(top<fh)box(0,i*fh+top,2,fh-top,red)}
 });
 const lo=paint('prec-'+tag+'-lo.png',2,fh*frames,()=>{
  for(let i=0;i<frames;i++){let top=Math.min(fh,fh*(1-i/(frames-1))+fh/hg);if(top<fh)box(0,i*fh+top,2,fh-top,bg)}
 });
 for(let i=0;i<w;i++){
  pic([x+i,y,1,hg],hi,first+i*2+1,frames);
  pic([x+i,y,1,hg],lo,first+i*2,frames);
 }
 const grid=paint('prec-'+tag+'-grid.png',w,hg,()=>{
  for(let j=0;j<=6;j++)path(`M${j*(w-1)/6+.5} 1V${hg-1}`,'#76838f',.7,'none',.22);
  path(`M0 ${hg/2}H${w}`,'#75808a',.8,'none',.45);
 });
 pic([x,y,w,hg],grid);
 const cursor=paint('prec-'+tag+'-cursor.png',w,16*w,()=>{
  for(let i=0;i<w;i++)rule(i+.5,i*16,i+.5,i*16+16,white,1.2);
 });
 pic([x,y,w,hg],cursor,493,w);
}
function makeBasics(){
 paint('empty.png',8,8,()=>box(0,0,8,8,'#ffffff',0,'none',0,.004));paint('press.png',8,8,()=>box(0,0,8,8,white,0,'none',0,.24));paint('blank.png',32,32,()=>box(0,0,32,32,bg));
 paint('pitch.png',54,30,()=>{box(1,1,52,28,'url(#steel)',3,'#0b0c10');box(5,5,44,20,'url(#brushed)',2);rule(4,15,50,15,'#a91e2b',2.5)});
 paint('kn.png',34,38,()=>{circle(17,19,15,white,gray);circle(17,19,8,panel);circle(17,19,4,orange)});
 for(let j=0;j<2;j++)paint('mark'+j+'.png',42,94,()=>{box(1,j?64:0,40,29,orange,4);mid(21,j?78:14,j?'OUT':'IN',15,black);rule(21,5,21,89,orange,3)});
 paint('palette.png',16,8*70,()=>colors.forEach((co,j)=>box(2,j*70+3,12,64,co,5)));
 paint('active.png',132,164,()=>{box(2,84,128,78,'#fff',7,'#fcfcff',3,.26);path('M109 96l12 7-12 7Z',white,1,white)});
 paint('spin5.png',192,192*80,()=>{for(let i=0;i<80;i++){
  g('translate(96 '+(96+i*192)+') rotate('+i*4.5+')');circle(0,0,93,'#202329','#06080a',3);path('M-93 0A93 93 0 0 1 93 0Z','none',0,'#b32132');
  circle(0,0,91,'none','#a8aeb5',1.5);circle(0,0,80,'none','#5a6065',1);box(-6,-86,12,17,'#f7f3eb',3);rule(-88,0,88,0,'#74313b',1);
  label(0,-39,'MPC DJ',30,white,700,'middle',1.1);
  label(0,26,'BATTLE EDITION',14,white,700,'middle',.85);label(0,59,'SIDE A',12,gray,700,'middle',4);
  circle(0,0,10,'url(#steel)','#0b0b0d',3);circle(0,0,3,'#565a63');close()
 }})
}
function fader(){cap(696,507,'Crossfader',gray,18);txt(387,1129,484,128,46,19,green,'right');
 box(694,532,566,76,'url(#recess)',9,'#858b92',1.5);
 for(let i=0;i<25;i++){let xx=719+i*21.5;rule(xx,544,xx,544+(i%4===0?11:6),gray,2);rule(xx,596,xx,596-(i%4===0?11:6),gray,2)}
 box(718,565,519,10,'#030508',4,'#393f48');
 pic([699,529,556,83],'fader_motion.png',247,101);
 widget('XYPad','Instant touch crossfader',[696,531,561,79],orig.tabs[0].componentDefinition.componentsData[19].componentData.data)
}
function deckView(fx){
 deck();
 pic([60,44,468,468],'tape_strip.png',46,80);pic([198,182,192,192],'spin5.png',46,80);
 widget('XYPad','Vinyl XY scratch surface',[28,12,532,532],orig.tabs[0].componentDefinition.componentsData[4].componentData.data);
 slide(4,564,197,58,244,'pitch.png',true);
 button(25,554,132,51,'PLAY',{ic:'play',is:20,solid:true,c:green});
 pic([25,554,132,51],paint('motor.png',132,102,()=>button(1,52,130,47,'PLAY',{...active(green),ic:'play',is:20,solid:true})),2,2);
 tap(36,25,554,132,51,'');tap(37,164,554,122,51,'STOP',{ic:'stop',solid:true});tap(11,293,554,126,51,'CUE',{ic:'skip',c:orange});
 btn(3,444,554,100,51,'33⅓',0,3,{selected:green});btn(3,551,554,106,51,'45',1,3,{selected:green});tap(30,562,466,88,52,'');
 box(690,11,574,139,'url(#metal)',12,'#92999f',1);box(694,15,566,131,'url(#recess)',10,'#0c0f12',1.7);box(709,30,62,37,red,5);
 txt(383,705,25,70,45,21,black,'horizontallyCentred');txt(390,787,23,315,50,28);txt(384,1104,25,139,46,24,text,'right');
 precisionDisplay(711,76,531,57,573,'deck');
 widget('XYPad','Precision waveform scratch surface',[711,76,531,57],{version:1,xPositionHandle:'ResetOnGestureEnd/Parameter 3401',yPositionHandle:'ResetOnGestureEnd/Parameter 3402',image:'wave-touch.png'});
 box(694,159,234,59,'#1b3449',8,'#578ab5',1.5);icon('sync',718,189,22,blue);txt(396,736,163,117,50,22,blue);txt(388,853,163,70,50,16,blue,'horizontallyCentred');
 pic([694,159,234,59],paint('sync_lit.png',234,118,()=>box(2,61,230,55,'none',7,blue,3)),357,2);
 btn(357,694,159,234,59,'');btn(358,939,159,155,59,'SLIP');go(fx?0:1,1105,159,155,59,fx?'CLOSE':'FX',{ic:'fx'});
 if(fx){
  label(697,258,'Performance FX',23);btn(367,893,233,139,45,'FX OFF',0,9,{fs:17,selected:green});btn(528,1045,233,212,45,'HOLD MODE',1,1,{fs:17});
  let fxlist=['Echo Out','Low Pass','High Pass','Vinyl Brake','Backspin','Beat Repeat','Tape Stop','Vinyl Wear'];
  fxlist.forEach((t,i)=>btn(542+i,694+(i%4)*143,292+Math.floor(i/4)*68,137,61,t,1,2,{fs:18,hold:true}));
  box(706,454,397,8,black,4,line);slide(368,695,433,418,50);txt(368,1109,431,137,52,22,orange,'right')
 }else{
  cap(696,264,'Hot cues',text,21);go(2,1030,237,110,51,'EDIT',{ic:'edit',fs:18,is:20});btn(84,1151,237,109,51,'ARM',1,1,{fs:19,c:'#ff8a95',selected:red});
  for(let j=0;j<8;j++){
   let x=Math.round(694+(j%4)*144.5),y=j<4?393:301;
   box(x,y+2,132,81,'#111316',8);box(x,y,132,81,'url(#pad)',8,'#777e86',1.5);rule(x+9,y+3,x+122,y+3,'#91979e',.7);
   cap(x+23,y+22,'A0'+(j+1),text,16);
   pic([x+6,y+6,10,69],'palette.png',534+j,8);pic([x,y,132,82],'active.png',485+j,2);
   txt(397+j,x+21,y+33,104,36,22);
   tap(j<4?85+j:182+j-4,x,y,132,81,'')
  }
 }
 fader()
}


function sampleMain(deckMode){
 const root=deckMode?2:0;
 metalPlate(18,16,300,593,10);cap(37,51,'Cue slots',text,20);txt(383,200,26,92,50,21,orange,'right');
 for(let j=0;j<8;j++){
  let y=83+65*j;
  metalPlate(26,y,284,60,6,'padmetal');box(37,y+12,66,36,black,5);
  mid(70,y+30,'A0'+(j+1),19,white);pic([25,y,285,60],'active.png',485+j,2);
  pic([108,y+9,9,42],'palette.png',534+j,8);txt(397+j,128,y+7,167,46,24);
  tap(j<4?85+j:182+j-4,26,y,284,60,'');
 }
 txt(390,344,21,344,58,28);txt(389,704,24,156,51,22,gray);
 go(root+1,876,17,181,62,'IMPORT',{ic:'folder',is:24,fs:20});go(root+2,1069,17,192,62,'SAVE KIT',{ic:'save',is:23,fs:20});
 metalDisplay(339,98,922,260,9);
 precisionDisplay(358,128,883,183,1635,'samples');
 slide(362,339,109,922,113,'mark0.png');slide(363,339,226,922,113,'mark1.png');
 ['Start','End','Gain','Pitch'].forEach((t,i)=>{
  let x=339+i*233.5;metalPlate(x,377,221,106,9,'padmetal');cap(x+16,402,t,gray,17);
  txt(391+i,x+16,421,176,50,28);icon('down',x+190,446,20,gray);
  widget('Knob','Fine '+t,[x,377,221,106],{version:5,knobType:'FilmStrip',filmStrip:'invis.png',numFrames:2,invert:false,dragOrientation:'Vertical',handleName:h([362,363,364,365][i])})
 });
 txt(385,343,487,585,46,19,gray);
 tap(371,339,538,195,70,'AUDITION',{ic:'vol',c:green,fs:19});
 btn(359,544,538,186,70,'REVERSE',1,1,{ic:'reverse',fs:19,is:20});
 go(root+3,740,538,200,70,'MORE',{ic:'sliders'});
 if(deckMode)go(0,955,538,306,70,'APPLY TO DECK',{...active(orange),ic:'check'});
 else tap(370,955,538,306,70,'APPLY TO CUE',{...active(orange),ic:'check'})
}
function sampleViews(dm){
 let i=dm?2:0;
 view(i,()=>sampleMain(dm));
 view(i+1,()=>{old(6,i);go(i+4,974,8,273,54,'ASSIGN TO CUE',{fs:18,c:orange});});
 view(i+4,()=>old(7,i+1));
 view(i+2,()=>{
  head('Portable kits',i);field(369,28,123,305,'Bank number',120);
  tap(376,367,123,413,120,'SAVE NEW KIT',{ic:'save',c:green});go(i+5,814,123,436,120,'LOAD KIT',{ic:'folder'});
  label(29,294,'A kit includes your cue audio, cue settings, favorites, custom scratches and routine.',24);
  label(29,342,'Choose an unused number. Existing kit folders stay untouched.',23,gray,400);
  cap(29,422,'Location',orange,18);label(29,466,'MPC DJ   /   VST   /   samples   /   Kit-01 … Kit-16',25,text);
  go(i+6,28,535,335,67,'LEGACY BANKS',{fs:19})
 });
 view(i+5,()=>{head('Load selected kit',i+2);txt(369,72,162,600,77,42,orange);
  label(72,290,'This will replace the eight cues and the current scratch settings.',27);
  label(72,341,'Save your project first if you want to keep them.',24,gray);
  tap(377,72,445,434,87,'LOAD SELECTED KIT',{ic:'folder',c:orange});
  go(i+2,531,445,255,87,'BACK')
 });
 view(i+6,()=>old(8,i+2));
 view(i+3,()=>{
  head('Cue details',i);txt(383,27,110,100,57,29,orange);txt(390,151,110,512,57,26);
  ['Attack','Release','Scratch depth'].forEach((t,j)=>field([515,516,514][j],27+310*j,183,293,t,108));
  btn(517,957,183,296,108,'RETURN TO CUE',1,1,{fs:20});
  cap(27,334,'Cue color');for(let j=0;j<8;j++){btn(518,190+j*134,307,123,61,'●',j,8,{fs:35,c:colors[j],selected:colors[j]})}
  cap(27,405,'Pad name');txt(533,191,386,340,42,24);
  field(529,27,448,295,'Character',104,26);
  tap(530,339,448,278,104,'ADD LETTER',{ic:'plus',c:green});tap(531,633,448,279,104,'BACKSPACE');go(i,929,448,324,104,'DONE',{ic:'check',c:orange});
  label(27,588,'Drag to choose a character. An empty name uses the file name.',21,gray,400)
 })
}
const allNames=[...fs.readFileSync('native/engine.c','utf8').split('extended_patterns[]={')[1].split('};')[0].matchAll(/"([^"]+)"/g)].map(m=>m[1]);
allNames.push(...[...fs.readFileSync('native/sc1000/battle.h','utf8').matchAll(/SCORE\("([^"]+)"/g)].map(m=>m[1]));
if(allNames.length!=88)throw Error('names '+allNames.length);
function cuts(bank){
 metalDisplay(18,17,222,65,8);box(31,29,62,41,red,5);txt(383,31,29,62,41,20,black,'horizontallyCentred');txt(390,104,24,124,51,21);
 for(let i=0;i<6;i++)go(i+1,262+78*i,17,70,65,'ABCDEF'[i],{fs:24});
 go(0,734,17,199,65,'FAVORITES',{ic:'star',is:22,solid:true,fs:18});go(7,944,17,85,65,'EDIT',{fs:18});tap(74,1042,17,220,65,'STOP CUTS',{ic:'stop',is:21,c:'#ff8390',solid:true});
 for(let i=0;i<16;i++){
  let j=(3-Math.floor(i/4))*4+i%4,x=18+i%4*314,y=101+Math.floor(i/4)*129;
  let no='ABCDEF'[bank-1]+String(j+1).padStart(2,'0');
  let t=bank===1?[0,0,0,0,0,0,0,0,1,2,3,4,0,6,7,8][j]:bank===2?(j?j+8:5):24+16*(bank-3)+j;
  metalPlate(x,y,301,117,10,'padmetal');
  if(bank==0){
   cap(x+17,y+25,'FAV '+String(j+1).padStart(2,'0'),gray,17);scratchShape(x+207,y+16,j,'#98a9ba');
   txt(550+j,x+16,y+38,275,43,25);txt(495+j,x+17,y+81,256,33,18,gray);
   tap(405+j,x,y,301,117,'');
  }else{
   cap(x+17,y+25,no,gray,18);
   if(t>0){scratchShape(x+207,y+16,t,'#98a9ba');let beats=t>=56?[4,8,16,32][Math.floor(((t-56)%16)/4)]:t>=40?(t>=52?8:4):t>=24?(((t-24)%16)>=8?2:1):t>=21?2:1;
    label(x+17,y+63,allNames[t],allNames[t].length>16?22:25);label(x+17,y+94,beats>=4?beats/4+(beats==4?' bar':' bars'):beats+(beats==1?' beat':' beats'),18,gray);
    tap(ps.findIndex(a=>a.key=='pattern_tap'+t),x,y,301,117,'')
   }else if(j==12){
    label(x+17,y+69,'HOLD TO CUT',26,red);btn(139,x,y,301,117,'',1,1,{hold:true})
   }else{txt(397+j,x+18,y+40,260,52,26);pic([x+278,y+13,12,88],'palette.png',534+j,8);tap(j<4?85+j:182+j-4,x,y,301,117,'')}
  }
 }
}
function favorites(){
 head('Drag to assign favorites');
 for(let j=0;j<16;j++)field(421+j,18+(j%4)*314,100+(3-Math.floor(j/4))*128,302,'Favorite '+(j+1),115,23)
}
function studio5(){
 metalPlate(18,16,1244,357,11);label(42,59,'Last performance',30);circle(326,59,5,green);txt(396,344,38,170,42,21);
 cap(792,59,'Bars',gray,19);for(let k=0;k<4;k++)btn(366,864+k*94,31,85,56,String(1<<k),k,4,{fs:24});
 metalDisplay(39,106,1202,152,8);
 for(let j=0;j<16;j++){let t=51+j*1178/16;rule(t,122,t,246,j%4?'#28323a':'#53616e',1.5)}
 rule(51,187,1228,187,'#465b68',1);
 meter(51,122,1178,130,32,453,'#76c9f4');
 tap(374,39,278,218,74,'PREVIEW',{ic:'play',solid:true,fs:21});txt(386,285,289,252,50,22,text);txt(385,533,289,313,50,20,orange,'right');
 for(let i=0;i<4;i++){tap(373,863,278,378,74,'CAPTURE LAST '+(1<<i)+(i?' BARS':' BAR'),{...active(green),ic:'clip',fs:21,is:26});list.at(-1).bounds.additionalInvalidatingHandles.push('IndexedEnabling/'+i+'/4/Parameter 366')}
 let actions=[['disc','Create scratch','Save platter and fader moves',orange],['pen','Edit routine','Arrange cuts on a beat grid','#bb9eee'],['export','Export audio','Save a WAV file',blue]];
 actions.forEach(([k,t,v,c],i)=>{
  let x=18+i*419;
  metalPlate(x,394,406,215,11,'padmetal');metalDisplay(x+24,416,61,61,11);
  icon(k,x+54.5,446.5,36,c,1.9);icon('right',x+371,449,24,gray,2);
  label(x+24,518,t,30);label(x+24,564,v,22,gray,400);go(i+1,x,394,406,215,'')
 })
}
function creator(){
 head('Create scratch');cap(28,135,'Gesture slot');for(let i=0;i<4;i++)btn(521,26+311*i,170,295,86,'USER '+(i+1),i,4,{fs:24});
 txt(395,28,272,443,57,25,green);
 label(28,362,'Capture audio first. Save its movement here, then play it on another cue.',24,text);
 label(28,404,'Saving replaces the selected gesture in this project.',22,gray,400);
 tap(378,26,464,399,112,'SAVE GESTURE',{ic:'record',c:orange});tap(379,440,464,399,112,'PLAY ON CUE',{ic:'play',c:green});tap(381,854,464,399,112,'STOP',{ic:'stop'})
}
function sequence(){
 head('Routine  /  drag each step');txt(204,547,16,260,56,24,green);
 for(let j=0;j<16;j++)field(437+j,18+(j%4)*314,102+Math.floor(j/4)*101,301,'Step '+(j+1),91,22);
 go(4,18,526,288,80,'STEP DETAILS',{ic:'sliders'});tap(380,320,526,295,80,'PLAY',{ic:'play',c:green});tap(381,630,526,280,80,'STOP',{ic:'stop'});go(5,925,526,337,80,'CLEAR ROUTINE',{c:red})
}
function details(){
 head('Step details',2);field(523,18,110,280,'Choose step',99,22);cap(339,158,'Routine length');for(let i=0;i<4;i++)btn(522,560+177*i,121,165,73,(1<<i)+(i?' BARS':' BAR'),i,4);
 for(let i=0;i<4;i++)field(524+i,18+i*314,245,300,['Speed','Acceleration','Gate open','Length'][i],121,27);
 label(20,407,'Use Push and Pull for individual strokes. Adjust speed, acceleration and gate for each step.',22,gray,400);
 tap(380,18,487,380,95,'PLAY',{ic:'play',c:green});tap(381,420,487,383,95,'STOP',{ic:'stop'});go(2,826,487,436,95,'DONE',{ic:'check',c:orange})
}
function export5(){
 head('Export  /  stereo WAV');txt(386,35,130,425,54,28,white);
 for(let i=0;i<2;i++){btn(519,32+i*616,210,597,85,i?'DRY':'WITH FX',i,2);btn(520,32+i*616,311,597,85,i?'TRIM SILENCE':'KEEP FULL LENGTH',i,2)}
 label(32,442,'24-bit WAV   /   MPC DJ   /   VST   /   samples   /   Cut-0001.wav …',23,gray);
 tap(374,32,493,438,94,'PREVIEW',{ic:'play'});tap(375,492,493,753,94,'EXPORT WAV',{ic:'export',c:green})
}


function prefs(){
 metalPlate(18,17,350,592,10);cap(39,53,'Setup',gray,19);
 let left=[['disc','Platter & fader'],['grid','Pad mapping'],['controller','MIDI controllers'],['sliders','Preferences'],['fader','Touch strip']];
 left.forEach(([k,t],j)=>{
  let x=28,y=73+j*72,on=j===0;
  if(on){box(x,y,330,64,'#3c3126',8,'#cc8b43',1.6);box(x+1,y+9,5,46,orange,2)}
  else if(j>1)rule(x+12,y-4,x+316,y-4,'#343b46');
  if(j===4){
   box(60,y+16,10,32,'none',3,gray,2);box(57,y+23,16,5,orange,2)
  }else icon(k,65,y+32,29,on?orange:gray,1.9);
  label(98,y+32,t,24,on?orange:text);icon('right',326,y+32,21,on?orange:dim,2.4);
  if(j)go(j===4?7:j,x,y,330,64,'')
 });
 btn(566,35,442,315,61,'FOLLOW MPC PLAY',1,1,{fs:19,selected:green});
 tap(372,36,532,312,58,'RESTORE DEFAULTS',{ic:'reset',fs:18,is:21,c:text});
 metalPlate(391,17,870,339,10);
 cap(415,51,'Crossfader',gray,19);rule(415,81,1237,81);
 label(415,129,'Curve',24);for(let i=0;i<2;i++)btn(8,781+231*i,99,220,60,i?'SMOOTH':'SHARP',i,2);
 row(118,415,208,817,'Cut-in distance (%)');rule(415,249,1237,249,'#39424e');
 label(415,301,'Reverse fader',24);label(617,302,'Hamster mode',20,gray,400);
 btn(9,968,271,126,60,'OFF',0,2);btn(9,1106,271,126,60,'ON',1,2);
 metalPlate(391,373,870,236,10);cap(415,408,'Platter',gray,19);rule(415,439,1237,439);
 row(360,415,485,817,'Momentum');row(361,415,562,817,'Touch sensitivity')
}
function more(){
 head('Preferences');
 metalPlate(15,92,1250,88,9);metalPlate(15,184,1250,83,8);metalPlate(15,270,1250,77,8);metalPlate(15,353,1250,75,8);metalPlate(15,437,1250,76,8);metalPlate(15,535,1250,81,8);
 btn(566,19,103,319,68,'FOLLOW MPC PLAY',1,1,{selected:green});txt(567,354,115,304,44,23,green);
 btn(357,694,103,234,68,'BPM SYNC',1,1,{selected:blue});field(10,952,96,310,'Manual BPM',80,23);
 cap(23,222,'Pattern speed');['½ TIME','NORMAL','2× TIME'].forEach((k,j)=>btn(511,253+j*206,188,190,66,k,j,3));
 field(513,890,181,372,'Swing',80,23);
 cap(23,306,'Quantize');['OFF','1/4','1/8','1/16','1/8 T'].forEach((k,j)=>btn(512,253+j*205,272,188,66,k,j,5));
 cap(23,390,'Mod wheel');['SCRATCH','FADER'].forEach((k,j)=>btn(96,253+j*205,356,188,66,k,j,2));
 tap(82,698,356,237,66,'SET MAIN CUE',{fs:18});btn(83,956,356,305,66,'HOLD MAIN CUE',1,1,{hold:true,fs:18});
 cap(23,474,'Pitch wheel');
 btn(568,253,440,188,66,'OFF',0,3);
 btn(568,458,440,394,66,'PITCH FADER',1,3);
 btn(568,869,440,392,66,'PITCH NUDGE  ±2%',2,3);
 rule(24,524,1254,524);txt(39,28,549,410,55,21,gray);
 go(5,476,542,368,70,'FULL DECK CONTROLS',{fs:18});go(6,861,542,399,70,'E + F MIDI LEARN',{fs:18})
}
async function main(){
await prepareLegacyMetal();
makeBasics();
paint('wave-touch.png',4,4,()=>box(0,0,4,4,white,0,'none',0,.004));
paint('invis.png',4,8,()=>box(0,0,4,8,white,0,'none',0,.004));
setup(0,['Deck','FX','Cue','Import','Kits','More','Assign','Load','Banks']);
view(0,()=>deckView(false));view(1,()=>deckView(true));sampleViews(true);
setup(1,['Favorites','A','B','C','D','E','F','Edit']);for(let i=0;i<7;i++)view(i,()=>cuts(i));view(7,favorites);
setup(2,['Cue','Import','Kits','More','Assign','Load','Banks']);sampleViews(false);
setup(3,['Studio','Create','Edit','Export','Step','Clear']);
view(0,studio5);view(1,creator);view(2,sequence);view(3,export5);view(4,details);
view(5,()=>{head('Clear the 16 steps?',2);label(38,223,'Custom gestures and favorites will stay in the project.',26,text);
tap(382,31,337,565,110,'CLEAR ALL STEPS',{c:red});go(2,625,337,624,110,'RETURN TO EDITOR')});
setup(4,['Setup','Map','MIDI','Preferences','Manual','Controls','Learn','Strip']);
view(0,prefs);
view(1,()=>{old(9,0);go(4,505,10,324,55,'MANUAL LEARN')});view(2,()=>old(11,0));view(3,more);
view(4,()=>old(10,1));
view(5,()=>{head('Full deck controls',3);[0,3,4,29,5,6,7,10,2,8,9,118].forEach((p,j)=>{
  let x=20+j%4*315,y=109+155*Math.floor(j/4);field(p,x,y,291,ps[p].name,125,23)
})});
view(6,()=>{head('Learn E and F',3);for(let j=0;j<2;j++){let y=130+j*217;
 label(38,y+44,'Bank '+(j?'F':'E'),29);for(let i=0;i<3;i++)tap(323+j*4+i,207+i*211,y,194,88,['LEARN','CANCEL','DISABLE'][i]);
 txt(326+4*j,856,y,390,86,22,orange);rule(26,y+142,1254,y+142)}});
view(7,()=>{
 head('Live III touch strip');
 metalPlate(22,100,1236,150,11);
 cap(31,153,'Crossfader',gray,20);
 btn(569,254,110,216,84,'OFF',0,3,{fs:23});
 btn(569,489,110,320,84,'HOLD',1,3,{fs:23});
 btn(569,828,110,424,84,'SNAP OPEN',2,3,{fs:23,selected:green});
 label(649,221,'Stay where you lift',22,gray,400,'middle');
 label(1040,221,'Bring the sample back in',22,gray,400,'middle');
 metalPlate(22,269,1236,335,11);
 cap(51,310,'Strip setup',orange,20);
 label(52,364,'1',25,orange);
 label(98,364,'Select Notes. Press Shift + Touch Strip to set the strip octave and note count.',23,text,400);
 label(52,411,'2',25,orange);
 label(98,411,'Tap Learn Ends. Tap the bottom of the strip, lift, then tap the top and lift.',23,text,400);
 rule(50,450,1230,450);
 tap(570,50,470,307,73,'LEARN ENDS',{fs:21});
 tap(571,376,470,207,73,'CANCEL',{fs:20});
 txt(572,619,471,609,72,28,orange,'horizontallyCentred');
 label(52,572,'Busy means the strip stays off. Try the MIDI range after the arrow and learn again.',21,gray,400);
});
const oldRepl=orig.replacementStrings;
for(let i of [172,357,358,359,366,367,511,512,517,518,519,520,521,522,528,566,568,569]){
 const vals=ps[i].options||Array.from({length:1+ps[i].max},(_,k)=>String(k));
 let entry=oldRepl.find(x=>x.key==h(i));if(entry)entry.value=vals;else oldRepl.push({key:h(i),value:vals})
}
orig.tabs=sub;
const map=ql['Screen Mode Q-Links'].map;
const groups=[[7,4,10,368,3,0,96,118,511,513,512,359,367,514,360,361],[10,513,511,512,421,422,423,424,425,426,427,428,429,430,431,432],[362,363,364,365,515,516,514,518,529,369,149,0,13,32,10,359],[366,521,522,523,524,525,526,527,437,438,439,440,441,442,443,444],[118,360,361,10,511,512,513,96,171,172,177,178,0,4,7,29]];
ql['Screen Mode Q-Links'].map=groups.map((g,i)=>{let a=structuredClone(map[0]);a.Tab=i+1;a.SubTab=1;
 g.forEach((p,k)=>a['Q-Links']['Q-Link '+(k+1)]=p);return a});
const refs=new Set(JSON.stringify(orig).match(/[^"/ ]+\.png/g));
 fs.mkdirSync(output,{recursive:true});
 for(let f of refs){
  if(imgs.has(f))await sharp(Buffer.from(imgs.get(f)),{limitInputPixels:false}).png().toFile(output+f);
  else fs.copyFileSync(base+f,output+f)
 }
 fs.writeFileSync(output+'TUI.json',JSON.stringify({pageData:orig},null,2));
 fs.writeFileSync(output+'Q-Links.json',JSON.stringify(ql,null,2));
 console.log(refs.size+' images',sub.map(a=>a.tabName+' '+a.componentDefinition.componentsData.length))
}
main().catch(e=>{console.error(e);process.exitCode=1});

