# Joint evolution of pooling geometry and nonlinear stroke interactions

The [995-byte C23 challenger](classifier.c) scored **99.01%** on the public test set against **99.12%** for the 992-byte control. It corrected 27 errors and introduced 38. Keep the original champion. FTLC and Clang agreed on all 10,000 challenger predictions. The five compiled fold models matched the trainer error counts. The control source matched the original byte for byte.

The 12 joint candidates, three controls and two full fits took 169 seconds with prepared images, excluding final verification. FTLC warns about integer division in the shortened moments loop. This is intentional because the pixel row is an integer.

## What the two changes contributed

| Variant | Fold 1 | Fold 2 | Fold 3 | Fold 4 | Fold 5 | Total errors / 60,000 |
|---|---:|---:|---:|---:|---:|---:|
| Original | 115 | 127 | 125 | 128 | 146 | 641 |
| Geometry only | 134 | 114 | 122 | 138 | 139 | 647 |
| Interaction only | 123 | 119 | 135 | 121 | 126 | 624 |
| Both | 119 | 114 | 115 | 122 | 139 | 609 |

Gene 302014 emerged in the first round of offspring. It raised the deskew coefficient from 0.75 to 0.8 and the ink span from 10 to 12. It kept linear spacing at 0.5. In the same spatial cell, it combines directions 90° apart before the power function.

    pow(b[i] + .01*b[i^2], .4)

Changing geometry alone cost six errors. With the interaction active, that geometry saved 15 errors. The combination beat the original in four folds. The [previous pair search](../pairs/README.md) had 607 total errors with a different partner and the original geometry. Its consistency score was −2.35 versus −3.53 here. The joint search required changes to both components, so the prior pair-only program was outside the candidate set.

## What changes together

A candidate has six genes. The first three set deskew strength, linear vertical spacing and the vertical span assigned to cumulative ink. The last three set the mixing coefficient, partner index and exponent. If y is the pixel row relative to the centroid and r is the fraction of image ink accumulated from the bottom, the vertical coordinate before subtracting a cell center is

    v = linear × y + span × (0.5 − r)

Each pair contributes one nonlinear feature. The bitwise XOR mask selects a second direction in the same cell or the same direction in another cell.

    feature[i] = pow(b[i] + mix * b[i ^ mask], power)

FTLC's CSV and stroke plugins specialize the [pooling kernel](../cpp/kernel.cpp). The same [pair expression](../pairs/features.h) goes into the FTLC training transform and the final C23 source. Apple Clang and Accelerate handle the C++ optimizer. The detector, 4 × 4 grid, eight directions, weight decoder and compression settings are fixed.

## Selection

Four initial combinations seed a three-generation search. Each offspring takes grid genes from one of the top three candidates and interaction genes from another draw among those three, then resamples one gene. The search excludes unchanged grids, duplicate combinations and programs over 999 bytes.

Each candidate is refitted on the [same five folds](../folds/README.md), grouping augmented images with their originals. Fitness is the mean error difference from the original control plus half the standard deviation of those differences. Lower is better. Summed cross-entropy breaks ties. These folds guide selection and have been used in earlier experiments.

The winner is locked before testing geometry and pairing separately on the folds. Only the combined winner and the control are retrained on all 60,000 originals and the same augmentation pool for the public test comparison. The public test set has also been used in earlier experiments. Inference makes a single prediction from one moments scan and one feature scan, without combining fold models.

## Reproduce

From the repository root on Apple Silicon with Apple Clang, the project's FTLC bootstrap and work/mnist/mnist.npz, use a fresh build directory.

    src="$PWD/outputs/TinyMNIST/joint-pairs"
    mkdir -p work/mnist/joint-pairs-run
    cd work/mnist/joint-pairs-run
    sh "$src/run.sh"

The [search log](run.log) records gene, formula, source bytes, five error counts, fitness and summed loss for each trial. The [verification log](verification.log) records results from compiled C23.
