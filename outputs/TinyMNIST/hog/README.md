# Single-pass MNIST in 999 bytes of C23

[Classifier](classifier.c) · [Readable feature extraction](extract.cpp) · [Verification](verify.py)

FTLC 0.5.0 on Apple Silicon macOS classified 9,880 of 10,000 official MNIST test images correctly (98.80%). Clang agreed on all predictions. Against the previous 988-byte classifier, it fixed 187 mistakes and introduced 48. Validation was 9,891 of 10,000. The public test set was used in earlier rounds of this project. This round chose the source on validation results before scoring it on the test set.

The 999 ASCII bytes include math.h's include directive, a loop macro, 384 seed characters and the final newline. The separate CLI and linked runtime are outside the source budget. FTLC's CLI executable was 66,640 bytes.

## Inference

Call f with 784 row-major unsigned bytes for a 28×28 grayscale digit. It returns an integer from 0 through 9. No model file is needed.

1. Estimate slant from image moments. Use 70% of the estimated shear to correct both horizontal location and gradient direction.
2. Pool local gradient responses onto a 4×4 grid, with eight directions per cell. For each direction, retain the positive part of the projection minus 0.7 times gradient magnitude. Triangular spatial weights allow nearby cells to share evidence.
3. Take the square root of each of the 128 totals. Each printable triplet seeds ten weights using the previous classifier's unsigned multiplication rule. Return the highest-scoring digit.

One inference computes one feature vector and one set of ten scores. The code visits the pixels for moments and then for gradient pooling. There is no ensemble or repeated prediction. The compact gradient calculation uses flat neighbor offsets, including across row boundaries at the left and right edges. The intended input is MNIST with blank margins. The weight decoder assumes ASCII and the target's 32-bit signed and unsigned int behavior.

## Repeat from work/mnist

Use the existing raw MNIST files or prepare them with the parent project's prepare.py and mnist.npz. The CLI reads binary images from stdin and outputs one binary byte per digit.

```sh
src=../../outputs/TinyMNIST/hog
ft=../native/ftlc
"$ft" -O3 -std=c23 "$src/cli.c" -o hog98
clang -O3 -std=c23 -pedantic-errors "$src/cli.c" -o hogclang
python3 "$src/verify.py"
```

## Training

FTLC generated features for the first 50,000 training images and the remaining 10,000 validation images. NumPy fitted linear softmax models and compressed them with the previous experiment's error compensation method. Across 36 candidates the best validation score came from thresholded gradient projections, whitening regularization 30, compression regularization 1 and scale 3.0. The matching full-precision model scored 98.94% on validation. The saved logs and template reproduce the selected source with export.py. The template is specific to the thresholded variant.

To rerun in a copy of this directory's project layout, use Python 3.12 with NumPy 1.26.4. The commands overwrite the saved logs and classifier. Linear algebra implementations can affect retraining.

```sh
"$ft" -O3 "$src/extract.cpp" -o hog
for i in 1 2 3; do ./hog .7 6 6 .5 "$i" < x_train > "hog$i"; done
export OPENBLAS_NUM_THREADS=1
python3 "$src/learn.py" hog1 hog2 hog3 > "$src/learn.log"
python3 "$src/compress.py" hog1 hog2 hog3 > "$src/compress.log"
python3 "$src/export.py"
```
