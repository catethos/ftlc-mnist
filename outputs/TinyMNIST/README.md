# Tiny MNIST

Start with the [992-byte classifier](stroke/classifier.c) and its [stroke detector search](stroke/). The [C++ training pipeline](cpp/) provides the shared image augmenter, model fitting, weight compression and verification tools. The [WebAssembly demo](web/) uses the same C23 source.

See the [project README](../../README.md) for build instructions and the [legacy branch](https://github.com/catethos/ftlc-mnist/tree/legacy/outputs/TinyMNIST) for the early experiments.
