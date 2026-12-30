# FTLC Digit Lab · Two MNIST classifiers under 1 KB

**[Draw a digit in your browser](https://catethos.github.io/ftlc-mnist/)** · [Read the C23 classifier](outputs/TinyMNIST/stroke/classifier.c) · [Explore the compiler plugin](outputs/TinyMNIST/stroke/plugin.cpp)

The demo opens with the [975-byte quarter-turn classifier](outputs/TinyMNIST/jointspin/classifier.c). It scored **96.41%** on MNIST. Its predictions stayed unchanged across [60,000 rotations](outputs/TinyMNIST/jointspin/results.csv) at 90°, 180° and 270° around both (13.5, 13.5) and (14, 14). Other angles can change the result. Switch to Upright to try the same drawing and transformations with the original model.

The original 992-byte upright classifier recognized **9,912 of 10,000 MNIST test digits** in a single inference pass. Its 992 bytes of C23 source include the learned weights encoded as 384 printable characters. The [WebAssembly build](outputs/TinyMNIST/web/) is 23,315 bytes including math routines. It matched every native FTLC prediction.

The demo runs locally. Download [docs/index.html](docs/index.html) and open it in a browser, or use the live link above. Freehand drawings may differ from the MNIST test distribution.

## How a string becomes C++

The [C++ search](outputs/TinyMNIST/stroke/evolve.cpp) writes eight seven-character recipes to a file called `gen.stroke`. Inside the [feature kernel](outputs/TinyMNIST/cpp/kernel.cpp) two lines connect the search to the compiler.

```cpp
constexpr Candidate batch[]=__load("gen.csv");
__import("gen.stroke");
```

FTLC's CSV plugin loads the geometry. Our stroke plugin checks each recipe and emits a specialized C++ detector per line. For example, changing the first character from `c` to `w` changes the distance between sampled pixels.

```cpp
// cch4pt4
x = p[i+1] - p[i-1];
// wch4pt4
x = p[i+2] - p[i-2];
```

The [recorded run](outputs/TinyMNIST/stroke/run.log) compiled the first eight detectors in 125 ms. Fitting weights, measuring validation errors and breeding new programs took most of the time. Five generations and finalist refits took about 121 seconds on Apple Silicon.

The selected detector, `cch1pt4`, measures how strongly a gradient points in a given direction.

```c
fmax(0, x*cos(t) + y*sin(t) - .6*hypot(x,y))
```

![Stroke responses across four detectors](outputs/TinyMNIST/stroke/stroke.png)

See the [stroke experiment](outputs/TinyMNIST/stroke/) for the selection details and limitations. The public test set was examined across multiple experiments. This is an exploratory benchmark.

## Reproduce the browser build

Use Zig 0.16 and Node.js 26. From the repository root, prepare the official MNIST test arrays from the checksum-verified archive.

```sh
mkdir -p work/mnist
curl -fL https://storage.googleapis.com/tensorflow/tf-keras-datasets/mnist.npz -o work/mnist/mnist.npz
echo '731c5ac602752760c8e48fbffcf8c3b850d9dc2a2aedcf2cc48468fc17b673d1  work/mnist/mnist.npz' | shasum -a 256 -c -
for name in x_test y_test; do
  unzip -p work/mnist/mnist.npz "$name.npy" | tail -c +81 > "work/mnist/$name"
done
(cd outputs/TinyMNIST/web && sh build.sh && node verify.mjs)
```

Zig's Clang frontend compiles the C23 source. The verification script compares both models against their native predictions on all 10,000 images. The build embeds both modules, their source and ten examples into the single Pages file.

## Reproduce the native search

Use Apple Silicon macOS with the command line tools, the MNIST archive above and [FTLC 0.5.0](https://github.com/rysana-os/ftlc/tree/0.5.0). The original run used a local Apple Silicon build based on that version. The training scripts use Apple Accelerate. Keep the compiler checkout and generated files outside version control.

```sh
git clone --depth 1 --branch 0.5.0 https://github.com/rysana-os/ftlc.git ftlc
mkdir -p work/native work/mnist/stroke-run
curl -fL https://rysana.com/ftlc/releases/0.5.0/ftlc-a64-macos -o work/native/ftlc
echo 'e9f4ce732ed25728ddc982ae62c416ad8f8ccaaf246ae461905e367ccf53d535  work/native/ftlc' | shasum -a 256 -c - && chmod +x work/native/ftlc
src="$PWD/outputs/TinyMNIST/stroke"
(cd work/mnist/stroke-run && sh "$src/run.sh" && cmp classifier.c "$src/classifier.c")
```

## Native experiments

The [training pipeline](outputs/TinyMNIST/cpp/) uses C++ and FTLC plugins for augmentation, program evolution, weight fitting and compression. [Miles Cranmer’s example](https://x.com/MilesCranmer/status/2137236204248764563) inspired the project. The [legacy branch](https://github.com/catethos/ftlc-mnist/tree/legacy) preserves the original reproduction and earlier experiments.

- [Adaptive pooling](outputs/TinyMNIST/pool/) and [stroke detection](outputs/TinyMNIST/stroke/)
- [Weight decoders](outputs/TinyMNIST/weights/), [training objectives](outputs/TinyMNIST/objective/) and [compression-aware fitting](outputs/TinyMNIST/qat/)
- [Five-fold selection](outputs/TinyMNIST/folds/), [nonlinear interactions](outputs/TinyMNIST/pairs/) and [joint evolution](outputs/TinyMNIST/joint-pairs/)
