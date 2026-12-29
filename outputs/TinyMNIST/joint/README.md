# FTLC single-pass MNIST under 1,000 bytes

| Source | Bytes | Seed storage | Validation | Official MNIST test |
|---|---:|---:|---:|---:|
| byte.c | 868 | 57 × 1 | 9,605 / 10,000 | 9,587 / 10,000 |
| classifier.c | 988 | 57 × 3 | 9,779 / 10,000 | 9,741 / 10,000 |

These are ASCII source sizes including the math header, macro, seeds and whitespace. The separate binary I/O driver, compiler runtime and math library are excluded. FTLC 0.5.0 on Apple Silicon produced 66,640-byte CLI executables. Clang with C23 and pedantic errors produced identical predictions on all 10,000 test digits for the winner.

## Inference

Call f with a pointer to 784 row-major unsigned bytes for one 28×28 digit. The return value is the digit. The program measures the image moments, removes 75% of the estimated slant by horizontal interpolation, computes gradients, and accumulates 57 real Fourier coefficients. There is one transformed image, one feature vector and one ten-class readout. Single pass refers to a single model evaluation. There are multiple loops over the pixels.

For intensity w and derivative v in channel j, the evolved local response is v times the sum of w times (28 if j < 2 else 64) and 12 times abs(v). The cosine phase uses a 756-step period. The compact version drops the original edge-column weighting and uses a rounded angular constant. Exact C23 validation and test scores are reported above.

Each three-character seed initializes one unsigned 32-bit integer. Successive multiplications by 1664525 wrap modulo 2^32 and the signed values give ten weights. The first character also scales the row. The target uses ASCII, 32-bit int and two's complement signed conversion. The byte version uses the original [Cranmer](https://x.com/MilesCranmer/status/2137236204248764563) power rule and 64-bit long long.

## Training record

The first 50,000 training images drove optimization. The last 10,000 selected the final models. The public test set had been inspected in earlier experiments. No official test predictions were used to rank this run's candidates.

* generate.py and features.cpp build four feature terms for each of five geometric settings. search.cpp alternates seed replacements and coefficient mutations, using a clipped margin objective. The tied one-byte winners were resolved in favor of mode 1, which needs no extra centering code.
* fit.py trains a real-valued softmax classifier. initialize.py maps the fitted weights to 57 printable triplets, compensating for correlations between features as each row is quantized. The initializer with the most correct training predictions starts refinement.
* refine.cpp mutates triplets and feature coefficients on hard training examples. Generation 6 won validation. Relative to the initialized program, one triplet changed and the coefficients moved from 29 and 11 to 28 and 12. Validation rose from 97.77% to 97.79%. Most of the gain came from changing the representation and fitting the initializer. The comparison does not isolate seed width from the new weight generator or training procedure.
* export.py regenerates the compact files from the saved logs. The exported models contain no external weight files.

## Run the saved models

Run from work/mnist with the raw data from TinyMNIST/prepare.py. The prior single/compare.cpp creates single.pred for paired comparisons. Input and output are binary, one byte per pixel and one byte per prediction.

```sh
src=../../outputs/TinyMNIST/joint
ft=../native/ftlc
wc -c "$src/classifier.c" "$src/byte.c"
"$ft" -O3 -std=c23 "$src/cli.c" -o finalwide
sed 's/classifier.c/byte.c/' "$src/cli.c" > smallcli.c
"$ft" -O3 -std=c23 -I "$src" smallcli.c -o finalsmall
for model in finalwide finalsmall; do
    tail -c 7840000 x_train | ./"$model" > "$model.val"
    ./"$model" < x_test > "$model.pred"
done
python3 "$src/score.py"
```

## Repeat the search

These commands regenerate the logs and source files. Python 3.12 with NumPy 1.26.4 was used for the fit. Floating point and shuffle implementations may change selection across machines.

```sh
python3 "$src/generate.py" "$ft"
"$ft" -O3 "$src/search.cpp" -o joint
./joint > "$src/byte.log"
export VECLIB_MAXIMUM_THREADS=1
python3 "$src/fit.py"
python3 "$src/initialize.py" > "$src/init.log"
"$ft" -O3 "$src/refine.cpp" -o refine
sort -k1,1nr "$src/init.log" | head -1 | cut -d' ' -f5- | ./refine > "$src/refine.log"
python3 "$src/export.py"
```
