// Apply to the original Build 2009 skin. Preserve every non-waveform control.
const fs=require('fs'),assert=require('assert'),sharp=require('sharp');
(async()=>{
 const path='art/TUI.json',ui=JSON.parse(fs.readFileSync(path));
 const pixels=Buffer.alloc(8*56*256*4);
 for(let k=8;k<256;k++){
  const height=Math.max(1,Math.round((k>>3)*28/31)),core=Math.round(height*(k&7)/7);
  for(let i=0;i<height;i++)for(const y of [27-i,28+i])for(let x=0;x<8;x++)
    pixels.writeUInt32BE(i<core?0xff8892ff:0xf14556ff,((56*k+y)*8+x)*4);
 }
 await sharp(pixels,{raw:{width:8,height:56*256,channels:4}}).png().toFile('art/overview288.png');
 let counts=[];
 for(const t of ui.pageData.tabs){
  const ws=t.componentDefinition.componentsData,out=[];let count=0;
  for(let j=0;j<ws.length;j++){
    const w=ws[j],d=w.componentData.data;
    if(d.image!=='bars24.png'){out.push(w);continue;}
    const [x,y,,h]=w.bounds.bounds.split(' ').map(Number),width=x===711?531:883;
    assert(x===711&&y===76||x===358&&y===128);
    for(let i=0;i<24;i++)assert.equal(ws[j+i].componentData.data.handleName,'Parameter '+(50+i));
    for(let i=0;i<288;i++){
      const a=structuredClone(w),left=Math.round(width*i/288),right=Math.round(width*(i+1)/288);
      a.bounds.bounds=[x+left,y,right-left,h].join(' ');
      a.componentData.name='Overview '+i;
      Object.assign(a.componentData.data,{image:'overview288.png',numFrames:256,handleName:'Parameter '+(573+i)});
      out.push(a);
    }
    count++;j+=23;
  }
  counts.push(count);t.componentDefinition.componentsData=out;
 }
 assert.deepEqual(counts,[3,0,1,0,0]);fs.writeFileSync(path,JSON.stringify(ui,null,2));
 console.log('PASS four waveform regions replaced, original tab scopes retained');
})().catch(e=>{console.error(e);process.exitCode=1});
