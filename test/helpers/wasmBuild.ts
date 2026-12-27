import fs from 'node:fs';
import path from 'node:path';

import { expect, test } from 'vitest';

import { grammars } from '../../tree-sitter.json';

const root = path.join(import.meta.dirname, '../..');

export function testWasmBuild(name: string): string {
  const wasm = path.join(root, `tree-sitter-${name}.wasm`);
  test(`uses a Wasm build from the current ${name} sources`, () => {
    const grammar = grammars.find((entry) => entry.name === name)!;
    const src = path.join(grammar.path, 'src');
    const sources = new Set([
      'tree-sitter.json',
      path.join(grammar.path, 'grammar.js'),
      ...grammar['external-files'],
      ...fs
        .readdirSync(path.join(root, src), { recursive: true, encoding: 'utf8' })
        .filter((file) => /\.[ch]$/.test(file))
        .map((file) => path.join(src, file)),
    ]);
    const builtAt = fs.statSync(wasm).mtimeMs;
    for (const file of sources) {
      expect(
        fs.statSync(path.join(root, file)).mtimeMs,
        `${file} changed after the Wasm build. Run bun run build/ci`
      ).toBeLessThanOrEqual(builtAt);
    }
  });
  return wasm;
}
