#!/usr/bin/env python3
"""Renderuje podglądy ekranów E1003 z polecenia rysowania generowanych przez scenes.cpp.
Uruchamiane w kontenerze ESPHome (ma Pillow). Użycie: render.py <root> <outdir>"""
import json, subprocess, sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
root, out = Path(sys.argv[1]), Path(sys.argv[2]); out.mkdir(parents=True, exist_ok=True)
prev = root/'tools/preview'
F7 = root/'.esphome/font/Inter@700@False@v1.ttf'; F5 = root/'.esphome/font/Inter@500@False@v1.ttf'
MDI = root/'assets/mdi/materialdesignicons-webfont.ttf'
specs = {'f_temp':(F7,88),'f_clock':(F7,190),'f_xl':(F7,120),'f_l':(F7,64),'f_m':(F7,44),'f_s':(F5,32),'f_xs':(F5,26),
         'f_ic_l':(MDI,120),'f_ic_m':(MDI,80),'f_ic_s':(MDI,48)}
GLY=json.load(open(prev/'glyphs.json'))
fonts = {k:ImageFont.truetype(str(p),s) for k,(p,s) in specs.items()}
base = " !#%&()*+,-./0123456789:;<=>?@_ABCDEFGHIJKLMNOPQRSTUVWXYZ[]abcdefghijklmnopqrstuvwxyz°µ³–—…•→ĄĆĘŁŃÓŚŹŻąćęłńóśźż"
with open(prev/'widths.txt','w') as f:
    for k,fo in fonts.items():
        if k.startswith('f_ic'): continue
        for ch in base: f.write(f"{k} {ord(ch)} {round(fo.getlength(ch))}\n")
subprocess.run(['g++','-std=c++20','-O0','-I',str(prev/'mock'),'-I',str(root/'src'),str(prev/'scenes.cpp'),'-o','/tmp/scenes'],check=True)
H_ANCH = {0:'l',1:'m',2:'r'}; 
def anchor(a):  # TextAlign enum (kolejność ESPHome) -> kotwica PIL
    return 'lmr'[a%3] + 'amsd'[a//3]
def draw_scene(name):
    res = subprocess.run(['/tmp/scenes',str(prev/'widths.txt'),name],capture_output=True,text=True,check=True).stdout.splitlines()
    cmds=[]
    for l in res:
        o=json.loads(l)
        if o['o']=='begin': cmds=[]
        else: cmds.append(o)
    im = Image.new('L',(1872,1404),0); d=ImageDraw.Draw(im)
    boxes=[]
    for o in cmds:
        k=o['o']
        if k=='fill': d.rectangle([0,0,1872,1404],fill=o['c'])
        elif k=='rect': d.rectangle([o['x'],o['y'],o['x']+o['w']-1,o['y']+o['h']-1],fill=o['c'])
        elif k=='circ': d.ellipse([o['x']-o['r'],o['y']-o['r'],o['x']+o['r'],o['y']+o['r']],fill=o['c'])
        elif k=='text':
            if not o['t'].strip(): continue
            d.text((o['x'],o['y']),o['t'],font=fonts[o['f']],fill=o['c'],anchor=anchor(o['a']))
            bb=d.textbbox((o['x'],o['y']),o['t'],font=fonts[o['f']],anchor=anchor(o['a']))
            boxes.append((bb,o['t']))
            gs=GLY.get('icons' if o['f'].startswith('f_ic') else o['f'],'')
            miss=sorted({c for c in o['t'] if c not in gs})
            if miss: print(f'  [{name}] BRAK GLIFÓW w {o["f"]}: {miss} w {o["t"]!r}')
            if '…' in o['t']: print(f'  [{name}] UCIĘTO: {o["t"]!r}')
            if bb[0]<0 or bb[2]>1872 or bb[3]>1404: print(f'  [{name}] POZA EKRANEM: {o["t"]!r}')
    for i in range(len(boxes)):
        for j in range(i+1,len(boxes)):
            a,b=boxes[i][0],boxes[j][0]
            w=min(a[2],b[2])-max(a[0],b[0]); h=min(a[3],b[3])-max(a[1],b[1])
            if w>3 and h>3: print(f'  [{name}] NAKŁADANIE: {boxes[i][1]!r} x {boxes[j][1]!r} ({w}x{h}px)')
    # 16 poziomów szarości jak na panelu
    im = im.point(lambda v: round(v/17)*17)
    # ePaper: papier jest jasny; ekran czarny wg projektu - dodaj ramkę urządzenia
    fr = Image.new('L',(1872+160,1404+160),205); fr.paste(im,(80,80))
    fr.save(out/f'{name}.png'); im.save(out/f'{name}_raw.png')
SCENES = ['home','home_summer','home_washer_end','home_washer_stale','home_offline','home_wifi_down','salon','sypialnia','bianka','milena',
          'lazienka','ogrod','ogrod_summer','gosp','covers','acs','cover_detail','cover_detail_closed','climate_detail','climate_detail_off',
          'confirm','pending','vac_docked','vac_cleaning','vac_charging','vac_paused','vac_returning','vac_unavailable','vac_error','vac_confirm',
          'vac_pending','vac_detail','vac_detail_cleaning','vac_detail_paused','vac_detail_offline','diag','diag_step2','diag_done',
          'wienia','wienia_off','wienia_cold','wienia_nomodes','wienia_unavailable','wienia_pending','home_wienia_off','home_wienia_cold','home_wienia_unavailable',
          'air','air_good','air_medium','air_veryhigh','air_extreme','air_nodata','air_longadvice',
          'home_air_good','home_air_low','home_air_medium','home_air_veryhigh','home_air_extreme','home_air_nodata','home_energy_nounit','home_energy_long']
for n in SCENES:
    draw_scene(n); print('ok',n)
