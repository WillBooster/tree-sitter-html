import { Language, Parser } from '@willbooster/web-tree-sitter';
import { afterAll, expect, test } from 'vitest';

import { testWasmBuild } from '../helpers/wasmBuild.js';

await Parser.init();
const parser = new Parser().setLanguage(await Language.load(testWasmBuild('html_tokens')));
afterAll(() => parser.delete());

test('tag mentions leave subsequent markup and character references visible', () => {
  expect(tokens('<script> &amp; <textarea> <B>free</b></p><br/>')).toEqual([
    ['start_tag', '<script>', 'script'],
    ['text', ' '],
    ['entity', '&amp;'],
    ['text', ' '],
    ['start_tag', '<textarea>', 'textarea'],
    ['text', ' '],
    ['start_tag', '<B>', 'B'],
    ['text', 'free'],
    ['end_tag', '</b>', 'b'],
    ['end_tag', '</p>', 'p'],
    ['start_tag', '<br/>', 'br'],
  ]);
});

test('keeps quoted markup and attribute references inside both kinds of tag', () => {
  const open = '<a href=x=y title = "1 > 0 &amp; <u>">';
  const close = "</a data='>'>";
  expect(tokens(`${open}&#65; &ampnbsp;${close}`)).toEqual([
    ['start_tag', open, 'a'],
    ['entity', '&#65;'],
    ['text', ' '],
    ['entity', '&amp'],
    ['text', 'nbsp;'],
    ['end_tag', close, 'a'],
  ]);
});

test('leaves failed character reference lookahead for the next token', () => {
  expect(tokens('&unknown&#x&amp;')).toEqual([
    ['text', '&'],
    ['text', 'unknown'],
    ['text', '&'],
    ['text', '#x'],
    ['entity', '&amp;'],
  ]);
});

test('distinguishes comparisons and trailing delimiters from ignored markup', () => {
  expect(tokens('1 < 2<!-- a > b --><!doctype html><?x?></>3</')).toEqual([
    ['text', '1 '],
    ['text', '<'],
    ['text', ' 2'],
    ['comment', '<!-- a > b -->'],
    ['comment', '<!doctype html>'],
    ['comment', '<?x?>'],
    ['comment', '</>'],
    ['text', '3'],
    ['text', '</'],
  ]);
});

test.each(['<p', '</p ', '<p title="abc > &amp;'])('isolates an unfinished tag %j at EOF', (source) => {
  expect(tokens(source)).toEqual([['incomplete_tag', source, 'p']]);
});

test('repeated script mentions stay at the top level', () => {
  const tree = parser.parse('<script>'.repeat(10_000) + 'end')!;
  try {
    expect(tree.rootNode.namedChildCount).toBe(10_001);
    expect(tree.rootNode.lastNamedChild?.text).toBe('end');
  } finally {
    tree.delete();
  }
});

function tokens(source: string): string[][] {
  const tree = parser.parse(source)!;
  try {
    expect(tree.rootNode.hasError).toBe(false);
    return tree.rootNode.namedChildren.map((node) => {
      const name = node.firstNamedChild;
      return name ? [node.type, node.text, name.text] : [node.type, node.text];
    });
  } finally {
    tree.delete();
  }
}
