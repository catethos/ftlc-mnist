# Progressive seed compression for MNIST

The [992-byte C23 classifier](classifier.c) scored **98.97%** on the public test set. The original scored **99.12%**. The challenger corrected 21 errors and introduced 36. Validation improved from 99.10% to 99.16%, but the public benchmark favored the original. The validation and test sets have been used in earlier experiments.

The control sources matched byte for byte. FTLC and Clang agreed on all 10,000 challenger test predictions. Only 90 of the 128 three-character seeds changed in the final source. The same single inference pass computes moments, extracts features and predicts once.

## Training

The [training program](train.cpp) starts from the same cross-entropy fit as the [stroke control](../stroke/classifier.c). FTLC's CSV and stroke plugins specialize the C++ worker that produces the 128 features and all 804,357 possible ten-weight vectors. Apple Clang and Accelerate handle fitting and matrix products.

1. Replace a block of feature rows with their nearest three-character seeds in the existing covariance-based compression order. Keep the original compensation for rounding errors.
2. Predict on the training data with the frozen rows decoded exactly and the remaining rows still in floating point.
3. Use the cross-entropy gradient to adjust the remaining rows. The [quantizer](../cpp/fit.h) supplies its conditional inverse covariance as the preconditioner. Rows and columns for frozen features are zero, so updates cannot move them.
4. Repeat until all 128 rows are frozen. Decode every seed again and require exact equality with the weights used for scoring.

Training used the first 50,000 digits twice plus three augmented copies. We ranked 27 schedules by mistakes on the last 10,000 training digits, breaking ties by cross-entropy. The grid crossed blocks of 8, 16 or 32 with scales 3.2, 3.5 or 3.8 and three paired settings for steps and learning rate. Regularization stayed at 0.15. Only the selected schedule and the control were refit with all 60,000 originals and the same augmented copies.

The selected schedule kept the control's scale of 3.5. It froze 16 rows at a time and took one step at rate 0.25 after each of the first seven blocks. With that block size and scale, two steps at 0.5 gave 98 validation errors and four at 1.0 gave 91, compared with 84 for the selected schedule and 90 for the control.

## Reproduce

On Apple Silicon with the project's FTLC bootstrap, Apple Clang, Accelerate and work/mnist/mnist.npz, run from the repository root in a fresh build directory.

    src="$PWD/outputs/TinyMNIST/qat"
    mkdir -p work/mnist/qat-run
    cd work/mnist/qat-run
    sh "$src/run.sh"

The [log](run.log) lists split, block size, steps, rate, scale, training errors and summed loss, followed where applicable by validation errors and summed loss. The 14.8 seconds include feature extraction, search and refitting with prepared data and a compiled worker. See [compiled verification](verification.log).
