const sharp=require('sharp');
async function make(){
 const shape=body=>Buffer.from('<svg width="952" height="47" xmlns="http://www.w3.org/2000/svg">'+body+'</svg>');
 const selected=shape('<rect x="1" y="1" width="950" height="45" rx="6" fill="#902632" stroke="#f04b5a" stroke-width="2"/><rect x="4" y="5" width="5" height="37" rx="2" fill="#ff8790"/>');
 const pressed=shape('<rect x="1" y="1" width="950" height="45" rx="6" fill="#ff5363" fill-opacity=".28" stroke="#ff919a" stroke-width="2"/>');
 await sharp({create:{width:952,height:94,channels:4,background:'#00000000'}}).composite([{input:selected,top:47,left:0}]).png().toFile('art/import_selection.png');
 await sharp(pressed).png().toFile('art/row_on.png');
}
make().catch(e=>{console.error(e);process.exitCode=1});
