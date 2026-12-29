from pathlib import Path
import subprocess,sys,tempfile
root=Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(dir='.') as temp:
    def predict(name,cc,part):
        src=root/(name+'.c')
        assert src.stat().st_size<1000
        driver=Path(temp)/'main.c'
        driver.write_text((root/'cli.c').read_text().replace('classifier.c',name+'.c'))
        binary=Path(temp)/'predict'
        subprocess.run([cc,'-std=c23','-O3','-I',root,driver,'-o',binary],check=True)
        x=Path('x_'+part).read_bytes()[-7840000:]
        y=Path('y_'+part).read_bytes()[-10000:]
        p=subprocess.check_output([binary],input=x)
        assert len(y)==len(p)==10000 and max(p)<10
        print(name,cc,part,src.stat().st_size,sum(a==b for a,b in zip(p,y)),flush=True)
        return p
    for name in ['regular','ink','validation']:
        predict(name,sys.argv[1],'train')
    p=predict('classifier',sys.argv[1],'test')
    assert p==predict('classifier','clang','test')
    y=Path('y_test').read_bytes()
    q=predict('../evolved/classifier',sys.argv[1],'test')
    print('vs 99.04%',sum(a==b!=c for a,b,c in zip(p,y,q)),sum(a!=b==c for a,b,c in zip(p,y,q)))
