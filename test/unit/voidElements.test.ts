import path from 'node:path';

import { Language, Parser } from '@willbooster/web-tree-sitter';
import { expect, test } from 'vitest';

await Parser.init();
const language = await Language.load(path.join(import.meta.dirname, '../../tree-sitter-html.wasm'));

test('keeps void elements from owning following content or stray end tags', () => {
  const parser = new Parser().setLanguage(language);
  try {
    const source =
      '<section><INPUT disabled><br/><img src="a&amp;b">text</input><!-- sibling --><p>after</p></section>';
    const tree = parser.parse(source)!;
    try {
      expect(tree.rootNode.hasError).toBe(false);
      const section = tree.rootNode.firstNamedChild!;
      expect(section.namedChildren.map((node) => [node.type, node.text])).toEqual([
        ['start_tag', '<section>'],
        ['void_element', '<INPUT disabled>'],
        ['void_element', '<br/>'],
        ['void_element', '<img src="a&amp;b">'],
        ['text', 'text'],
        ['erroneous_end_tag', '</input>'],
        ['comment', '<!-- sibling -->'],
        ['element', '<p>after</p>'],
        ['end_tag', '</section>'],
      ]);
      expect(tree.rootNode.descendantsOfType('void_element').map((node) => node.firstNamedChild?.text)).toEqual([
        'INPUT',
        'br',
        'img',
      ]);
      expect(tree.rootNode.descendantsOfType('entity').map((node) => node.text)).toEqual(['&amp;']);
    } finally {
      tree.delete();
    }
  } finally {
    parser.delete();
  }
});

test('classifies void elements by tag name while retaining sibling ranges', () => {
  const parser = new Parser().setLanguage(language);
  try {
    for (const name of ['x-input', 'input']) {
      const source = `<section><${name}>text<p>after</p></section>`;
      const tree = parser.parse(source)!;
      try {
        const following = tree.rootNode.descendantsOfType('element').find((node) => node.text === '<p>after</p>');
        expect([following?.startIndex, following?.endIndex]).toEqual([
          source.indexOf('<p>'),
          source.indexOf('</section>'),
        ]);
        if (name === 'input') {
          expect(tree.rootNode.descendantsOfType('void_element').map((node) => node.text)).toEqual(['<input>']);
          expect(tree.rootNode.firstNamedChild?.namedChildren.map((node) => node.type)).toEqual([
            'start_tag',
            'void_element',
            'text',
            'element',
            'end_tag',
          ]);
        } else {
          expect(tree.rootNode.descendantsOfType('void_element')).toHaveLength(0);
        }
      } finally {
        tree.delete();
      }
    }
  } finally {
    parser.delete();
  }
});
