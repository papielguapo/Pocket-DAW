"""Convert real binjgb frame buffers into shareable, nearest-neighbor screenshots."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
ROOT=Path(__file__).resolve().parents[1]
folder=ROOT/'previews'
for path in folder.glob('emulated-*.rgba'):
    raw=path.read_bytes()
    if len(raw)==160*144*4:
        Image.frombytes('RGBA',(160,144),raw).convert('RGB').resize((640,576),Image.Resampling.NEAREST).save(path.with_suffix('.png'))
names=['rack','browser','piano','wave','song','project']
labels=['1. ELIGE CANAL','2. ELIGE SONIDO','3. PINTA NOTAS','DIBUJA TU ONDA','ORDENA PATRONES','GUARDA CANCIONES']
font=ImageFont.truetype('C:/Windows/Fonts/consola.ttf',22)
sheet=Image.new('RGB',(1536,1044),'#111b22');draw=ImageDraw.Draw(sheet)
for i,(name,label) in enumerate(zip(names,labels)):
    x=24+(i%3)*504;y=24+(i//3)*510
    draw.text((x,y),label,font=font,fill='#edb15b')
    frame=Image.open(folder/f'emulated-{name}.png').resize((480,432),Image.Resampling.NEAREST)
    sheet.paste(frame,(x,y+40))
sheet.save(folder/'interfaz-fl.png')
print('Saved real emulation screenshots and interfaz-fl.png')
