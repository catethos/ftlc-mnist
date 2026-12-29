# A custom FTLC plugin for evolving pooling expressions

The [plugin](plugin.cpp) imports a file of prefix expression trees with `__import("gen.pool")`. It replaces marked subtrees, validates each expression, and emits a different C++ function body for each template index. The original FTLC CSV plugin still supplies the mesh and weight decoder settings. All learning is native C++, using the [shared trainer](../cpp/training.h). The [classifier](classifier.c) is standalone C23, with no plugin or external model at inference.

## Results

![Finalists evaluated by the plugin](pooling.png)

Here u and v are pixel offsets from one cell center in the deskewed, ink-adaptive grid. The positive part of x is written [x]+. Each pooling weight multiplies the oriented stroke response. The original applies independent triangular weights. Challenger 1 uses only the larger absolute offset, giving an entire square contour the same weight.

| Design | Weight | Validation errors | Validation cross-entropy sum | Rank score ↓ |
|---|---|---:|---:|---:|
| Original | [6 − abs(u)]+ × [7 − abs(v)]+ | 89 | 385.42 | 135.25 |
| Challenger 1 | [49 − max(u², v²)]+ | 106 | 342.05 | 147.05 |
| Challenger 2 | [6 − hypot(u, 0.7v)]+ | 97 | 427.54 | 148.30 |
| Challenger 3 | [36 − max(u², v²)]+ | 107 | 438.99 | 159.68 |

The original won on both validation errors and the combined criterion. Among challengers the existing rule of errors + 0.12 × summed validation cross-entropy selected challenger 1. Its lower loss outweighed nine extra mistakes versus challenger 2. Only that challenger was refitted on all 60,000 originals and evaluated on the public test set. It was in the initial population. The 32 later mutations did not beat it under the selection protocol. Challenger 3 was a radius mutation of challenger 1.

| Public MNIST test | Correct | C23 bytes |
|---|---:|---:|
| [Original](../cpp/classifier.c) | 9,910 / 10,000 | 999 |
| [Challenger 1](classifier.c) | 9,904 / 10,000 | 996 |

The challenger fixed 38 errors and introduced 44 versus the original. FTLC and Clang agreed on all 10,000 challenger predictions. The public test set has been examined in previous experiments. Both models use one 128-feature vector and one prediction, with two scans of the image and 384 seed bytes included in the source count. The driver and standard math library are external.

## How mutation works

A marked parent such as `p-7@huv:+auav` replaces the subtree starting at @ with the donor after the colon. This changes `max(0,7−hypot(u,v))` to `max(0,7−(abs(u)+abs(v)))`. The shared [parser](expression.h) allows a fixed operator alphabet and up to 40 nodes. The host previews the same expansion for deduplication and byte counting. The plugin performs the substitution again inside FTLC and checks the row count against the CSV batch. [Tests](test.sh) exercise both valid substitutions and an incomplete donor.

The [search](evolve.cpp) holds the original detector, cumulative ink warp, decoder and seed budget fixed. It explores spatial weights only. The first generation contains a control and seven challengers. Four more generations each add eight candidates through radius mutation, subtree crossover or replacement with a random fragment. Both axes must appear. The top five challengers so far supply parents. Search and refit use the [previous scoring protocol](../cpp/README.md) and the same split. The three leading challengers join the control for two training recipes and 16 compression fits per recipe. The validation control matched the original validation file byte for byte.

The [log](run.log) records recipes, expanded trees and expressions, then scores. The [finalists](finalists.pool) are in plot order. Search and refitting took 140.90 seconds, including 1.04 seconds of batch compilation. [Verification](verification.log) runs separately.

## Reproduce on Apple Silicon

Use the same inputs as the native pipeline. From the workspace root, run in an empty build directory.

```sh
src="$PWD/outputs/TinyMNIST/pool"
mkdir -p work/mnist/pool-run
cd work/mnist/pool-run
sh "$src/run.sh"
```

This builds local FTLC binaries, runs the plugin tests, prepares MNIST, evolves and refits, checks the control, produces pooling.svg and verifies the classifier. The final build directory also supports `./ftlc-pool --plugin-trace -DEVOLVE_POOL -O3 kernel.cpp -o inspect`. The included PNG was rasterized from pooling.svg using rsvg-convert.
