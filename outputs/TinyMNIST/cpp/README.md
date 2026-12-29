# Evolving a 999-byte MNIST classifier with C++ and FTLC

The [saved classifier](classifier.c) got 9,910 of 10,000 MNIST test images correct. FTLC and Clang agreed on all predictions. The final C23 file and the [validation model](validation.c) each match the corresponding files in ../coevolve byte for byte. The training code never reads those models or the old search log.

## Run

From the FTLC workspace root on Apple Silicon, use a fresh build directory. The script writes intermediate files, executables and results into the current directory.

```sh
src="$PWD/outputs/TinyMNIST/cpp"
mkdir -p work/mnist/cpp-run
cd work/mnist/cpp-run
sh "$src/run.sh"
cmp classifier.c "$src/classifier.c"
```

The inputs are the workspace's FTLC source tree, work/native/ftlc, work/mnist/mnist.npz, and the macOS command line tools. [prepare.sh](prepare.sh) verifies the exact archive checksum before using unzip and tail to remove its four fixed 80-byte NPY headers. The existing [C++ augmenter](../evolved/augment.cpp) accepts an optional seed, defaulting to 789. The three sets of training distortions use seeds 789, 790 and 791. The extracted arrays and augmented images were compared byte for byte with the original inputs.

[run.sh](run.sh) handles building, preparing files and running the programs. All search and learning code is C++. Python and NumPy are unnecessary. Apple Clang builds the host because it links Accelerate for BLAS, LAPACK and vector math. FTLC builds the augmenter, generated candidate batches, prediction driver and score checker. The final 999 bytes include the 384-byte seed string, header and whitespace. The driver is separate. Inference uses C23 and standard math, with a moments scan followed by a gradient scan, one feature vector and one decision.

## Where the plugin fits

[build.sh](build.sh) builds a local FTLC 0.5.0 with its CSV plugin, leaving the installed compiler unchanged. [search.cpp](search.cpp) writes eight genomes to gen.csv per generation and invokes the compiler once for that batch. The [kernel](kernel.cpp) uses

```cpp
constexpr Candidate batch[]=__load("gen.csv");
```

Each row instantiates a separate C++ template for the mesh, orientation response and seed decoder. The compiler checks field types at the CSV location. For example, replacing a multiplier with text produced an error at gen.csv line 2, column 30. No CSV parser ships with the worker. The last build uses the [four finalists](finalists.csv). Their last two columns record the search parameters before refitting.

The worker streams normalized features and all 804,357 printable seed vectors to the trainer. It only sees training digits. To inspect the plugin expansion from the build directory, run `./ftlc-csv --plugin-trace -O3 -I. kernel.cpp -o inspect`.

## Training and verification

[fit.h](fit.h) fits the ten class scores with accelerated softmax gradient descent. It applies the regularized inverse covariance directly to the gradient, algebraically combining the old whitening matrices. Quantization selects one three-character seed per feature and adjusts the remaining targets to compensate for each selection. It uses a weighted covariance that emphasizes close decisions.

Five generations of eight candidates use crossover and mutations of geometry and compression. The best five so far supply parents. The first 50,000 originals plus warped copies fit the weights and the other 10,000 training digits supply validation. Search rank is errors + 0.3 × validation loss + 0.02 × training loss. The C++ random generator and floating-point order differ from the Python experiment, so intermediate candidates and scores can differ.

Four finalists each try two augmentation recipes and 16 regularization/scale pairs per recipe. Training loss selects each compressed model, then validation errors + 0.12 × validation loss selects the design and training recipe. The starting geometry and decoder won with 89 validation errors. The last fit uses all 60,000 originals and 50,000 training distortions, with final regularization 0.15 and scale 3.5. [verify.sh](verify.sh) compiles and evaluates the saved C models. Earlier experiments have already examined this public test set.

[Run log](run.log) rows record stage, zero-based candidate within batch, extra augmentation flag, the 13 CSV fields, bytes and summed training loss. Search and refit rows also give validation errors, summed validation loss and rank. [Verification log](verification.log) records compiled predictions.

## Timing on this machine

The recorded search and refits took 113.89 seconds. Six FTLC batch builds accounted for 0.68 seconds of that total. Initial compiler bootstrap, image preparation and final verification are separate.

For the first finalist on 110,000 images, the compiled and runtime-parameter versions produced identical feature and seed buffers. Seven interleaved warm runs gave medians of 0.83 s for specialization and 0.79 s for runtime parameters, with overlapping ranges. This comparison excludes compilation. There is no demonstrated throughput improvement from specializing these numeric constants. The practical benefits are typed input, early errors and the ability to compile different code for each candidate.
