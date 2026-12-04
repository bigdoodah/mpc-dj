#!/usr/bin/env python3
"""Apply the original silver/black SL-1200-inspired colorway to M7G-generated skin art.

Pure image recoloring: retains dimensions, filenames, and MPC TUI button bindings.
The waveform/audio engine and actual touch behavior are unchanged.
"""
from pathlib import Path
from PIL import Image, ImageDraw
import numpy as np

HERE=Path(__file__).resolve().parent
SKIN=HERE/'skin_m7g'


def silverize(p: Path):
    with Image.open(p) as im:
        im=im.convert('RGBA')
        a=np.asarray(im, dtype=np.uint8).copy()
        r,g,b=[a[:,:,i].astype(np.int16) for i in range(3)]
        # Gold/ochre paint and lettering: warm hues with blue channel markedly lower.
        warm=(r > g+6)&(g > b+6)&(r > b+25)&(a[:,:,3]>0)
        # Preserve the intentionally dark panels, change warm strokes and labels
        lum=(r*30+g*59+b*11)//100
        # Main metal chassis should be bright satin silver, with brush texture retained.
        yy,xx=np.indices(r.shape)
        metal=(p.name in {'deck_panel.png','preview_m7g.png'}) & (xx>=12) & (xx<744)&(yy>=12)&(yy<614)
        adjust=np.where(metal&(lum>82),28,11)
        grey=np.minimum(247,lum+adjust)
        # Neutral, slightly cool industrial silver; leave existing blacks unchanged.
        a[:,:,0][warm]=grey[warm].astype(np.uint8)
        a[:,:,1][warm]=np.minimum(255,grey[warm]+3).astype(np.uint8)
        a[:,:,2][warm]=np.minimum(255,grey[warm]+7).astype(np.uint8)
        result=Image.fromarray(a,'RGBA')
        if p.name in {'deck_panel.png','preview_m7g.png'}:
            d=ImageDraw.Draw(result,'RGBA')
            # Red pitch/strobe LED at the left-front edge, off the touch regions.
            d.ellipse((57,506,73,522),fill=(226,49,52,255),outline=(78,17,22,255),width=2)
            d.ellipse((61,510,65,514),fill=(255,195,198,255))
        result.save(p,optimize=True)


def replace_selected_button(p:Path):
    # Preserve readable white lettering and distinguish active controls with red.
    with Image.open(p) as im:
        im=im.convert('RGBA')
        a=np.asarray(im).copy()
        r,g,b=[a[:,:,i].astype(np.int16) for i in range(3)]
        bg=(r>g+13)&(g>b+13)&(r<195)&(a[:,:,3]>0)
        trim=(r>g+13)&(g>b+13)&(r>=195)&(r<251)&(a[:,:,3]>0)
        a[bg,0]=140; a[bg,1]=38; a[bg,2]=49
        a[trim,0]=218; a[trim,1]=52; a[trim,2]=62
        Image.fromarray(a,'RGBA').save(p,optimize=True)


def run():
    for p in sorted(SKIN.glob('*.png')):
        silverize(p)
        if p.name.endswith('_on.png') and p.name.startswith(('pat','play','stop','rpm','test_tap','load','pack','recall')):
            replace_selected_button(p)
    # Previews must be built AFTER recolored component assets, not merely tint the
    # screenshots: this regenerates a truthful screenshot composite of the PNGs.
    panel=Image.open(SKIN/'deck_panel.png').convert('RGBA')
    panel.alpha_composite(Image.open(SKIN/'record.png').convert('RGBA'),(28,32))
    panel.alpha_composite(Image.open(SKIN/'arm.png').convert('RGBA'),(487,76))
    names=['MANUAL','BABY','FORWARD','CHIRP','TRANSFORM','FLARE','CRAB','TEAR']
    # Draw the same eight-button highlight grid that the native skin uses.
    if (SKIN/'pattern_grid.png').exists():
        grid=Image.open(SKIN/'pattern_grid.png').convert('RGBA')
        panel.alpha_composite(grid.crop((0,0,439,115)),(791,319))
    for key,x,y in [('play',42,548),('stop',153,548),('cue',263,548),
                    ('rpm33',376,550),('rpm45',449,550)]:
        file=SKIN/(f'{key}_'+('on' if key in ('play','rpm33') else 'off')+'.png')
        panel.alpha_composite(Image.open(file).convert('RGBA'),(x,y))
    d=ImageDraw.Draw(panel)
    try:
        from PIL import ImageFont
        f=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',17)
        d.text((809,143),'NO SAMPLE LOADED',font=f,fill='#e8eff2')
        f15=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',14)
        d.text((1152,583),'100 BPM',font=f15,fill='#e8eff2')
    except OSError: pass
    d.rounded_rectangle((819,531,1207,536),3,fill='#64717a')
    if (SKIN/'crossfader_cap.png').exists():
        panel.alpha_composite(Image.open(SKIN/'crossfader_cap.png').convert('RGBA'),(1185,507))
    panel.convert('RGB').save(SKIN/'preview_m7g.png',optimize=True)
    (SKIN/'README.txt').write_text(
        'Vinyl Scratch G2 -- classic silver SL-1200 style, with black vinyl, chrome tonearm and red control accents.\n'
        'Native 1280x628 MPC skin. The center label follows the audio playhead. Scratch pads are one-shot. Verify gesture delivery and screen redraw on hardware.\n')
    print('Recolored',len(list(SKIN.glob('*.png'))),'images in',SKIN)
if __name__=='__main__':run()
