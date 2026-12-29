# Density-adaptive pooling

The original grid tracks the image centroid and slant but keeps uniform intervals. The local mesh pulls each of its 16 points toward the intensity-weighted center of a nearby window. The small C23 version instead changes vertical spacing implicitly by accumulating ink from the bottom of the image. Its vertical coordinate is half the centroid-relative height plus 5 minus 10 times the accumulated fraction. The pixel scan runs right to left within each row. The diagram interpolates these coordinates to show approximate sampling centers.

The first screen (compare.log) shows mode, strength, radius, training hits and validation hits for 50,000 / 10,000 images. Mode 0 is regular, 1 local, 2 both marginal distributions, 3 rows, 4 columns and 5 forward running density. The exported mode 6 uses reverse running density to reuse the compact reverse loop macro. The comparison script was run with forward iteration. Mode 5 requires forward accumulation.

The matched augmented fit on those splits gave 9,914 regular vs 9,922 adaptive hits with full precision, then 9,903 vs 9,899 after seed compression. Final training used all 60,000 training images plus the same 50,000 warped examples. On the public test set the 998-byte version corrected 33 errors and added 34 versus the existing classifier. FTLC and Clang agreed on all 10,000 predictions. This benchmark has been inspected in prior experiments.

From work/mnist use the existing training files and warped examples from the evolved experiment. fit_mesh.py overwrites classifier.c. Use NumPy 1.26.4 and Python 3.12.

```sh
src=../../outputs/TinyMNIST/mesh
../native/ftlc -O3 "$src/mesh.cpp" -o mesh
export OPENBLAS_NUM_THREADS=1
python3 "$src/compare.py"
python3 "$src/fit_mesh.py"
../native/ftlc -O3 -std=c23 "$src/cli.c" -o meshfinal
./meshfinal < x_test > mesh.pred
```
