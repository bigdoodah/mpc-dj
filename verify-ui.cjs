const fs=require('fs'),sharp=require('sharp');
const root='art/', data=JSON.parse(fs.readFileSync(root+'TUI.json')).pageData, params=JSON.parse(fs.readFileSync('native/params.json'));
let fmt={572:'24-39 busy > 0-15',31:'Fresh.wav',39:'RAW READY',383:'A01',384:'00:00.284',385:'Ready',386:'4 bars   11.29 s',387:'OPEN',388:'SYNC',389:'2.500 s',390:'Fresh.wav',391:'0.284 s',392:'2.025 s',393:'−2.0 dB',394:'0 st',395:'Empty slot',396:'85.0 BPM',566:'1',567:'MPC playing',118:'3.50',360:'65%',361:'80%',10:'85.0',513:'0%',369:'Kit 01',533:'File name',529:'A'};
Object.assign(fmt,{18:"Intro.wav",19:"Drum Break.wav",20:"Vocal Take 03.mp3",21:"Bass Loop.wav",22:"Piano.mp3",23:"Snare.wav",150:"Samples",16:"Select Audition or Load",15:"1/1"});
let values={863:1,13:0,569:0,2:1,7:.75,247:.75,357:1,362:.11,363:.81,366:2/3,485:1,493:.11,511:.5,566:1};
for(let x=0;x<288;x++){let a=Math.exp(-(x%24)*.18),b=Math.exp(-(x%12)*.38);values[573+x]=(8*Math.round(25*a+5*b)+3)/255}
for(let i=0;i<8;i++){fmt[i+397]=['Fresh','Ahhh','Hit It','Snare','Missy','Horn','Break','Yeah'][i];values[534+i]=i/7}
for(let i=0;i<24;i++)values[50+i]=values[453+i]=.13+.6*Math.abs(Math.sin(i+i*.454));
for(let i=0;i<16;i++){fmt[550+i]=fmt[421+i]=['Baby','Chirp','Flare','Crab','Orbit','Boomerang','Double Tear','Stab','Swing Chirps','Chirp Flare','Stutter Flare','Scratch Drummer','Crab Swing','Two Click Bounce','Triplet Spiral','Orbit Finale'][i];fmt[495+i]='01  /  1 beat';fmt[437+i]='Rest'}
const assert=(v,str)=>{if(!v)throw Error(str)};
const idx=t=>t?Number(t.split(' ').at(-1)):0;
async function render(tab,mode){
let comp=[],targets=[];
for(const child of tab.componentDefinition.componentsData){
 const b=child.bounds, [x,y,w,h]=b.bounds.split(' ').map(Number);const a=child.componentData,d=a.data;
 assert(x>=0&&y>=0&&w>0&&h>0&&x+w<=1280&&y+h<=628,a.name+' bounds '+b.bounds);
 for(let m of JSON.stringify(d).matchAll(/Parameter (\d+)/g))assert(+m[1]<params.length,'invalid '+m[1])
 if(!b.additionalInvalidatingHandles.every(q=>{let [z,j,n,...other]=q.split('/');return (other[0]=='Local'?mode:Math.round((n-1)*values[idx(other[0])]))==j})) continue;
 let p=idx(d.handleName),v=(d.handleName||'').startsWith('Local/')?mode/(d.numButtonsInGroup-1):values[p]??params[p]?.default_norm??0;
 if(!isFinite(v))v=0;
 let file=d.image,rx=x,ry=y,rw=w,rh=h;
 if(a.type=='Button'||a.type=='Knob'||a.type=='XYPad'||a.type=='Slider'){
  for(let t of targets){if(Math.min(x+w,t[0]+t[2])-Math.max(x,t[0])>6&&Math.min(y+h,t[1]+t[3])-Math.max(y,t[1])>6)console.log('overlap',tab.tabName,mode,t[4],a.name)}
  targets.push([x,y,w,h,a.name])
 }
 if(a.type=='Button')file=Math.round((Math.max(2,d.numButtonsInGroup)-1)*v)==d.buttonId?d.onImage:d.offImage;
 if(d.imageType=='FilmStrip')assert((await sharp(root+file).metadata()).height%d.numFrames===0,file+' frames')
 if(a.type=='XYPad'||d.filmStrip)continue;
 if(d.thumbImage){file=d.thumbImage;let z=await sharp(root+file).metadata();rw=z.width;rh=z.height;
  rx=Math.round(x+(w-rw)*(d.direction=='Vertical'?.5:v));ry=Math.round(y+(h-rh)*(d.direction=='Vertical'?1-v:.5))}
 if(file){
  let q=sharp(root+file);if(d.numFrames){let z=await q.metadata(),hh=z.height/d.numFrames;q=q.extract({left:0,top:hh*Math.round(v*(d.numFrames-1)),width:z.width,height:hh})}
  comp.push({input:await q.resize(rw,rh,{fit:'fill'}).png().toBuffer(),left:rx,top:ry});
 }else if(d.textStyle){
  let str=String(fmt[p]??params[p]?.name??'');let style=d.textStyle,sz=style.font.height,align=style.justification.split(' ')[0],k=align=='left'?0:align=='right'?1:.5;
  let svg=`<svg width="${w}" height="${h}" xmlns="http://www.w3.org/2000/svg"><text x="${w*k}" y="${h*.5+sz*.35}" font-family="Roboto" font-weight="700" font-size="${sz}" text-anchor="${k==0?'start':k==1?'end':'middle'}" fill="#${style.colour.slice(2)}">${str.replaceAll('&','&amp;')}</text></svg>`;
  comp.push({input:Buffer.from(svg),left:x,top:y})
 }
}
let id=tab.fnKeyIndex+'-'+mode;let img=await sharp({create:{width:1280,height:628,channels:3,background:'#161920'}}).composite(comp).png().toBuffer();fs.writeFileSync('../ui-preview/'+id+'.png',img);await sharp(img).resize(640).png().toFile('../ui-preview/s'+id+'.png')
}
(async()=>{fs.mkdirSync('../ui-preview',{recursive:true});for(const tab of data.tabs){
 let n=Number(tab.componentDefinition.componentsData[0].bounds.additionalInvalidatingHandles[0].split('/')[2]);
 for(let i=0;i<n;i++)await render(tab,i)
}
console.log('verified all visibility states');})()
