from pathlib import Path
import subprocess,sys
here=Path(__file__).resolve().parent
src=(here.parent/'single/model2.hpp').read_text()
original=next(l.strip() for l in src.splitlines() if 'double z=a[i]' in l)
terms=['a[i]*v[j]*(j>=2)','a[i]*v[j]*(j<2)','v[j]*std::abs(v[j])','a[i]*v[5]']
src=src.replace('struct Cranmer {','struct Cranmer { int term; double skew,center;').replace('0.5*(m*Q','skew*(m*Q').replace('x=i%28+slope','x=i%28+center*X/(m+1e-20)+slope')
src=src.replace(original,'double z=0; switch(term){'+''.join(f'case {i}:z={t};break;' for i,t in enumerate(terms))+'}')
Path('extract.hpp').write_text(src)
subprocess.run([sys.argv[1],'-O3','-I','.',here/'features.cpp','-o','features'],check=True)
subprocess.run(['./features'],check=True)
