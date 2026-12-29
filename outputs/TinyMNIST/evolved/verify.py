"""Run from work/mnist, passing the FTLC executable path."""
from pathlib import Path
import subprocess
import sys
import tempfile

root=Path(__file__).resolve().parent
source=(root/'classifier.c').read_bytes()
assert source.isascii() and len(source)<1000
print('C23 bytes',len(source))
pixels=Path('x_test').read_bytes()
truth=Path('y_test').read_bytes()
assert len(pixels)==7840000 and len(truth)==10000
with tempfile.TemporaryDirectory(dir='.') as tmp:
    def predict(compiler,driver):
        binary=Path(tmp)/'predict'
        subprocess.run([compiler,'-O3','-std=c23',driver,'-o',binary],check=True)
        p=subprocess.check_output([binary],input=pixels)
        assert len(p)==10000 and max(p)<10
        return p
    p=predict(sys.argv[1],root/'cli.c')
    assert p==predict('clang',root/'cli.c')
    old=predict(sys.argv[1],root.parent/'hog/cli.c')
right=sum(a==t for a,t in zip(p,truth))
fixed=sum(a==t!=b for a,t,b in zip(p,truth,old))
lost=sum(a!=t==b for a,t,b in zip(p,truth,old))
print('FTLC and Clang agree. Correct',right,'fixed',fixed,'lost',lost)
assert (right,fixed,lost)==(9904,61,37)
