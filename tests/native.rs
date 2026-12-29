use tree_sitter::{Node, Parser, Tree};

#[test]
fn retains_complete_tag_names_and_following_paragraph() {
    let long = format!("x-{}", "a".repeat(1100));
    let longest = format!("x-{}", "a".repeat(65_536));
    let unicode = [
        "x-é",
        "x-α",
        "x-名",
        "x-a\u{301}",
        "emotion-😍",
        "x-a_b",
        "x-a.b",
        "x-·",
        "x-\u{200D}",
        "x-\u{A0}",
    ];
    for names in [&unicode[..], &[long.as_str(), longest.as_str()]] {
        let mut source: String = names
            .iter()
            .map(|name| format!("<{name}>body</{name}>"))
            .collect();
        source.push_str("<p>after</p>");
        let tree = parse(&source);
        let root = tree.root_node();
        assert_eq!(root.named_child_count(), names.len() + 1);
        for (index, name) in names.iter().copied().chain(["p"]).enumerate() {
            let element = root.named_child(index as u32).unwrap();
            assert_eq!(element.kind(), "element");
            assert_eq!(element.named_child_count(), 3);
            for (i, kind) in [(0, "start_tag"), (2, "end_tag")] {
                let tag = element.named_child(i).unwrap();
                assert_eq!(tag.kind(), kind);
                assert_eq!(tag.named_child_count(), 1);
                assert_node(tag.named_child(0), &source, "tag_name", name);
            }
            let text = if index == names.len() {
                "after"
            } else {
                "body"
            };
            assert_node(element.named_child(1), &source, "text", text);
        }
    }
}

#[test]
fn preserves_active_tags_under_deep_wrappers() {
    let long = "a".repeat(1100);
    for (open, close) in [
        ("<xyz>".repeat(1100), "</xyz>".repeat(1100)),
        (
            format!(
                "<main>{}{}{}<p><p-x>",
                "<div>".repeat(300),
                "<xyz>".repeat(300),
                "<span>".repeat(300)
            ),
            format!(
                "</p-x></p>{}{}{}</main>",
                "</span>".repeat(300),
                "</xyz>".repeat(300),
                "</div>".repeat(300)
            ),
        ),
        (
            format!("<svg><x-{long}><foreignObject>"),
            format!("</foreignObject></x-{long}></svg>"),
        ),
        ("<b><i>".repeat(600), "</i></b>".repeat(600)),
    ] {
        check_active_tags(&open, "text", &close);
        check_active_tags(&open, "edited", &close);
        check_active_tags(&format!("<xyz>{open}"), "edited", &format!("{close}</xyz>"));
    }
}

fn check_active_tags(open: &str, text: &str, close: &str) {
    let section =
        format!("<section><custom-a><br>{text}<script>content</script></custom-a></section>");
    let source = format!("{open}{section}<br>tail{close}");
    let tree = parse(&source);
    let node = tree
        .root_node()
        .named_descendant_for_byte_range(open.len(), open.len() + section.len())
        .unwrap();
    assert_eq!(node.kind(), "element");
    let custom = node.named_child(1).unwrap();
    assert_eq!(custom.kind(), "element");
    let br = assert_node(custom.named_child(1), &source, "void_element", "<br>");
    assert_node(br.named_child(0), &source, "tag_name", "br");
    assert_node(br.next_named_sibling(), &source, "text", text);
    let script = custom.named_child(3).unwrap();
    assert_node(script.named_child(1), &source, "raw_text", "content");
    let end = assert_node(custom.named_child(4), &source, "end_tag", "</custom-a>");
    assert_node(end.named_child(0), &source, "tag_name", "custom-a");
    let end = assert_node(
        custom.next_named_sibling(),
        &source,
        "end_tag",
        "</section>",
    );
    assert_node(end.named_child(0), &source, "tag_name", "section");
    let br = assert_node(node.next_named_sibling(), &source, "void_element", "<br>");
    assert_node(br.next_named_sibling(), &source, "text", "tail");
}

fn parse(source: &str) -> Tree {
    let mut parser = Parser::new();
    parser
        .set_language(&tree_sitter_html::LANGUAGE.into())
        .unwrap();
    let tree = parser.parse(source).unwrap();
    assert!(!tree.root_node().has_error());
    tree
}

fn assert_node<'a>(node: Option<Node<'a>>, source: &str, kind: &str, text: &str) -> Node<'a> {
    let node = node.unwrap();
    assert_eq!(node.kind(), kind);
    assert_eq!(&source[node.byte_range()], text);
    node
}
