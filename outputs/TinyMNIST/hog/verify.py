"""Run in the data directory after building the two CLI programs."""
from pathlib import Path
import subprocess

src = Path(__file__).with_name('classifier.c').read_bytes()
assert len(src) < 1000 and src.isascii()
print('Source bytes', len(src))
for split, expected in [('train', 9891), ('test', 9880)]:
    pixels = Path('x_'+split).read_bytes()[-7840000:]
    labels = Path('y_'+split).read_bytes()[-10000:]
    assert len(pixels)==7840000 and len(labels)==10000
    pred = subprocess.check_output(['./hog98'], input=pixels)
    assert len(pred)==10000 and max(pred)<10
    correct = sum(a==b for a,b in zip(pred,labels))
    print('Validation' if split=='train' else 'Test', correct, 'of 10000')
    assert correct==expected
assert pred==subprocess.check_output(['./hogclang'], input=pixels)
print('FTLC and Clang predictions agree on every test image')
