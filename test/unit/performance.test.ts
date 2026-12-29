import { Language, Parser } from '@willbooster/web-tree-sitter';
import { expect, test } from 'vitest';

import { testWasmBuild } from '../helpers/wasmBuild.js';

// Ten times the input should cost about ten times as much. Allow noise up to roughly n^1.25.
const MaxTimeRatio = 18;
const Samples = 5;

await Parser.init();
const parser = new Parser().setLanguage(await Language.load(testWasmBuild('html')));

test('recovers from an error on each line in linear time', { timeout: 60_000 }, () => {
  expectLinearParseTime('<p a=\n'.repeat(2000), '<p a=\n'.repeat(20_000), true);
});

test('reads repeated unfinished tags in linear time', { timeout: 60_000 }, () => {
  for (const [prefix, tag] of [
    ['<div>', '<a =<title>'],
    ['<div>', '<a =<style>'],
    ['<div>', '<a></<b</div>'],
    ['<svg>', '<style '],
    ['<svg>', '<style a="'],
  ] as const) {
    const source = (count: number): string => prefix + tag.repeat(count);
    expectLinearParseTime(source(2000), source(20_000), !tag.endsWith('>'));
  }
});

test('reads end tags without a terminator in linear time', { timeout: 60_000 }, () => {
  expectLinearParseTime('</p'.repeat(2000), '</p'.repeat(20_000), false);
});

test('scans comments without an end in linear time', { timeout: 60_000 }, () => {
  for (const markup of ['<!--', '<a><!--', '</p<!--']) {
    expectLinearParseTime(markup.repeat(2000), markup.repeat(20_000), false);
  }
});

test('looks up unmatched end tags below repeated and alternating opens in linear time', { timeout: 60_000 }, () => {
  for (const open of ['<xyz>', '<section><x-a>']) {
    const source = (count: number): string => `${open.repeat(count)}x${'</abc>'.repeat(count)}`;
    expectLinearParseTime(source(2000), source(20_000), false);
  }
});

test('drains implicit descendants before a long ancestor close in linear time', { timeout: 60_000 }, () => {
  for (const count of [1000, 10_000]) {
    const tree = parser.parse(longAncestorClose(count))!;
    try {
      expect(tree.rootNode.namedChildren.map((node) => node.type)).toEqual(['element', 'element']);
      expect(tree.rootNode.firstNamedChild?.lastNamedChild?.text).toBe(`</x-${'a'.repeat(count)}>`);
      expect(tree.rootNode.lastNamedChild?.text).toBe('<p>after</p>');
      expect(tree.rootNode.descendantsOfType('start_tag')).toHaveLength(count + 2);
    } finally {
      tree.delete();
    }
  }
  expectLinearParseTime(longAncestorClose(1000), longAncestorClose(10_000), false);
});

test('parses deeply nested repeated and alternating tags in linear time', { timeout: 60_000 }, () => {
  for (const pair of [
    ['<xyz>', '</xyz>'],
    ['<section><x-a>', '</x-a></section>'],
  ]) {
    const nest = (depth: number): string => `${pair[0]!.repeat(depth)}x${pair[1]!.repeat(depth)}`;
    expectLinearParseTime(nest(1000), nest(10_000), false);
  }
});

test.each([' ', '/', ' a=x '])('reads malformed long tag names in linear input work at %j', (suffix) => {
  const reads = [250, 1000].map((count) => {
    const source = `<div>x${'<a'.repeat(count)}${suffix}</div><p>after</p>`;
    let characters = 0;
    const tree = parser.parse((index) => {
      const chunk = source.slice(index, index + 64);
      characters += chunk.length;
      return chunk;
    })!;
    try {
      expect(tree.rootNode.endIndex).toBe(source.length);
    } finally {
      tree.delete();
    }
    return characters;
  });
  expect(reads[1]! / reads[0]!).toBeLessThan(6);
});

function longAncestorClose(count: number): string {
  const name = `x-${'a'.repeat(count)}`;
  return `<${name}>${'<section>'.repeat(count)}x</${name}><p>after</p>`;
}

function expectLinearParseTime(small: string, large: string, hasError: boolean): void {
  parseCpuTime(large, hasError);
  parseCpuTime(large, hasError);
  // Interleave the sizes so a change in runner speed can affect both minima. A faster small
  // sample can expose a regression, but another large sample can only improve a passing ratio.
  let smallFastest = Infinity;
  let largeFastest = Infinity;
  for (let run = 0; run < Samples; run++) {
    smallFastest = Math.min(smallFastest, parseCpuTime(small, hasError));
    if (largeFastest / smallFastest >= MaxTimeRatio) {
      largeFastest = Math.min(largeFastest, parseCpuTime(large, hasError));
    }
  }
  expect(largeFastest / smallFastest).toBeLessThan(MaxTimeRatio);
}

function parseCpuTime(source: string, expectedError: boolean): number {
  // Thread CPU time excludes other tests and background Wasm compilation. Linux accounting can be
  // too coarse for a single short parse, so average at least 20 ms to avoid a quantized minimum.
  let errorsMatch = true;
  const start = process.threadCpuUsage();
  let completed = 0;
  for (let count = 1; ; count *= 2) {
    for (; completed < count; completed++) {
      const tree = parser.parse(source);
      if (!tree) throw new Error('The parser returned no tree');
      errorsMatch = tree.rootNode.hasError === expectedError && errorsMatch;
      tree.delete();
    }
    const { system, user } = process.threadCpuUsage(start);
    if (system + user >= 20_000) {
      expect(errorsMatch).toBe(true);
      return (system + user) / count;
    }
  }
}
