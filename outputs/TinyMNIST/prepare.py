"""Export raw MNIST and an independent reference for the original classifier."""
import numpy as np
from pathlib import Path
import sys

root = Path(sys.argv[1])
data = np.load(root / "mnist.npz")
for split in ("train", "test"):
    for key in ("x", "y"):
        data[key+"_"+split].tofile(root / (key+"_"+split))

weights = [*b"+0GZe1hI-YUmra./_J&UyWxx=xq3f+2_e|#p&fw&0 &SsG-R.b%]Ho@9P"]**np.c_[11:21]
def features(x):
    return np.fft.irfftn(x*np.gradient(np.gradient(x))).T[:, :3].flat[:57]

f = np.array([features(x) for x in data["x_test"]])
pred = (f @ weights.T).argmin(axis=1)
print("NumPy correct:", (pred == data["y_test"]).sum())
f.tofile(root / "reference")
pred.astype("uint8").tofile(root / "pred")
