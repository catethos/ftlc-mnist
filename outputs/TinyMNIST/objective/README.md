# Evolving a training loss for 992-byte MNIST

The [challenger](classifier.c) scored **99.00%** on the public test set, below the 99.12% control. It corrected 23 errors and introduced 35. Validation rose from 99.10% to 99.14%. Keep the control. The public test set has been inspected in earlier experiments.

Both control sources reproduced byte for byte. FTLC and Clang agreed on all 10,000 challenger test predictions. The search and refits took 89.3 seconds, including 391 ms for the five FTLC objective builds, excluding setup and verification.

## Experiment

Hold the [stroke classifier](../stroke/classifier.c), augmentation, optimizer, decoder and source budget fixed. Only the 384 seed characters may change in the exported C23. Each prediction uses a moments scan and a feature scan followed by one classification, with no test-time augmentation.

For true-class probability p, the [FTLC worker](loss.cpp) generates 65,537 samples of a function w per candidate. The trainer uses the entry at floor(65536 p) to multiply each example's usual softmax cross-entropy gradient. This corresponds to the loss integral from p to 1 of w(t)/t dt, using the piecewise constant table for w. Simply multiplying the loss by w(p) and differentiating through w would give a different gradient.

    w(p) = (1 + a p + 4 b p (1-p)) (1 - c (1-p)^k)
    selected 1053 → (1 - 0.2 p) (1 - 0.9 (1-p)^64)

At p near zero the gradient retains about 10% of its usual magnitude. At p = 0.1 it retains about 98%, and at p = 0.9 about 82%.

The [C++ search](evolve.cpp) used FTLC's CSV plugin to specialize five batches of six objectives. The first six included the constant-one control. Subsequent batches crossed and mutated the best five so far. Each fit used 130 iterations on the first 50,000 training digits twice plus three augmented copies. Ranking used errors on the last 10,000 training digits with validation cross-entropy breaking ties. The final column of the shared trainer's validation logs is a legacy composite score unused here.

The four best challengers each tried 16 compression settings selected by training cross-entropy. A fifth-generation mutation (1051) led at fixed compression with 84 errors but fell to 93 after that sweep. Two finalists tied at 86. The initial candidate 1053 won on validation loss. Only this challenger and the control were retrained with all 60,000 originals plus the same augmentations.

## Validation ablation

| Gradient multiplier | Errors at fixed compression |
|---|---:|
| Cross-entropy control | 90 |
| 1 − 0.2p | 94 |
| 1 − 0.9(1−p)⁶⁴ | 91 |
| Both factors | 86 |

## Reproduction

From the repository root on Apple Silicon with Clang, Accelerate, the project's FTLC bootstrap and work/mnist/mnist.npz, use a fresh directory.

    src="$PWD/outputs/TinyMNIST/objective"
    mkdir -p work/mnist/objective-run
    cd work/mnist/objective-run
    sh "$src/run.sh"
    ./evolve --ablate > ablation.log

[Search log](run.log) · [Validation ablation](ablation.log) · [Verification](verification.log)
