# Evolving the MNIST weight decoder

The 995-byte C23 challenger won on validation and missed two more public test digits than the existing single-pass stroke model. Keep the 992-byte model as the reference.

| Decoder | Bytes | Validation / 10,000 | Public test / 10,000 |
|---|---:|---:|---:|
| [Stroke control](../stroke/classifier.c) | 992 | 9,910 | 9,912 |
| [Evolved](classifier.c) | 995 | 9,918 | 9,910 |

The challenger corrected 27 control mistakes and introduced 29. Both compilers agreed on every challenger test prediction. The public test set has been used in earlier experiments, so this is a comparison on a familiar benchmark.

## What evolved

Each of 128 features gets three printable characters a, b, c. The winning decoder (20101) turns their ASCII values into ten weights, one per digit, in order.

    r = (131*a + b)*131 + c
    repeat ten times
        r = (1664525*r + 1) mod 2^32
        weight = signed32(r) * (a - 24)

The original used radix 256, no increment and offset 31. The [FTLC plugin](plugin.cpp) specializes a batch of decoders from gen.weights using the same [expressions](decoder.h) as the emitted C. The search checked every one of the control's 804,357 normalized seed vectors against the original worker. The emitted validation control also matched byte for byte.

The [C++ search](evolve.cpp) held stroke features and fitted weights fixed across candidates. It evaluated eight generations of eight distinct decoders, breeding from the best six so far. Fitness used errors on the last 10,000 training digits, breaking ties by loss. The control and four best challengers each tried 16 compression settings selected by training loss. Validation chose the challenger before refitting on all 60,000 training digits. The search and refit took 27.3 seconds here, including 0.23 seconds for nine FTLC batch builds, excluding setup and verification.

## Which edits helped?

Validation errors with regularization 0.15 and scale 3.5, holding the remaining genes fixed. Each cell refits the compressed seeds.

| Radix | Increment | Offset 31 | Offset 24 |
|---|---:|---:|---:|
| 256 | 0 | 90 | 85 |
| 131 | 0 | 100 | 89 |
| 256 | 1 | 97 | 99 |
| 131 | 1 | 95 | 82 |

Only the offset helped in isolation. At radix 131 and offset 24, adding one reduced errors from 89 to 82. At radix 256 with that same offset, it increased errors from 85 to 99.

## Reproduce

From the repository root on macOS with Apple Clang, Accelerate and the existing work/mnist/mnist.npz dataset, use a fresh working directory. The optional last command rebuilds the worker and replaces the local gen.weights manifest.

    src="$PWD/outputs/TinyMNIST/weights"
    mkdir -p work/mnist/weights-run
    cd work/mnist/weights-run
    sh "$src/run.sh"
    ./evolve --ablate > ablation.log

See [search](run.log), [verification](verification.log) and [ablation](ablation.log) logs.
