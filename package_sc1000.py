#!/usr/bin/env python3
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import argparse, hashlib, json, re, shutil, struct
PLUG='VinylG2 - VST - MPC DJ'
BIN='vinyl_scratch_g2_sc1000_raw-arm64.so'
ROOT=Path(__file__).resolve().parent

def check_elf_arm64(binary: Path) -> None:
    if not binary.is_file():
        raise ValueError(f'No compiled VST2 library at {binary}')
    with binary.open('rb') as handle:
        header = handle.read(64)
    if len(header) < 64 or header[:4] != b'\x7fELF':
        raise ValueError('The binary is not an ELF shared library')
    if header[4] != 2 or header[5] != 1:
        raise ValueError('Expected 64-bit, little-endian ELF for MPC Live 3')
    elf_type, cpu = struct.unpack_from('<HH', header, 16)
    if elf_type != 3 or cpu != 183:  # ET_DYN, EM_AARCH64
        raise ValueError(f'Expected ARM64 shared library (ELF type 3, CPU 183); got ({elf_type}, {cpu})')


def validate_skin(skin: Path, params: list) -> list[str]:
    errs = []
    for file in ['TUI.json', 'Q-Links.json']:
        if not (skin / file).is_file():
            errs.append(f'Missing skin file: {file}')
    if errs:
        return errs
    try:
        tui = json.loads((skin / 'TUI.json').read_text(encoding='utf-8'))
        qlinks = json.loads((skin / 'Q-Links.json').read_text(encoding='utf-8'))
    except (ValueError, OSError) as exc:
        return [f'Invalid skin JSON: {exc}']

    tablist = tui.get('pageData', {}).get('tabs', [])
    if not tablist:
        errs.append('No tabs in TUI.json')
    if len(qlinks.get('Screen Mode Q-Links', {}).get('map', [])) != len(tablist):
        errs.append('Mismatched touchscreen pages and Q-Link maps')
    if qlinks.get('version') != 4:
        errs.append('Unexpected Q-Links schema version')

    images = set()
    pindices = set()

    def walk(x):
        if isinstance(x, dict):
            for k, v in x.items():
                if isinstance(v, str) and k in {'image', 'onImage', 'offImage', 'thumbImage', 'backgroundImage',
                                               'foregroundImage', 'filmStrip', 'revealedImage', 'inactiveImage',
                                               'peakImage', 'rmsImage'} and v:
                    images.add(v)
                walk(v)
        elif isinstance(x, list):
            for v in x:
                walk(v)
        elif isinstance(x, str):
            for v in re.findall(r'Parameter (\d+)', x):
                pindices.add(int(v))
    walk(tui)
    for file in sorted(images):
        if not (skin / file).is_file():
            errs.append(f'Missing skin artwork: {file}')
    for index in pindices:
        if index >= len(params):
            errs.append(f'Skin references nonexistent parameter {index}')
    for entry in qlinks.get('Screen Mode Q-Links', {}).get('map', []):
        mapped = entry.get('Q-Links', {})
        for i in range(1, 17):
            val = mapped.get(f'Q-Link {i}', -1)
            if not isinstance(val, int) or val < -1 or val >= len(params):
                errs.append(f'Invalid Q-Link {i}: {val}')
    return errs




def png_refs(obj):
    if isinstance(obj, dict):
        for v in obj.values(): yield from png_refs(v)
    elif isinstance(obj, list):
        for v in obj: yield from png_refs(v)
    elif isinstance(obj, str) and obj.endswith('.png'):
        yield obj


def write_source(where):
    with ZipFile(where,'w',ZIP_DEFLATED) as z:
        top=('README.md','LICENSE','LICENSE-MIT','Build_Verification.txt','build_sc1000.sh','build_ffmpeg_arm64.sh','build_catalog_release.sh','package_sc1000.py')
        paths=[ROOT/x for x in top]
        for folder in ('native','tests','docs','third_party'):
            paths.extend(p for p in sorted((ROOT/folder).rglob('*')) if p.is_file() and
                         not {'build','__pycache__'}.intersection(p.relative_to(ROOT).parts))
        for p in paths:
            z.write(p,p.relative_to(ROOT).as_posix())


