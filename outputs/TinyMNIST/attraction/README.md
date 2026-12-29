# Evolving the vertical pooling mesh

The search scored 48 rules over six generations using only MNIST training data. The winning density was twice the pixel intensity plus the absolute four-neighbor Laplacian. Gradient magnitude got zero weight in the density rule. Gradients still supply the eight orientation channels.

For each pixel, blend 40% of its centered vertical coordinate with 60% of its position in the cumulative density distribution, scaled to a 20-pixel span. This allocates more pooling resolution to dense strokes and sharp brightness changes. Horizontal deskew stays fixed. Inference computes moments and then pools features in two image scans for one prediction.

![Mesh example](density.png)

## Matched validation comparison

All models use 128 features and 299 bytes of weight seeds. Training uses the first 50,000 digits plus 50,000 augmented examples. Validation uses the last 10,000 training digits.

| Geometry | Float weights | FTLC C23 | Source bytes |
|---|---:|---:|---:|
| Regular | 99.14% | 98.68% | 944 |
| Ink only | 99.17% | 98.64% | 957 |
| Ink + local contrast | 99.21% | 98.94% | 999 |

The compact ink model gets one more prediction correct in compiled C than in the NumPy simulation. The table uses verification.log for compiled scores.

## Public test

After refitting on all 60,000 originals plus augmentation, classifier.c scored 9,893/10,000. FTLC and Clang agreed on every digit. The earlier 999-byte regular model had 384 seed bytes and scored 9,904/10,000. The new model fixed 28 errors and introduced 39. This project has evaluated earlier models on the same public test set.

## Reproduce

Run from work/mnist with the existing raw MNIST files, warped augmentation file and NumPy 1.26.4. The final command alone checks the saved C models. Source sizes include the seeds and exclude the stdin driver.

```sh
src=../../outputs/TinyMNIST/attraction
export OPENBLAS_NUM_THREADS=1
../native/ftlc -O3 "$src/density.cpp" -o density
python3 "$src/search.py" > "$src/search.log"
python3 "$src/experiment.py" > "$src/results.log"
python3 "$src/verify.py" ../native/ftlc
```
