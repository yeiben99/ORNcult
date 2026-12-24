"""Pack UTF-8 catalogs and only the pixel glyphs used by this build."""
import struct,unicodedata as ud,sys
from pathlib import Path
here=Path(__file__).resolve().parent
font=here/'fonts'
def norm(t):
 return ud.normalize('NFC',t.translate(str.maketrans({'\u00a0':' ','\u202f':' ','\u200b':'','\u3000':' ','−':'-','’':"'",'“':'"','”':'"','–':'-','…':'...','\r':''})))
langs=['en','ja','es','fr','it','de','zh-CN','zh-TW','ko','pt-BR']
titles=['ENGLISH','日本語','ESPAÑOL','FRANÇAIS','ITALIANO','DEUTSCH','简体中文','繁體中文','한국어','PORTUGUÊS (BR)']
def glyphs(locale):
 p=font/('fusion-pixel-12px-monospaced-'+locale+'.bdf')
 data={}
 for b in p.read_text(encoding='utf8').split('STARTCHAR ')[1:]:
  k=int(b.split('ENCODING ')[1].split()[0])
  if k<0:continue
  wide=int(b.split('DWIDTH ')[1].split()[0])
  w,h,x,y=map(int,b.split('BBX ')[1].split('\n')[0].split())
  rows=[0]*12
  for i,s in enumerate(b.split('BITMAP\n')[1].split('ENDCHAR')[0].split()):
   j=i+10-h-y
   if 0<=j<12:rows[j]=(int(s,16)<<16)>>(len(s)*4+x)&65535
  data[chr(k)]=struct.pack('<B12H',wide,*rows)
 return data
def disk_font(glyphs):
 # Match IOCS $16 in main.cpp. A clean install can use the bundled OFL
 # font for the native Japanese lines when there is no local CGROM.DAT.
 data=bytearray(0x38000)
 for hi in [*range(0x81,0xa0),*range(0xe0,0xf0)]:
  for lo in range(0x40,0xfd):
   if lo==0x7f:continue
   row=(hi-(0x81 if hi<0xa0 else 0xc1))*2+(lo>=0x9f)
   if 8<=row<15:continue
   if row>=15:row-=7
   col=lo-0x9f if lo>=0x9f else lo-0x40-(lo>=0x80)
   pos=(row*94+col)*32
   if pos>=len(data):continue
   c=bytes([hi,lo]).decode('shift_jis','ignore')
   if c not in glyphs:continue
   width,*bits=struct.unpack('<B12H',glyphs[c])
   for y,mask in enumerate(bits):
    struct.pack_into('>H',data,pos+4+2*y,mask>>((16-width)//2))
 (here/'jis.bin').write_bytes(data)
def write():
 rows={}
 for table in sorted(here.glob('*.txt')):
  if table.name.endswith('LICENSE.txt'):continue
  for i,line in enumerate(table.read_text(encoding='utf-8-sig').splitlines()):
   if not line or line.startswith('#'):continue
   cells=line.split('|')
   if len(cells)!=10 or not all(cells):raise ValueError((table,i+1,cells))
   key,es,fr,it,de,pt,ja,cn,ko,tw=cells
   if key in rows:raise ValueError(key)
   rows[key]=dict(zip(langs[1:],(ja,es,fr,it,de,cn,tw,ko,pt)))
 glyphCache={}
 output=bytearray()
 def integer(n):output.extend(struct.pack('<I',n))
 def string(s):output.extend(s.encode()+b'\0')
 for code,title in zip(langs,titles):
  translations={k:r[code] for k,r in rows.items()} if code!='en' else {}
  # Keep the game's capitals for UI, sentence case for text and subtitles.
  entries={s:norm(t.upper() if s.isupper() and len(s)<=40 else t) for s,t in translations.items() if s!=t}
  string(code);string(title);integer(len(entries))
  for s,t in entries.items():string(s);string(t)
  chars=set(''.join(entries.values())+title+''.join(chr(x) for x in range(32,127)))
  chars.discard('\n')
  script={'ja':'ja','zh-CN':'zh_hans','zh-TW':'zh_hant','ko':'ko'}.get(code,'latin')
  if script not in glyphCache:glyphCache[script]=glyphs(script)
  g=glyphCache[script]
  unknown=chars-g.keys()
  if unknown:
   print('UNSUPPORTED',code,repr(unknown))
   if '--preview' not in sys.argv:raise ValueError(code)
  integer(len(chars-unknown))
  for c in sorted(chars-unknown):integer(ord(c));output.extend(g[c])
  print(code,len(entries),len(chars))
 disk_font(glyphCache['ja'])
 (here/'local.bin').write_bytes(output)
if __name__=='__main__':write()
