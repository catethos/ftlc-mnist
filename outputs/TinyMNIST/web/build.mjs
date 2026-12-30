import {readFileSync as read, writeFileSync as write} from 'node:fs';
const root = '../../../work/mnist/';
const images = read(root+'x_test'), labels = read(root+'y_test');
const examples = Array.from({length:10}, (_,digit)=>{
  const i = labels.indexOf(digit);
  return images.subarray(784*i,784*(i+1)).toString('base64');
});
const html = read('template.html','utf8')
  .replace('@WASM@', read('classifier.wasm').toString('base64'))
  .replace('@SOURCE@', read('../stroke/classifier.c').toString('base64'))
  .replace('@ROTATION@', read('jointspin.wasm').toString('base64'))
  .replace('@ROTATION_SOURCE@', read('../jointspin/classifier.c').toString('base64'))
  .replace('@SAMPLES@', JSON.stringify(examples));
write('../../../docs/index.html', html);
