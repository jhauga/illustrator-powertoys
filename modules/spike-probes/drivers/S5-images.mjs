#!/usr/bin/env node
// Spike S5: images for the fixture documents. A 4096 x 4096 noise PNG (about
// 50 MB, and noise does not compress, so a document embedding it is about
// that big) and three small PNGs to link.
//
//   node modules/spike-probes/drivers/S5-images.mjs [--out <folder>]

import { randomBytes } from 'node:crypto';
import { mkdirSync, writeFileSync, existsSync } from 'node:fs';
import { dirname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { crc32, deflateSync } from 'node:zlib';

function chunk(type, data) {
  const head = Buffer.alloc(8);
  head.writeUInt32BE(data.length, 0);
  head.write(type, 4, 'ascii');
  const crc = Buffer.alloc(4);
  crc.writeUInt32BE(crc32(Buffer.concat([head.subarray(4), data])) >>> 0, 0);
  return Buffer.concat([head, data, crc]);
}

// An 8-bit RGB PNG; pixel(x, y) gives [r, g, b], or rows come from fill.
export function png(width, height, fill) {
  const stride = width * 3 + 1;
  const raw = Buffer.alloc(stride * height);
  fill(raw, width, height, stride);
  const ihdr = Buffer.alloc(13);
  ihdr.writeUInt32BE(width, 0);
  ihdr.writeUInt32BE(height, 4);
  ihdr[8] = 8; // bit depth
  ihdr[9] = 2; // RGB
  return Buffer.concat([
    Buffer.from([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]),
    chunk('IHDR', ihdr),
    chunk('IDAT', deflateSync(raw, { level: 1 })),
    chunk('IEND', Buffer.alloc(0)),
  ]);
}

function noise(raw, width, height, stride) {
  const bytes = randomBytes(width * 3 * height);
  for (let y = 0; y < height; y++) {
    raw[y * stride] = 0; // filter: none
    bytes.copy(raw, y * stride + 1, y * width * 3, (y + 1) * width * 3);
  }
}

function gradient(hue) {
  return (raw, width, height, stride) => {
    for (let y = 0; y < height; y++) {
      raw[y * stride] = 0;
      for (let x = 0; x < width; x++) {
        const o = y * stride + 1 + x * 3;
        raw[o] = (x * 255) / width;
        raw[o + 1] = (y * 255) / height;
        raw[o + 2] = hue;
      }
    }
  };
}

const here = dirname(fileURLToPath(import.meta.url));
let out = resolve(here, '../../../build/spikes/fixtures');
for (let i = 2; i < process.argv.length; i++) if (process.argv[i] === '--out') out = resolve(process.argv[++i]);
mkdirSync(out, { recursive: true });
const big = join(out, 'noise-4096.png');
if (!existsSync(big)) writeFileSync(big, png(4096, 4096, noise));
for (const [name, hue] of [['link-a.png', 40], ['link-b.png', 140], ['link-c.png', 220]]) {
  writeFileSync(join(out, name), png(256, 256, gradient(hue)));
}
console.log(`Wrote the S5 images to ${out}`);
