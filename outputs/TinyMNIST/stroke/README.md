# Evolving the MNIST stroke detector

[The selected C23 classifier](classifier.c) is 992 bytes including 384 weight-seed bytes. It scored 9,912/10,000 on the public MNIST test set. FTLC and Clang agreed on every prediction. The [original 999-byte model](../cpp/classifier.c) got 9,910. The new fit fixed 41 errors and introduced 39. This small difference on a previously inspected test set does not establish better generalization. The control had one fewer validation error. The challenger also used more training augmentation, so this comparison does not isolate the effect of the threshold.

## What changed

For a deskewed gradient (x,y) and direction t, the selected detector computes

```c
fmax(0,x*cos(t)+y*sin(t)-.6*hypot(x,y))
```

A nonzero gradient contributes when the cosine of the angle between it and the channel direction exceeds the threshold. Changing 0.75 to 0.60 widens the acceptance half-angle from 41.4° to 53.1°. The winner keeps centered pixel differences and the adaptive grid. Reusing three temporary variables saves six bytes and the shorter threshold saves one. Inference uses a moments scan and a feature scan for a single prediction. No test-time augmentation is used.

![Responses before spatial pooling](stroke.png)

| Detector | Validation errors, standard fit | Extra augmentation |
|---|---:|---:|
| Centered, 0.75 (control) | 89 | 98 |
| Centered, 0.60 | 92 | 90 |
| Centered, 0.65 | 95 | 90 |
| Offset left, 0.75 | 111 | 98 |

The two 90-error fits had summed validation cross-entropies of 339.90 and 357.24. The lower value selected the 0.60 challenger for the public test. The control was kept separate to allow one new design to be tested. The final fit used the 60,000 originals counted twice, plus three 50,000-image training-only distortion sets. Test labels played no role in this run's training or selection.

## How the plugin works

[FTLC's custom provider](plugin.cpp) expands `__import("gen.stroke")` into a specialized detector for each genome. The [decoder](genes.h) is shared by the plugin and the C23 emitter. Seven positions choose horizontal and vertical differences, a threshold function and its coefficient, the response nonlinearity, spatial weighting and the pooled exponent. For example, `cch1pt4` uses centered differences, a Euclidean norm with coefficient 0.6, rectification, triangular pooling and exponent 0.4. The search also tried wider, one-sided and diagonal differences, ink weighting, square roots and alternative spatial weights. This is a bounded grammar of operations.

[The native search](evolve.cpp) uses one-point crossover and single-gene mutation. Five generations of eight distinct candidates use the five best parents so far, subject to a 999-byte ceiling. Finalists must differ in the first five genes. The [shared trainer](../cpp/training.h) fits and quantizes weights, then sweeps 16 compression settings per refit using training loss. Ranking here uses validation error count first and loss for ties. The final field of score records is the earlier trainer's composite diagnostic and is ignored. Read each detector record for its actual settings, since the shared CSV columns contain baseline defaults.

[Search log](run.log) · [Finalists](finalists.stroke) · [Compiled verification](verification.log)

Search and refitting took 120.79 seconds, including 0.61 seconds across six batch compilations. These timings exclude compiler bootstrap, data preparation and verification.

## Reproduce

From the workspace root on Apple Silicon, with the [native pipeline prerequisites](../cpp/README.md), use a fresh build directory.

```sh
src="$PWD/outputs/TinyMNIST/stroke"
mkdir -p work/mnist/stroke-run
cd work/mnist/stroke-run
sh "$src/run.sh"
cmp classifier.c "$src/classifier.c"
```

The [tests](test.sh) exercise known gradients, nonlinearities, pooling, invalid input and a comparison of the control worker's first 500 feature vectors and complete seed table. The final control source is checked against the archived validation model. The original C++ and pooling workflows remain separate.

To regenerate the figure for the archived four finalists in their recorded order, run from the build directory with rsvg-convert installed.

```sh
cmp gen.stroke "$src/finalists.stroke" &&
./ftlc-stroke -I. -O3 "$src/view.cpp" -o view &&
./view 'Original · 0.75' 'Threshold · 0.60' 'Threshold · 0.65' 'Offset · 0.75' < x_test > stroke.svg &&
rsvg-convert stroke.svg > stroke.png
```
