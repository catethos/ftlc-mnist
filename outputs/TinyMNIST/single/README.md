# Single-pass MNIST with FTLC

The selected [C++ extractor](model2.hpp) and the [compact C23 port](tiny.c) both got 9,582 of 10,000 official MNIST test digits right. All 10,000 predictions agreed. The [C23 baseline](original.c) also matched every original NumPy prediction. FTLC 0.5.0, Apple Silicon macOS, -O3.

| Model | Validation | Official test |
|---|---:|---:|
| Original Cranmer | 94.81% (first split) | 95.11% |
| Local evolution only | 95.03% (first split) | 95.10% |
| Phase correction plus evolution | 93.65% (first split) | skipped |
| Half deskew alone | 95.32% (second split) | 95.38% |
| Half deskew plus evolution | 95.71% (second split) | 95.82% |

The final model corrected 127 of Cranmer's errors and lost 56 previously correct predictions. Compared with half deskew alone, it corrected 68 and lost 24. The first attempt missed by one digit. After observing that result, I used a second training split to evolve the final model. The public test set has been inspected across experiments. It is not a fresh blind benchmark.

## What changed

One prediction uses one horizontally resampled image, one gradient stack, one partial inverse Fourier transform and one classification with Cranmer's unchanged 57 seed bytes. Single pass means one classifier evaluation, not one traversal of the pixels. The hand-written resampling removes half the estimated horizontal slant using image moments. The search changed the pixel-by-channel value before the Fourier transform. With intensity w, channel v, horizontal second derivative h and zero-based channel j, the evolved expression is proportional to

```c
w*v*(j<2 ? 42 : 64) + 10*v*fabs(v) - w*h
```

The first two channels are differences between horizontal and vertical gradients. The remaining four are second derivatives. The compact implementation uses a cosine table with period 756, the least common multiple of 54, 28, 2 and 3. The unnormalized transform and integer coefficients scale all scores by the same positive factor. The C port assumes 64-bit long long and the FTLC target's unsigned-to-signed conversion behavior.

## Search and size

Each run starts with the original product and evolves up to three signed corrections selected from 29 local expressions. Mutation changes coefficients or terms. Crossover recombines subsets. Each generation adds 100 distinct programs, keeping 32 parents by correct count minus two per correction. After 30 generations validation chooses between finalists, preferring fewer terms on ties. Seed 42. FTLC computes basis responses, NumPy combines them using linearity of the DFT and classifier, then FTLC runs the selected formula directly. The inference programs need no cache or NumPy.

Modes 0 and 1 use training rows 0–19,999 for search and 20,000–29,999 for validation. Mode 2 uses 30,000–49,999 and 50,000–59,999. Mode 1 adjusted Fourier phase instead of resampling the input. See local.log and second.log for rankings.

| Measured bytes | Original | Evolved |
|---|---:|---:|
| C++ header | 2,628 | 3,174 |
| Compact C23 source including math header | 768 | 1,039 |
| FTLC CLI Mach-O __text including runtime | 14,404 | 14,852 |
| Whole FTLC CLI | 66,640 | 66,640 |

The CLI sizes include runtime and alignment. They do not measure isolated function size. [LoopyBrainie](https://x.com/LoopyBrainie/status/2137580737448792330) reports a 558-byte C23 function and 866 bytes of code plus constants on a different build. This implementation is larger. [Cranmer's original](https://x.com/MilesCranmer/status/2137236204248764563) counts Python source with NumPy available.

## Reproduce

From work/mnist with raw files and pred created by ../prepare.py (relative to this README). CLI input is concatenated 784-byte uint8 images, output one binary digit byte per image.

```sh
src=../../outputs/TinyMNIST/single
ft=../native/ftlc
"$ft" -O3 "$src/compare.cpp" -o compare && ./compare
"$ft" -O3 -std=c23 "$src/cli.c" -o tiny && ./tiny < x_test > tiny.pred
cmp single.pred tiny.pred
sed 's/tiny.c/original.c/' "$src/cli.c" > baseline.c
"$ft" -I "$src" -O3 -std=c23 baseline.c -o baseline && ./baseline < x_test > baseline.pred
cmp pred baseline.pred
size -m baseline tiny
wc -c baseline tiny "$src/original.c" "$src/tiny.c"
```

To repeat the search, run these before the comparison. This regenerates the headers. Use Python 3.12 and NumPy 1.26.4 for search.py.

```sh
python3 "$src/build.py" "$ft" 0 1 2
uv run --python 3.12 --with numpy==1.26.4 python "$src/search.py" 0 1 2
```
