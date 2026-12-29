# Tiny MNIST with FTLC 0.5.0 on Apple Silicon

The C++ port of [Miles Cranmer's 154-byte NumPy classifier](https://x.com/MilesCranmer/status/2137236204248764563) matched all 10,000 reference predictions. The largest absolute difference over 570,000 features was 9.095e-13. See the [published expression and independent reproduction](https://news.sulat.com/2026/12/28/smallest-mnist-classifier/).

| Method | Correct on official test set |
|---|---:|
| Original | 9,511 |
| Best individual view on validation (half deskew) | 9,537 |
| Equal sum of winner's six standardized views | 9,545 |
| Evolved formula | **9,557** |

The evolved program fixed 112 errors and introduced 66, a net reduction of 46 out of 489 errors. It keeps the original 57 seed bytes but uses six feature evaluations per digit and additional preprocessing and scoring code. This is an accuracy experiment, not a smaller implementation. The equal sum is a post-selection comparison on the same six views. The 12-digit advantage over it is modest. This is one search seed.

## Method

The C++ code computes only the required inverse DFT coefficients. It uses unsigned multiplication and bit reinterpretation to reproduce signed 64-bit wrapping. No NumPy or FFT dependency is needed for native inference.

Python generates expression trees combining scores from 14 hand-written image transformations including the identity. Each view standardizes the ten scores and flips the sign so larger is better. FTLC compiles 96 new expressions per generation into one executable. The trees use addition, subtraction, average, minimum and maximum, capped at 31 nodes. The best 24 from the cumulative archive supply subtrees for crossover and mutation. Fitness is correct count minus 0.15 per node with hinge loss breaking ties.

Search used training rows 0–9,999. After 20 generations, validation on rows 10,000–19,999 chose among the top 24 and all individual views. The raw classifier scored 9,454, half deskew 9,516 and the winner 9,532 on validation. The official test set was used for reproduction and final reporting only. The original seeds are external and their development history is outside this experiment.

## Repeat from the FTLC workspace root

Use Python 3.10+ with NumPy (reference run used 1.26.4). The local data directory already contains the download. For a fresh copy use the commented command. Run in a separate working directory to keep the saved winner unchanged.

```sh
mkdir -p work/mnist
cd work/mnist
src=../../outputs/TinyMNIST
ft=../native/ftlc
# curl -fsSL https://storage.googleapis.com/tensorflow/tf-keras-datasets/mnist.npz -o mnist.npz
shasum -a 256 mnist.npz
python3 "$src/prepare.py" .
"$ft" -O3 "$src/check.cpp" -o check && ./check
"$ft" -O3 "$src/cache.cpp" -o cache && ./cache
python3 "$src/evolve.py" "$ft" > search.log
cmp winner.hpp "$src/winner.hpp"
"$ft" -O3 "$src/test.cpp" -o test && ./test
```

The test command evaluates the archived winner. To test a new winner, copy test.cpp into the data directory and compile that copy with `-I "$src"` so the local winner.hpp takes precedence. The expected dataset SHA-256 is `731c5ac602752760c8e48fbffcf8c3b850d9dc2a2aedcf2cc48468fc17b673d1`.
