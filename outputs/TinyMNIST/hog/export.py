from pathlib import Path
root=Path(__file__).resolve().parent
rows=(root/'compress.log').read_text().splitlines()
kind,train,val,base,reg,scale,seeds=max(rows,key=lambda r:int(r.split()[2])).split(' ',6)
assert kind=='hog3' and len(seeds)==384
header,macro,*body=(root/'template.c').read_text().splitlines()
source=header+'\n'+macro+'\n'+''.join(body).replace('SEEDS',seeds)+'\n'
print('Train',train,'validation',val,'bytes',len(source))
assert len(source.encode('ascii'))<1000
(root/'classifier.c').write_text(source)
