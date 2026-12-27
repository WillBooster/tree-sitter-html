module.exports = grammar({
  name: 'html_tokens',

  extras: _ => [],

  externals: $ => [
    $.comment,
    $.entity,
    $._literal,
    $._tag_end,
    $._unfinished,
  ],

  rules: {
    document: $ => repeat(choice(
      $.start_tag,
      $.end_tag,
      $.incomplete_tag,
      $.comment,
      $.entity,
      $.text,
      alias($._literal, $.text),
      alias('&', $.text),
    )),

    start_tag: $ => seq('<', $.tag_name, $._tag_end),
    end_tag: $ => seq('</', $.tag_name, $._tag_end),
    incomplete_tag: $ => seq(choice('<', '</'), $.tag_name, $._unfinished),

    tag_name: _ => /[A-Za-z][^\t\n\f\r />]*/,
    text: _ => /[^<&]+/,
  },
});