def main():
    cli=argparse.ArgumentParser()
    for name in ('binary','work','output','decoder-exe','decoder-source','decoder-config'):
        cli.add_argument('--'+name,type=Path,required=True)
    a=cli.parse_args()
    check_elf_arm64(a.binary)
    if a.work.exists(): raise ValueError('Choose a new staging directory')
    vst=a.work/PLUG/'VST'
    (vst/'samples').mkdir(parents=True)
    shutil.copy2(a.binary,vst/BIN)
    for name in ('raw-touch.conf','dj-controller.conf.example'):
        shutil.copy2(ROOT/'native'/name,vst/name)
    (vst/'samples/README.txt').write_text('Use IMPORT to load local audio. No demo audio is installed.\n')
    meta={'name':'MPC DJ','manufacturer':'VinylG2','version':'1.3.7',
          'format':'vst2','kind':'instrument','uid':'VnRT','file64':'VST/'+BIN,
          'numInputs':0,'numOutputs':2,'description':'SC1000 scratch instrument with touchscreen input and DJ MIDI Learn'}
    (vst.parent/'plugin.json').write_text(json.dumps(meta,indent=2)+'\n')
    skin_src=ROOT/'native/skin_m7g'
    skin=vst.parent/'Plugin Skins';skin.mkdir()
    charts=json.loads((skin_src/'TUI.json').read_text())
    files={'TUI.json','Q-Links.json'} | set(png_refs(charts))
    for file in sorted(files): shutil.copy2(skin_src/file,skin/file)
    params=json.loads((ROOT/'native/params.json').read_text())
    assert len(params)==289 and [x['key'] for x in params]==(ROOT/'native/params.lock').read_text().splitlines()
    if errors:=validate_skin(skin,params): raise ValueError('\n'.join(errors))
    assert len(charts['pageData']['tabs'])==12
    shutil.copy2(ROOT/'README.md',a.work/'Install_and_Use.md')
    shutil.copy2(ROOT/'Build_Verification.txt',a.work/'Build_Verification.txt')
    shutil.copy2(skin_src/'preview_m7g.png',a.work/'Platter_Layout_Preview.png')
    shutil.copy2(ROOT/'native/sc1000/COPYING',a.work/'COPYING-GPL-2.0.txt')
    write_source(a.work/'Corresponding_Source.zip')
    sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
    expected='05ee0b03119b45c0bdb4df654b96802e909e0a752f72e4fe3794f487229e5a41'
    assert sha(a.decoder_source)==expected
    ff=a.decoder_exe
    with ff.open('rb') as f: header=f.read(64)
    assert header[:6]==b'\x7fELF\x02\x01' and struct.unpack_from('<HH',header,16)==(2,183)
    expected_decoder_sha='2f83f8a4778d0398e03b61219ca92eaba9bc677444f3254f031ffcda2867fe15'
    assert sha(ff)==expected_decoder_sha
    decoder=vst/'bin'/'ffmpeg'
    decoder.parent.mkdir()
    shutil.copy2(ff,decoder)
    decoder.chmod(0o755)
    for license in ('COPYING.LGPLv2.1','COPYING.GPLv2'):
        shutil.copy2(ff.parent/license,decoder.parent/license)
    source=a.work/'FFmpeg_Source'
    source.mkdir()
    shutil.copy2(a.decoder_source,source/a.decoder_source.name)
    shutil.copy2(a.decoder_config,source/'FFmpeg-config.h')
    shutil.copy2(ROOT/'build_ffmpeg_arm64.sh',source/'build_ffmpeg_arm64.sh')
    (source/'README.txt').write_text(
        'Bundled ARM64 FFmpeg 8.0.1 (LGPL-2.1-or-later), built static, with file and pipe only.\n'
        'Matching FFmpeg source, config, and build script are included.\n'
        f'Source SHA256: {expected}\nBinary SHA256: {sha(ff)}\n')
    (a.work/'SHA256SUMS.txt').write_text(''.join(
        f'{sha(p)}  {p.relative_to(a.work).as_posix()}\n'
        for p in (vst/BIN,decoder,source/a.decoder_source.name)))
    with ZipFile(a.output,'w',ZIP_DEFLATED,compresslevel=6) as z:
        for p in sorted(a.work.rglob('*')):
            if p.is_file(): z.write(p,p.relative_to(a.work).as_posix())
    with ZipFile(a.output) as z: assert z.testzip() is None
    print(a.output, a.output.stat().st_size)


if __name__=='__main__': main()
