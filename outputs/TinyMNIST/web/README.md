# FTLC Digit lab

Open docs/index.html from the repository root directly or serve that one file on a static host. It embeds the module, the original source, and ten MNIST examples. No installation, backend, network requests, or model downloads are required. For an existing page, copy index.html as digit-lab.html and embed it.

```html
<iframe title="FTLC digit lab" src="digit-lab.html"
        style="border:0;width:100%;height:1150px"></iframe>
```

## Standalone WebAssembly

The module exports memory, a pixels address, the classifier f and a reactor initializer. For a separately hosted classifier.wasm use the following JavaScript. Pass exactly 784 row-major grayscale bytes with bright ink on a black background.

```js
const response = await fetch('./classifier.wasm');
const {instance} = await WebAssembly.instantiate(await response.arrayBuffer());
const {memory, pixels, f, _initialize} = instance.exports;
_initialize();
const input = new Uint8Array(memory.buffer, pixels.value, 784);
function classify(bytes) {
  if (bytes.length !== 784) throw new RangeError('Expected 28 × 28 pixels');
  input.set(bytes);
  return f(pixels.value);
}
```

The page fits a hand-drawn digit into 20 × 20 pixels and centers its mass on the 28 × 28 input. Dataset samples go in unchanged. The 99.12% result describes the official test images. Freehand drawings can differ from that distribution.

## Build and verify in the FTLC workspace

From this folder run `sh build.sh` with Zig 0.16 and Node installed, then `node verify.mjs`. The scripts use the prepared x_test and y_test arrays under work/mnist and the archived ftlc.pred in this folder. The classifier is included unchanged from ../stroke/classifier.c. FTLC was used for evolution and the reference predictions. Zig's Clang frontend and math library produce the standalone Wasm module.
