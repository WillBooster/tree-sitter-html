import path from 'node:path';

import { Language, Parser } from '@willbooster/web-tree-sitter';
import { expect, test } from 'vitest';

await Parser.init();
const language = await Language.load(path.join(import.meta.dirname, '../../tree-sitter-html.wasm'));

test('retains sibling ownership after closing tags with ignored attributes', () => {
  const parser = new Parser().setLanguage(language);
  try {
    for (const close of [
      '</div/ >',
      '</div/foo>',
      '</div/ q>',
      '</div/  \t>',
      '</div / >',
      '</div /foo>',
      '</div foo>',
      '</div class="a">',
      '</div class="<value>">',
    ]) {
      const source = `<section><div>x${close}<p>after</p></section>`;
      const tree = parser.parse(source)!;
      try {
        expect(tree.rootNode.hasError, source).toBe(true);
        const section = tree.rootNode.descendantsOfType('element').find((node) => node.text === source)!;
        const siblings = section.namedChildren.filter((node) => node.type === 'element');
        expect(siblings, source).toHaveLength(2);
        expect(siblings[0]?.text.startsWith('<div>x'), source).toBe(true);
        expect(
          siblings[0]?.namedChildren
            .find((node) => node.type === 'end_tag')
            ?.descendantsOfType('tag_name')
            .map((node) => node.text),
          source
        ).toEqual(['div']);
        expect(siblings[1]?.text, source).toBe('<p>after</p>');
      } finally {
        tree.delete();
      }
    }
  } finally {
    parser.delete();
  }
});

test('keeps less-than signs inside an opening tag name instead of inventing paragraph openers', () => {
  const parser = new Parser().setLanguage(language);
  try {
    for (const close of ['divq', 'divp']) {
      const source = `<div>x</${close}><p<p>after</p></div>`;
      const tree = parser.parse(source)!;
      try {
        const outer = tree.rootNode.firstNamedChild!;
        expect(outer.endIndex, source).toBe(source.length);
        expect(outer.namedChildren.find((node) => node.type === 'end_tag')?.text, source).toBe('</div>');
        expect(
          outer.descendantsOfType('tag_name').map((node) => node.text),
          source
        ).toContain('p<p');
        expect(
          outer.descendantsOfType('start_tag').some((node) => node.text === '<p>'),
          source
        ).toBe(false);
      } finally {
        tree.delete();
      }
    }
  } finally {
    parser.delete();
  }
});

test('retains elements and real closes when malformed attribute content contains a less-than sign', () => {
  const parser = new Parser().setLanguage(language);
  try {
    for (const [tag, attributes] of [
      ['a', ' href=/q?a<b'],
      ['div', ' a=x<b'],
      ['p', ' a<b'],
      ['a', ' href=/q?a<b&amp;c'],
      ['div', ' a=x<<b'],
      ['div', ' a=<b'],
      ['div', ' a= <b'],
      ['div', ' a="x"<b'],
      ['div', " a='x'<b"],
      ['div', ' a=""<b'],
      ['div', '/a<b'],
    ]) {
      const content = `<${tag}${attributes}>body</${tag}>`;
      const source = `<section>${content}<p>after</p></section>`;
      const tree = parser.parse(source)!;
      try {
        expect(tree.rootNode.hasError, source).toBe(true);
        const section = tree.rootNode.firstNamedChild!;
        const children = section.namedChildren.filter((node) => node.type === 'element');
        expect(
          children.map((node) => node.text),
          source
        ).toEqual([content, '<p>after</p>']);
        expect(children[0]?.namedChildren.find((node) => node.type === 'end_tag')?.text, source).toBe(`</${tag}>`);
        expect(section.namedChildren.find((node) => node.type === 'end_tag')?.text, source).toBe('</section>');
        expect([children[1]?.startIndex, children[1]?.endIndex], source).toEqual([
          source.indexOf('<p>after'),
          source.indexOf('</section>'),
        ]);
      } finally {
        tree.delete();
      }
    }
  } finally {
    parser.delete();
  }
});
