# @willbooster/tree-sitter-html

[![npm version](https://img.shields.io/npm/v/@willbooster/tree-sitter-html.svg)](https://www.npmjs.com/package/@willbooster/tree-sitter-html)
[![license](https://img.shields.io/npm/l/@willbooster/tree-sitter-html.svg)](https://www.npmjs.com/package/@willbooster/tree-sitter-html)
[![Test](https://github.com/WillBooster/tree-sitter-html/actions/workflows/test.yml/badge.svg)](https://github.com/WillBooster/tree-sitter-html/actions/workflows/test.yml)
[![Test rust](https://github.com/WillBooster/tree-sitter-html/actions/workflows/test-rust.yml/badge.svg)](https://github.com/WillBooster/tree-sitter-html/actions/workflows/test-rust.yml)
[![semantic-release](https://img.shields.io/badge/%20%20%F0%9F%93%A6%F0%9F%9A%80-semantic--release-e10079.svg)](https://github.com/semantic-release/semantic-release)
[![wbfy](https://img.shields.io/badge/wbfy-22.13.0-1e90ff.svg)](https://github.com/WillBooster/shared/tree/main/packages/wbfy)
[![crates.io](https://img.shields.io/crates/v/willbooster-tree-sitter-html.svg)](https://crates.io/crates/willbooster-tree-sitter-html)

HTML grammar for [tree-sitter](https://github.com/tree-sitter/tree-sitter), forked from
[tree-sitter/tree-sitter-html](https://github.com/tree-sitter/tree-sitter-html). We are grateful
to its authors and contributors. This is not an official release of that project.

This fork is based on upstream's version 0.23.2 grammar and external scanner and generates the parser with the
[WillBooster/tree-sitter](https://github.com/WillBooster/tree-sitter) generator. The parser carries that fork's own ABI
number `0x57420016`, so it loads only with the WillBooster runtime
([willbooster-tree-sitter](https://crates.io/crates/willbooster-tree-sitter),
[@willbooster/web-tree-sitter](https://www.npmjs.com/package/@willbooster/web-tree-sitter)); upstream's runtime rejects
it. This package requires version 59.0.0 or later for deeply nested elements with implicit end tags. Input that contains NUL characters can parse to a different tree than with upstream's 0.23.2 parser, because the
lexers that generator emits treat a NUL character as an ordinary character. This grammar also accepts literal `>`
characters and bare `&` in text nodes, which upstream 0.23.2 rejects. A bare `&` becomes its own `text` node beside
surrounding text, while character references remain `entity` nodes. A `<` that no ASCII letter, `/`, `!`, or `?` follows starts a `text` node of its own. `<!` starts a `comment` that ends at the next `>`, as in `<![if gt IE 9]>`, except before `--` and a DOCTYPE. So does `</` when no ASCII letter follows, as in `</>`. `<!-->` and `<!--->` are complete comments, and a comment without an end reaches the end of the input. Text nodes include leading, trailing, and whitespace-only content, including whitespace between markup and character references. A DOCTYPE declaration exposes its uninterpreted body as a `doctype_value` child, including legacy PUBLIC or SYSTEM identifiers. Processing instructions use source-preserving
`processing_instruction` nodes. Delimited `xml` and `xml-stylesheet` targets in any ASCII
case, including XML declarations, and malformed targets produce `comment` nodes. Valid targets start with an ASCII
letter or `_` and continue with ASCII letters, digits, `-` or `_`. An instruction without a closing `>` reaches the end
of the input. In `title` and `textarea`, tags, comments,
and instructions stay `text`, while character references remain `entity` nodes. Content inside `iframe`, `xmp`,
`noembed`, and `noframes` also stays `text` up to the element's own closing tag. `plaintext` retains all remaining
input as `text`, including closing tags. The grammar's scanner requires an HTML tag-name boundary after
`</script` and `</style`, so longer names and overlapping prefixes remain raw text. Closing-name comparisons
fold only ASCII letters, and embedded NUL characters remain part of raw-text content. Tag names start with an ASCII
letter and retain subsequent characters, including Unicode, until HTML whitespace, `/`, `>`, NUL or end of input.
Name recognition is independent of platform locale and custom-element registration. NUL retains the existing
name boundary instead of the HTML tokenizer's replacement-character behavior.
A trailing slash on a `script` or `style` opening tag closes the element only inside an `svg` element, where it yields an
ordinary `element` node. Elsewhere the slash remains part of the `start_tag`, so subsequent content remains raw text until
the matching end tag. Raw-text nodes inside `svg` include CDATA delimiters. The scanner does not otherwise distinguish
SVG and MathML content from HTML: element names mean the same everywhere. Script content follows
HTML escaped and double-escaped states, so closing-tag text inside a double escape remains raw text. Every element
still open at the end of the input ends there without an error and has no `end_tag` child. Void elements such as `<input>` and
`<br/>` use `void_element` nodes with direct `tag_name` and `attribute` children. Following text, entities, comments,
and processing instructions are siblings, and explicit void-element end tags are `erroneous_end_tag` siblings. `<image>` is a void element outside `svg`.

Attribute values use distinct `unquoted_attribute_value`, `singlequoted_attribute_value`, and
`doublequoted_attribute_value` nodes directly inside `attribute`. Quoted nodes include both delimiters and retain an
`attribute_value` child for nonempty content; empty quoted values have no content child. Unquoted nodes cover the value
without surrounding whitespace. Recognized named and numeric character references are `entity` children of the content
node. Other content, including literal ampersands, has no child nodes. The quote-free content of a value is its
`attribute_value` or `unquoted_attribute_value` node.
In text and attribute values, `&` followed by ASCII letters and digits that start with a letter and end at a semicolon is an
`entity` node, whether or not the HTML Standard defines the name. Without a semicolon, only the standard's legacy names
are. In text, a legacy name also ends the reference inside a longer undefined name, so `&ampnbsp;` starts with the entity
`&amp`. In attribute values, legacy names remain literal before an ASCII letter, digit, or `=`. Incomplete numeric prefixes remain
literal. The inside of a start tag follows the HTML tokenizer: an attribute name reaches the next whitespace, `/`, `>`, or
`=`, an unquoted value reaches the next whitespace or `>`, a `/` that does not close the tag is skipped, and an `=` directly
before `>` has no value. Comment-shaped text in a tag is therefore attribute content. An end tag reaches the next `>` or the
end of the input, and its last anonymous child covers everything after the name and any ASCII whitespace that follows it. Whitespace after `=` separates the operator from
the value, so `noval= bool` remains one attribute with the unquoted value `bool`.

## Support Scope

This fork maintains only full parsing of open-source code, optimized for binary size and parse speed. The goal is a
correct tree, in linear time, for the open-source files that `script/parse-examples` pins. Syntax that none of those
files contains is out of scope and may yield `ERROR` or `MISSING` nodes or an incorrect tree; to get it supported, open
an issue that cites open-source code using it (repository, commit, path, and line). Any input parses without crashing or
failing to terminate. Invalid input may parse without `ERROR` or `MISSING` nodes. Incremental parsing and reuse of an
earlier tree are unsupported. No queries (highlights, locals, injections, tags) are shipped. Node types, field names,
and the trees that error recovery produces may change; such changes are released as new major versions.

## Usage

The npm package ships `tree-sitter-html.wasm` for
[@willbooster/web-tree-sitter](https://www.npmjs.com/package/@willbooster/web-tree-sitter) version 59.0.0 and later, which runs in Node.js, Bun, browsers, and Cloudflare Workers.
In Node.js and Bun, load the grammar from its path:

```js
import { fileURLToPath } from 'node:url';

import { Language, Parser } from '@willbooster/web-tree-sitter';

await Parser.init();
const parser = new Parser();
const wasmPath = fileURLToPath(import.meta.resolve('@willbooster/tree-sitter-html/tree-sitter-html.wasm'));
parser.setLanguage(await Language.load(wasmPath));
const tree = parser.parse('<!DOCTYPE html>\n<p>Hello</p>\n');
```

In browsers, serve both `.wasm` files and load them by URL (the example uses Vite's `?url` imports):

```js
import htmlUrl from '@willbooster/tree-sitter-html/tree-sitter-html.wasm?url';
import { Language, Parser } from '@willbooster/web-tree-sitter';
import runtimeUrl from '@willbooster/web-tree-sitter/web-tree-sitter.wasm?url';

await Parser.init({ locateFile: () => runtimeUrl });
const parser = new Parser();
parser.setLanguage(await Language.load(htmlUrl));
```

Cloudflare Workers do not allow compiling Wasm at run time, so import both `.wasm` files as modules, with or without
Node.js compatibility:

```js
import html from '@willbooster/tree-sitter-html/tree-sitter-html.wasm';
import { Language, Parser } from '@willbooster/web-tree-sitter';
import runtime from '@willbooster/web-tree-sitter/web-tree-sitter.wasm';

await Parser.init({ wasmModule: runtime });
const parser = new Parser();
parser.setLanguage(await Language.load(html));
```

The package also ships `grammar.js` and the node types in `src/node-types.json`.

In Rust, depend on the [crate](https://crates.io/crates/willbooster-tree-sitter-html) and on
[willbooster-tree-sitter](https://crates.io/crates/willbooster-tree-sitter), the runtime this package is tested and
fuzzed with:

```sh
cargo add willbooster-tree-sitter@59.0.0 --rename tree-sitter
cargo add willbooster-tree-sitter-html --rename tree-sitter-html
```

```rust
let mut parser = tree_sitter::Parser::new();
parser.set_language(&tree_sitter_html::LANGUAGE.into())?;
```

### Flat HTML tokens for text extraction

The npm package includes a second grammar for fragments such as feed headlines that mention tags.
Load `tree-sitter-html_tokens.wasm` in place of `tree-sitter-html.wasm` to parse the whole input in HTML's
data state between tags. For example, in `<textarea> vs <b>editors</b>` the two `b` tags remain visible.
The document grammar treats them as part of the textarea's text.

```js
const tokens = fileURLToPath(import.meta.resolve('@willbooster/tree-sitter-html/tree-sitter-html_tokens.wasm'));
parser.setLanguage(await Language.load(tokens));
const fragment = parser.parse('<textarea> vs <b>editors</b>');
try {
  console.log(fragment.rootNode.namedChildren.map((node) => [node.type, node.text]));
} finally {
  fragment.delete();
}
```

The `document` children cover the input in source order except for an initial byte order mark (U+FEFF),
which Tree-sitter skips. To recover that prefix, use `source.slice(0, fragment.rootNode.startIndex)`
before deleting the tree. `text` includes whitespace and `entity` retains the
original reference for the caller to decode. Each `start_tag` (including a self-closing tag) and `end_tag` has
one named child, `tag_name`, in its original case. Attributes stay inside the tag. There is no tag matching.
An unfinished tag with a name at the end of the input is an `incomplete_tag`. The `comment` node also covers
declarations and processing instructions. The grammar and node types are in `tokens/grammar.js` and
`tokens/src/node-types.json`.

## Development

```sh
mise install
bun install --frozen-lockfile
bun run test/ci-setup # installs Chromium for the browser test
bun run build/ci
bun run test
script/parse-examples
cargo test
```

The scripts and tests generate, build, test, and parse with `script/tree-sitter`, the tree-sitter CLI of the
WillBooster/tree-sitter runtime version locked in `Cargo.lock`, since the generator and the runtime of upstream's CLI are
not the ones this package ships with. Its first run downloads that CLI from the runtime's GitHub Release, or builds it
with `cargo` (whose build runs the CMake that `mise.toml` pins) when the download fails or the release has no binary that runs here. Run other CLI commands through it as
well (e.g. `script/tree-sitter parse file.html`).

After changing either grammar or `tree-sitter.json`, run `bun run generate` and commit changes in `src/` and
`tokens/src/`. The Wasm build regenerates the parser sources before compilation.

`bun run test` runs:

- the corpus in `test/corpus`, with the native build and with the Wasm build (the first run downloads the WASI SDK);
- a check that the token grammar parses all HTML files in `examples/` and the document grammar fails to parse
  exactly those listed in `script/known-failures.txt`. The first run clones the repositories. The example repositories are pinned to commits in
  `script/parse-examples`. After a grammar change or a moved pin alters that list, `script/parse-examples` rewrites it;
  review its diff before committing;
- a performance check (`test/unit/performance.test.ts`) that recovering from an error on each line takes linear
  time, since consumers parse files while they are being edited. It loads the Wasm build through
  @willbooster/web-tree-sitter, which `bun run build/ci` rebuilds after regenerating the parser;
- a check (`test/unit/runtimeVersion.test.ts`) that `@willbooster/web-tree-sitter` in `package.json` and
  `willbooster-tree-sitter` in `Cargo.lock` are the same version, since the Wasm tests run on the former and the Rust
  tests, the fuzzer, and the CLI on the latter;
- tests that load the Wasm build with @willbooster/web-tree-sitter in Chromium (`test/e2e/browser.test.ts`) and in
  Cloudflare Workers with and without Node.js compatibility (`test/e2e/workers.test.ts`).

The tests and `script/parse-examples` compile the parser into `.tmp/tree-sitter-lib` rather than the CLI's cache shared
by every checkout.

CI also runs these tests on Linux arm64, where the CLI compiles the parser and the scanner natively, and fuzzes
both with libFuzzer and sanitizers (`.github/workflows/robustness.yml`).

### References

- [The HTML Standard](https://html.spec.whatwg.org/multipage/)
