import path from 'node:path';

import { Language, Parser } from '@willbooster/web-tree-sitter';
import { expect, test } from 'vitest';

const root = path.join(import.meta.dirname, '../..');
await Parser.init();
const language = await Language.load(path.join(root, 'tree-sitter-html.wasm'));

for (const tag of ['script', 'style']) {
  test(`preserves ${tag} raw text through lookalike closing names`, () => {
    const parser = new Parser();
    parser.setLanguage(language);
    try {
      for (const content of [
        `x</${tag}X><p>still raw</p>`,
        `x</${tag}-x><p>still raw</p>`,
        `x</${tag}\v><p>still raw</p>`,
        `x</${tag}\u00A0><p>still raw</p>`,
        `x</ſ${tag.slice(1)}><p>still raw</p>`,
        'x\0y',
        '<',
        `</${tag.slice(0, 3)}`,
        ...(tag === 'script'
          ? [
              '<!-- <script></script><em>inside</em>',
              '<!-- <ScRiPt></sCrIpT>',
              '<!-- <script/ignored></script >',
              '<!-- <script\t>\0</script\n>',
              '<!-- <script> -->',
              '<!-- <script> --->',
              '<!-- <script> <!-- -->',
              '<!-- <scriptX>',
              '<!-- <script\v>',
              '<!-- <script> </scriptX></script>',
              '<!-- <script> </script\v></script>',
              '<!-- <script></script><script></script>',
              '<!-->',
              '<!-- x',
            ]
          : ['<!-- <script>']),
      ]) {
        const tree = parser.parse(`<${tag}>${content}</${tag.toUpperCase()}><p>after</p>`)!;
        try {
          expect(tree.rootNode.hasError, content).toBe(false);
          expect(
            tree.rootNode.namedChildren.map((node) => node.type),
            content
          ).toEqual([`${tag}_element`, 'element']);
          expect(
            tree.rootNode.descendantsOfType('raw_text').map((node) => node.text),
            content
          ).toEqual([content]);
          expect(tree.rootNode.lastNamedChild?.text, content).toBe('<p>after</p>');
        } finally {
          tree.delete();
        }
      }
    } finally {
      parser.delete();
    }
  });
}

test('preserves script raw text at EOF and before a real closing tag', () => {
  const parser = new Parser();
  parser.setLanguage(language);
  try {
    for (const content of [
      'console.log(1);',
      '<!-- <script>',
      'var a = "<!-- <script>";</script>\n<p>content</p>\n<script>var b = 1;</script>\n<p>tail</p>',
    ]) {
      const source = `<script>${content}`;
      const tree = parser.parse(source)!;
      try {
        expect(tree.rootNode.hasError, content).toBe(false);
        expect(tree.rootNode.namedChildren.map((node) => node.type)).toEqual(['script_element']);
        expect(tree.rootNode.descendantsOfType('raw_text').map((node) => node.text)).toEqual([content]);
      } finally {
        tree.delete();
      }
      const closed = parser.parse(`${source}--></script><p>after</p>`)!;
      try {
        expect(closed.rootNode.hasError).toBe(false);
        expect(closed.rootNode.lastNamedChild?.text).toBe('<p>after</p>');
        expect(closed.rootNode.descendantsOfType('raw_text').map((node) => node.text)).toEqual([content + '-->']);
      } finally {
        closed.delete();
      }
    }
  } finally {
    parser.delete();
  }
});

for (const tag of ['script', 'style']) {
  test(`keeps ${tag} content inside slash-suffixed opening tags`, () => {
    const parser = new Parser().setLanguage(language);
    try {
      for (const opener of [`<${tag}>`, `<${tag.toUpperCase()} data-value="a/b">`, `<${tag} data-value=plain >`]) {
        const content = `<${tag}>still raw</${tag}X><b>inside</b>`;
        const suffix = `</${tag}><p>after</p>`;
        const source = `${opener.slice(0, -1)}/>${content}${suffix}`;
        const tree = parser.parse(source)!;
        try {
          expect(tree.rootNode.hasError, source).toBe(false);
          expect(tree.rootNode.namedChildren.map((node) => node.type)).toEqual([`${tag}_element`, 'element']);
          expect(tree.rootNode.firstNamedChild?.firstNamedChild?.text).toBe(source.slice(0, opener.length + 1));
          expect(tree.rootNode.lastNamedChild?.text).toBe('<p>after</p>');
          expect(
            tree.rootNode.descendantsOfType('raw_text').map((node) => [node.text, node.startIndex, node.endIndex])
          ).toEqual([[content, opener.length + 1, opener.length + 1 + content.length]]);
        } finally {
          tree.delete();
        }
      }
    } finally {
      parser.delete();
    }
  });
}

test('self-closes script and style elements inside svg elements only', () => {
  const parser = new Parser().setLanguage(language);
  try {
    const tree = parser.parse(
      '<svg><g><script href=a /><style/><style a = "b/>" c/></g></svg><script/>let a = 1;</script><p>after</p>'
    )!;
    try {
      expect(tree.rootNode.hasError).toBe(false);
      expect(tree.rootNode.descendantsOfType('self_closing_tag').map((node) => node.text)).toEqual([
        '<script href=a />',
        '<style/>',
        '<style a = "b/>" c/>',
      ]);
      expect(tree.rootNode.descendantsOfType('raw_text').map((node) => node.text)).toEqual(['let a = 1;']);
      expect(tree.rootNode.lastNamedChild?.text).toBe('<p>after</p>');
    } finally {
      tree.delete();
    }
  } finally {
    parser.delete();
  }
});

test('retains complete foreign raw-element content and distinguishes slashes in attribute values', () => {
  const parser = new Parser().setLanguage(language);
  try {
    for (const tag of ['script', 'style']) {
      const content = '<![CDATA[if(a<b)c()]]>';
      for (const attributes of ['', ' data-value=path/', ' data-value="path/"']) {
        const source = `<svg><${tag}${attributes}>${content}</${tag}></svg><p>after</p>`;
        const tree = parser.parse(source)!;
        try {
          expect(tree.rootNode.hasError, source).toBe(false);
          expect(tree.rootNode.lastNamedChild?.text).toBe('<p>after</p>');
          expect(tree.rootNode.descendantsOfType('raw_text').map((node) => node.text)).toEqual([content]);
          if (attributes) {
            expect(
              tree.rootNode.descendantsOfType(['attribute_value', 'unquoted_attribute_value']).map((node) => node.text)
            ).toEqual(['path/']);
          }
        } finally {
          tree.delete();
        }
      }
    }
    const tree = parser.parse('<svg><script data-value=path /><style data-value="path/"/></svg><p>after</p>')!;
    try {
      expect(tree.rootNode.hasError).toBe(false);
      expect(tree.rootNode.descendantsOfType('self_closing_tag')).toHaveLength(2);
      expect(tree.rootNode.lastNamedChild?.text).toBe('<p>after</p>');
      expect(tree.rootNode.descendantsOfType('raw_text')).toHaveLength(0);
    } finally {
      tree.delete();
    }
  } finally {
    parser.delete();
  }
});
