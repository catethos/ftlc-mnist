# 99.04% on MNIST in 999 bytes of C23

[Classifier](classifier.c) · [Binary stdin driver](cli.c) · [Verification](verify.py) · [Readable feature implementation](extract.cpp)

FTLC 0.5.0 on Apple Silicon classified 9,904 of the official 10,000 test digits correctly. Clang gave identical predictions. Compared with the 98.80% HOG model, the new classifier corrected 61 errors and introduced 37, reducing errors from 120 to 96.

The source size counts the include directive, macro, 384 printable seed bytes, whitespace and final newline. The CLI, compiler runtime and math library are separate. The model needs ASCII and the target's 32-bit unsigned arithmetic and signed conversion behavior. The classifier SHA-256 is 5fed0f62a55708868a46b4dd4b7b8b60c2932863b8d3cbde8fd985f7f1bc07fb.

## Run and check

From work/mnist, with the raw MNIST files prepared by TinyMNIST/prepare.py, run

```sh
src=../../outputs/TinyMNIST/evolved
ft=../native/ftlc
python3 "$src/verify.py" "$ft"
"$ft" -O3 -std=c23 "$src/cli.c" -o digit
./digit < x_test > predictions.bin
```

Call f with a pointer to 784 row-major grayscale bytes. The return value is a digit from 0 to 9. The CLI returns one binary byte per image.

## What changed

The model uses one feature vector and one ten-class readout per image. It traverses the pixels to measure image moments and then pools gradients. No ensemble or test-time augmentation is involved.

| Parameter | Previous HOG | Selected |
|---|---:|---:|
| Grid reference | Fixed coordinates | Intensity centroid |
| Horizontal / vertical spacing | 6 / 6 px | 4 / 6 px |
| Triangular pooling radii | 6 / 6 px | 6 / 7 px |
| Slant removed | 70% | 75% |
| Eight orientation bins rotated by | 0 | 0.1 rad |
| Gradient magnitude threshold factor | 0.70 | 0.75 |
| Power applied to pooled response | 0.50 | 0.40 |

Each cell adds a gradient's projection above the threshold, weighted by distance from the cell center. The centers sit at horizontal offsets −6, −2, 2, 6 and vertical offsets −9, −3, 3, 9 relative to the centroid. Each of 128 features expands a three-character seed into ten weights. The compact code traverses features and class indices in reverse. Like the previous model, it uses flat offsets for horizontal gradients across row boundaries and assumes MNIST's blank margins.

## Experiment record

Mutation and crossover explored 112 configurations for each of three grid families. FTLC evaluated feature extraction and NumPy fitted and quantized the linear readout. The initial 4×4 and 5×5 searches ranked proposals using 14,000 training examples and 8,000 internal validation examples. After fitting finalists on 50,000 and validating on 10,000, the best compact candidate scored 99.13% on validation and 98.79% on test (first.c).

The second round evaluated centroid-relative proposals on training rows 25,000–46,999. It selected among compressed finalists trained on rows 10,000–49,999 plus warped copies. The winning geometry got 19,786 of the other 20,000 training digits right (98.93%). The final fit used all 60,000 training images plus 50,000 training-only distortions. Seed sets were ranked by training cross-entropy. The 98.93% selection score is for the earlier fit. The public test set had been used in previous experiments and informed the decision to run this round, so the test result is not a blind estimate.

## Reproduce the winning search

Use Python 3.12 with NumPy 1.26.4. These commands overwrite the associated logs and classifier. Numerical differences can affect retraining. To check the saved source against the archived search without training, run python3 "$src/center_export.py".

```sh
export OPENBLAS_NUM_THREADS=1 CENTER=1 GRID=4
"$ft" -O3 -DCENTER "$src/extract.cpp" -o geom4c
"$ft" -O3 "$src/augment.cpp" -o augment
./augment < x_train > warped
dd if=x_train of=split bs=784 skip=25000 count=22000
python3 "$src/evolve.py" > "$src/center.log"
python3 "$src/centered.py" > "$src/centered.log"
python3 "$src/final_fit.py" > "$src/refit.log"
python3 "$src/center_export.py"
```
