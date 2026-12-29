# Joint evolution of MNIST pooling and weight compression

The search changes the geometry and the seed decoder in the same candidate. FTLC compiles the C++ feature extractor. NumPy fits the linear readout and replaces each row with a printable three-character seed. The score is computed **after** that replacement. FTLC and Clang then compile the standalone C23 finalist.

## Result

[The 999-byte classifier](classifier.c) got 9,910 of 10,000 MNIST test images right (99.10%). FTLC and Clang agreed on every prediction. The previous regular-grid classifier got 9,904 right. The new model fixed 33 errors and introduced 27, a small difference on a previously examined benchmark. See [verification.log](verification.log).

The starting ink warp and decoder won the refit comparison with 9,911 correct on validation. That makes control.c and validation.c identical. None of the three evolved challengers outscored the refitted control. The selected vertical coordinate is half the centered height plus 5 minus 10 times the cumulative ink fraction. Each feature uses three base-256 characters, multiplier 1664525 and amplitude equal to the first character minus 31. The final fit selected regularization 0.15 and scale 3.5, beyond the previous 3.2 scale ceiling. This run does not isolate the causal effect of any one change.

SHA-256 of classifier.c is `bf6704a4795136388b7b63b8e610dc779401302a8d6e3b6287eb14f4ea975989`.

## What evolves

* Center the grid on the intensity centroid and remove a fraction of the slant. For vertical position use `linear * (y - centerY) + span * (0.5 - inkSeen / totalInk)`. Ink accumulates in reverse raster order. This stretches dense rows. The horizontal coordinate uses the original centered height for deskew.
* Mutate the slant correction, linear coefficient, density span, two pooling radii, orientation threshold and angle. The 4 × 4 cells retain eight orientation channels each.
* Combine three printable characters with an evolved radix. Repeated unsigned multiplication supplies ten signed weight values. One of the characters controls their amplitude. Evolve the radix, multiplier, amplitude character and offset, as well as the regularization and scale used to fit the seeds.
* Keep all 384 seed bytes by using ink alone for the warp. The source limit is 999 ASCII bytes including the header, macro, embedded model and final newline. The binary stdin driver is separate. The target uses 32-bit unsigned wraparound and the signed conversion behavior of the tested Apple Silicon compilers.

One inference uses two image scans (moments, then pooled gradients), one 128-element vector and one ten-class readout. There are no augmented views at inference. As in the earlier models, flat neighbor offsets assume blank MNIST borders.

## Selection

Five generations of eight unique candidates use the best five so far for crossover and mutation. The first 50,000 training digits and 50,000 warped copies fit the readout. The final 10,000 training digits supply validation errors and summed cross-entropy. Search minimizes errors + 0.3 × validation loss + 0.02 × training loss.

The starting design and three distinct leading designs each get 16 compression fits, selected by training loss. Each also gets a second training recipe with originals counted twice, three distortion sets, increased regularization and more fitting iterations. The finalist minimizes validation errors + 0.12 × validation loss. Refit on all 60,000 originals with the selected recipe and choose the final seeds by training loss. Public test scores have been inspected in earlier rounds of this project.

## Reproduction

From work/mnist with the existing raw MNIST files, warped file from evolved/augment.cpp, Python 3.12 and NumPy 1.26.4, run the following. Training overwrites the logs and generated models. To verify the saved artifacts alone, run the first and last commands.

```sh
src=../../outputs/TinyMNIST/coevolve
export OPENBLAS_NUM_THREADS=1
../native/ftlc -O3 "$src/features.cpp" -o cofeatures
sh "$src/augment.sh"
python3 "$src/search.py" > "$src/search.log"
python3 "$src/refit.py" > "$src/refit.log"
python3 "$src/verify.py" ../native/ftlc
```

Search log columns are generation, shear, linear, span, width, height, threshold, angle, radix, multiplier, amplitude index from the end, offset, regularization, scale, validation errors, validation loss, training loss and fitness. The refit log adds a flag for the extra training recipe before regularization and scale, then mean training loss and either validation errors and loss or final source bytes.
