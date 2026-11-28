from pathlib import Path
import struct,re,json
b=Path('Content/Input_Action/IMC_BasicPlayer.uasset').read_bytes(); p=360; names=[]
while p<2386:
 n=struct.unpack_from('<i',b,p)[0];p+=4
 names.append(b[p:p+n-1].decode());p+=n+4
imports=[names[struct.unpack_from('<i',b,2906+i*40+20)[0]] for i in range(32)]
pat=struct.pack('<iiii',3,0,32,0);kp=struct.pack('<iiii',22,0,30,0)
rows=[]
for m in re.finditer(re.escape(pat),b):
 a=struct.unpack_from('<i',b,m.start()+25)[0];k=struct.unpack_from('<i',b,b.find(kp,m.start())+25)[0]
 rows.append((imports[-a-1],names[k]))
print(rows)
Path('output/exhibition/input_evidence.json').write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf-8')
for f in Path('Content/BluePrint/UI_Widget/Tutorial').glob('*.uasset'):
 data=f.read_bytes();out=[]
 for off in range(len(data)-8):
  n=struct.unpack_from('<i',data,off)[0]
  if -500<n<-2 and off+4+(-n)*2<=len(data):
   raw=data[off+4:off+4+(-n)*2]
   if raw[-2:]==b'\0\0':
    try:
     s=raw[:-2].decode('utf-16le')
     if any('\uac00'<=c<='\ud7a3' for c in s) and all(c.isprintable() or c in '\r\n\t' for c in s):out.append(s)
    except:pass
 print(f.name, list(dict.fromkeys(out)))
