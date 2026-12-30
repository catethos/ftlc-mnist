import { readFileSync as read } from 'node:fs';
import assert from 'node:assert/strict';
const data = '../../../work/mnist/';
async function verify(name, Input, expected, reference) {
  const bytes = read(name+'.wasm');
  const {instance} = await WebAssembly.instantiate(bytes);
  const {memory, pixels, f, _initialize} = instance.exports;
  _initialize();
  const input = new Input(memory.buffer, pixels.value, 784);
  const images = read(data+'x_test'), labels = read(data+'y_test');
  const ref = read(reference);
  assert.equal(images.length, 7840000);
  assert.equal(labels.length, 10000);
  assert.equal(ref.length, labels.length);
  const start = performance.now();
  let hits = 0, changed = 0;
  for (let i=0; i<labels.length; i++) {
    input.set(images.subarray(i*784,(i+1)*784));
    const result = f(pixels.value);
    hits += result === labels[i];
    changed += result !== ref[i];
  }
  console.log(name,bytes.length,'WASM bytes,',hits,'/ 10000 correct,',changed,'predictions differ from FTLC');
  console.log(((performance.now()-start)/10000).toFixed(3),'ms per digit in Node',process.version);
  assert.equal(hits,expected);
  assert.equal(changed,0);
}
await verify('classifier', Uint8Array, 9912, 'ftlc.pred');
await verify('jointspin', Int32Array, 9641, 'jointspin.pred');
