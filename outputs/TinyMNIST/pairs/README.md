# Nonlinear pairs of MNIST stroke features

The single-pass challenger scored **99.08%** on the public MNIST test set. The original scored **99.12%**. The new classifier corrected 25 mistakes and introduced 29. FTLC and Clang agreed on all test predictions, and the five compiled fold programs matched all five trainer error counts. Keep the original champion.

## Selected interaction

The first generation of offspring produced gene 044. Its [997-byte source](classifier.c) replaces a single independent power with

    pow(b[i]+.01*b[i^16],.4)

The feature grid has four columns with eight orientations each. Flipping bit 4 pairs columns 0 and 2, or 1 and 3, at the same row and direction. Mixing happens before the nonlinear power. If a channel is empty and its partner has response y, its output is 0.01⁰·⁴ × y⁰·⁴, about 15.85% of the partner's independent response. A strong local channel therefore feels much less relative change than an empty one.

| Controlled comparison | Five-fold errors / 60,000 |
|---|---:|
| Independent features | 641 |
| Selected interaction | 607 |
| Same pair, 10% mixing | 663 |
| Same pair, power 0.2 | 719 |
| Same rule, adjacent column | 635 |

The selected rule improved three folds, tied one and lost one. Search and refitting took 116.7 seconds after raw pooling, including compilation of the pair transforms.

## Search

A feature index packs four rows, four columns and eight gradient directions. XOR with 1, 2 or 4 pairs directions in a cell. XOR with 8 or 16 pairs horizontal cells, and 32 or 64 pairs vertical cells. For pooled responses x and y, the [evolution program](evolve.cpp) searches the following expressions with exponent p from 0.2 through 0.5.

| Family | Response |
|---|---|
| Weighted sum | (x + a y)ᵖ, with a in {0.01, 0.1, 0.3} |
| Product with self term | (x (x + y))ᵖ |
| Suppression | (x / (1 + y))ᵖ |
| Amplification | (x (1 + y))ᵖ |

Only expressions yielding complete C23 source below 1,000 bytes are eligible. The search starts with four pair formulas, breeds from the best three, and adds four unique formulas per generation for two further generations. The unpaired control uses x⁰·⁴. The raw pooled responses are computed once by the FTLC stroke plugin. Each candidate's expression is compiled by FTLC into a [feature transform](transform.cpp) and inserted into its C23 source. Training normalizes each feature vector by its length, which leaves the predicted class unchanged for a linear readout without bias.

Each candidate retrains the full floating-point model and compresses it separately on each of the [same five folds](../folds/README.md). All augmented copies stay with their source digit. The seed decoder, regularization 0.15 and scale 3.5 are fixed. Ranking minimizes mean extra errors per fold relative to the control plus half the standard deviation of the paired differences, then summed cross-entropy. The folds are used for selection. The public test benchmark has been examined in earlier experiments.

## Byte budget and reproduction

Reusing x, y and t in the moments loop and removing one space in the loop macro reduced the unpaired source from 992 to 985 bytes. The row coordinate uses integer division before assignment to a float. FTLC warns about this intentional conversion. The shortened control reproduced all 10,000 original test predictions. The deployed classifier computes moments and pools strokes for a single prediction. No second model or transformed test image is used.

From the repository root on Apple Silicon with Apple Clang, the existing FTLC bootstrap and work/mnist/mnist.npz, use a new working directory.

    src="$PWD/outputs/TinyMNIST/pairs"
    mkdir -p work/mnist/pairs-run
    cd work/mnist/pairs-run
    sh "$src/run.sh"

Each trial in the [search log](run.log) gives generation, gene, formula, bytes, five validation error counts, penalized score and summed loss. See [compiled verification](verification.log).
