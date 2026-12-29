from pathlib import Path
test=Path('y_test').read_bytes()
val=Path('y_train').read_bytes()[50000:]
base=Path('single.pred').read_bytes()
assert len(test)==len(val)==len(base)==10000
for name in ['finalsmall','finalwide']:
    for suffix,truth in [('.val',val),('.pred',test)]:
        p=Path(name+suffix).read_bytes()
        assert len(p)==10000 and max(p)<10
        print(name,suffix,sum(a==b for a,b in zip(p,truth)))
    print('fixed',sum(a==b!=c for a,b,c in zip(p,test,base)),
          'broken',sum(a!=b==c for a,b,c in zip(p,test,base)))
