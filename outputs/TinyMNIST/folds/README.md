# Five-fold selection for a single 992-byte MNIST classifier

The [selected classifier](classifier.c) reached **98.99%** on the public test set against **99.12%** for the existing champion. It corrected 24 mistakes and introduced 37. Keep the original. All five compiled fold error counts matched the trainer. FTLC and Clang agreed on all 10,000 final challenger predictions.

## What the folds changed

| Candidate | Fold 1 | Fold 2 | Fold 3 | Fold 4 | Fold 5 | Total errors |
|---|---:|---:|---:|---:|---:|---:|
| Control 0000000 | 115 | 127 | 125 | 128 | 146 | 641 |
| Lowest total 2000000 | 131 | 117 | 111 | 117 | 131 | 607 |
| Selected 0000013 | 114 | 114 | 118 | 124 | 138 | 608 |

Each fold holds out 12,000 original training digits. The [search](evolve.cpp) ranks candidates by mean error difference from the control plus half the population standard deviation of those five differences, smaller first. Summed validation cross-entropy breaks ties. The lowest total came at the cost of 16 extra errors in the first fold. The selected candidate was the only one to improve on all five. These are selection scores, not independent estimates of generalization.

The seven digits specify the [decoder](../weights/decoder.h), regularization index and scale index. The selected candidate was in generation zero. It retained the original decoder, reduced the compression regularizer from 0.15 to 0.075 and increased the scale divisor from 3.5 to 3.65. Only the seed string changed in the exported source.

## Protocol

A fixed shuffle assigns original IDs to folds. Each training partition contains its original images twice plus the existing three distortions of eligible IDs below 50,000. Every copy of a held-out digit is excluded by ID. The FTLC feature worker computes per-image features without fitting across images. Each fold gets its own floating-point fit and compression covariance.

FTLC's weights plugin compiles one decoder batch per generation. Six generations of eight unique candidates gave 240 fold evaluations. After the first generation, each child crosses two of the top six candidates and mutates one gene. The search and full refit took 38.3 seconds on prepared data, including 183 ms of decoder builds. The C++ optimizer uses Apple Accelerate.

After selection the control and challenger each get a fresh fit on all 60,000 originals and the same augmentation pool. The [verification script](verify.sh) checks the control source against the previous champion, runs the selected fold programs on their respective training holdouts, then compares the two full models on the public test set. Only the single full challenger is needed at inference. The public benchmark has been examined during earlier experiments.

## Reproduce

From the workspace root on Apple Silicon with Apple Clang, the project's FTLC bootstrap and work/mnist/mnist.npz, use a fresh directory.

    src="$PWD/outputs/TinyMNIST/folds"
    mkdir -p work/mnist/folds-run
    cd work/mnist/folds-run
    sh "$src/run.sh"

Each trial in the [log](run.log) reports generation, gene, five error counts, mean paired difference, standard deviation, penalized score and summed loss. See [compiled results](verification.log).
