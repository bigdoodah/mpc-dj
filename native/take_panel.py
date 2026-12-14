"""Render the Takes help panel independently of MIDI assignments."""
from make_skin_m7g import D, Image, ImageDraw, rounded, txt

def render(export=True):
    tray=Image.new('RGB',(1280,628),'#152128');g=ImageDraw.Draw(tray)
    rounded(g,(27,19,1253,609),16,'#1c282f','#6d5a40',2)
    txt(g,(62,44),'SCRATCH TAKES',34,'#f8ce80',True)
    txt(g,(63,101),'Choose a slot. Tap TAKE REC on M7G, then press PLAY or grab the platter to start.',18,'#dce1e3')
    txt(g,(63,134),'STOP brakes the deck. PLAY resumes. Tap END to save the take, then PREVIEW to listen.',18,'#dce1e3')
    rounded(g,(62,320,1209,418),10,'#121c21','#594a35',2)
    txt(g,(79,337),'SELECTED TAKE',14,'#d8b06d',True)
    txt(g,(62,541),'12 seconds per slot  /  Project save retains your moves; keep the original source sample.',16,'#acbbc2')
    if export:
        rounded(g,(683,446,1209,517),9,'#121c21','#594a35',2)
        txt(g,(698,453),'EXPORT STATUS',11,'#d8b06d',True)
    tray.save(D/'takes_panel.png')

if __name__=='__main__':
    render()
