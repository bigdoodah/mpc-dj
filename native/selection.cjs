const sharp=require('sharp');
async function make(){
 const fs=require('fs'),path='art/TUI.json',ui=JSON.parse(fs.readFileSync(path));
 let changed=0;
 for(const tab of ui.pageData.tabs){
  const w=tab.componentDefinition.componentsData;
  w.forEach((item,j)=>{
   let d=item.componentData.data;
   if(!['import_selection.png','file_selected34.png'].includes(d.image))return;
   const row=Number(w[j+1].componentData.data.handleName.split(' ')[1])-18;
   if(row<0||row>=6||w[j+2].componentData.data.handleName!=='Parameter '+(90+row))throw Error('row mismatch');
   d.handleName='Parameter '+(861+row);d.image='file_selected34.png';
   w[j+2].componentData.data.onImage='file_press34.png';changed++;
  });
 }
 if(changed!==12)throw Error('wrong number of row layers');
 fs.writeFileSync(path,JSON.stringify(ui,null,2));
 const shape=body=>Buffer.from('<svg width="952" height="47" xmlns="http://www.w3.org/2000/svg">'+body+'</svg>');
 const selected=shape('<rect x="1" y="1" width="950" height="45" rx="6" fill="#902632" stroke="#f04b5a" stroke-width="2"/><rect x="4" y="5" width="5" height="37" rx="2" fill="#ff8790"/>');
 const pressed=shape('<rect x="1" y="1" width="950" height="45" rx="6" fill="#ff5363" fill-opacity=".40" stroke="#ff919a" stroke-width="2"/>');
 await sharp({create:{width:952,height:94,channels:4,background:'#00000000'}}).composite([{input:selected,top:47,left:0}]).png().toFile('art/file_selected34.png');
 await sharp(pressed).png().toFile('art/file_press34.png');
}
make().catch(e=>{console.error(e);process.exitCode=1});
