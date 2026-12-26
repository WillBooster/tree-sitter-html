/**
 * @file HTML grammar for tree-sitter
 * @author Max Brunsfeld <maxbrunsfeld@gmail.com>
 * @author Amaan Qureshi <amaanq12@gmail.com>
 * @license MIT
 */

/// <reference types="tree-sitter-cli/dsl" />
// @ts-check

module.exports = grammar({
  name: 'html',

  extras: $ => [
    /\s+/,
  ],

  externals: $ => [
    $._start_tag_name,
    $._script_start_tag_name,
    $._style_start_tag_name,
    $._end_tag_name,
    $.erroneous_end_tag_name,
    '/>',
    $._implicit_end_tag,
    $.raw_text,
    $.comment,
    $.processing_instruction,
    $._element_text,
    $._attribute_entity,
    $._unquoted_attribute_entity,
    $._attribute_fragment,
    $._void_start_tag_name,
    $.entity,
    $._empty_attribute_value,
    $._end_tag_close,
  ],

  rules: {
    document: $ => repeat($._node),

    doctype: $ => seq(
      '<!',
      alias($._doctype, 'doctype'),
      $.doctype_value,
      '>',
    ),

    _doctype: _ => /[Dd][Oo][Cc][Tt][Yy][Pp][Ee]/,

    doctype_value: $ => $._doctype_body,

    _doctype_body: _ => /[^>]+/,

    _node: $ => choice(
      $.doctype,
      $.processing_instruction,
      alias($._element_text, $.text),
      $.comment,
      $.entity,
      $.text,
      alias('&', $.text),
      $.element,
      $.void_element,
      $.script_element,
      $.style_element,
      $.erroneous_end_tag,
    ),

    element: $ => choice(
      seq(
        $.start_tag,
        repeat($._node),
        choice($.end_tag, $._implicit_end_tag),
      ),
      $.self_closing_tag,
    ),

    void_element: $ => seq(
      '<',
      alias($._void_start_tag_name, $.tag_name),
      repeat(choice($.attribute, '/')),
      choice(seq('>', $._implicit_end_tag), '/>'),
    ),

    script_element: $ => seq(
      alias($.script_start_tag, $.start_tag),
      $._raw_content,
    ),

    style_element: $ => seq(
      alias($.style_start_tag, $.start_tag),
      $._raw_content,
    ),

    _raw_content: $ => seq(
      optional($.raw_text),
      choice($.end_tag, $._implicit_end_tag),
    ),

    start_tag: $ => seq(
      '<',
      alias($._start_tag_name, $.tag_name),
      repeat(choice($.attribute, '/')),
      '>',
    ),

    script_start_tag: $ => seq(
      '<',
      alias($._script_start_tag_name, $.tag_name),
      $._raw_tag_end,
    ),

    style_start_tag: $ => seq(
      '<',
      alias($._style_start_tag_name, $.tag_name),
      $._raw_tag_end,
    ),

    _raw_tag_end: $ => seq(
      repeat(choice($.attribute, '/')),
      choice('>', '/>'),
    ),

    self_closing_tag: $ => seq(
      '<',
      alias($._start_tag_name, $.tag_name),
      repeat(choice($.attribute, '/')),
      '/>',
    ),

    end_tag: $ => seq(
      '</',
      alias($._end_tag_name, $.tag_name),
      alias($._end_tag_close, '>'),
    ),

    erroneous_end_tag: $ => seq(
      '</',
      $.erroneous_end_tag_name,
      alias($._end_tag_close, '>'),
    ),

    attribute: $ => seq(
      $.attribute_name,
      optional(seq(
        token(prec(1, '=')),
        choice(
          $.unquoted_attribute_value,
          $.singlequoted_attribute_value,
          $.doublequoted_attribute_value,
          $._empty_attribute_value,
        ),
      )),
    ),

    attribute_name: _ => /[^>/\s][^>/=\s]*/,

    unquoted_attribute_value: $ => seq(
      choice(
        alias($._unquoted_attribute_entity, $.entity),
        /[^>"'\s&][^>\s&]*/,
        $._attribute_fragment,
      ),
      repeat(choice(
        alias($._attribute_entity, $.entity),
        $._attribute_fragment,
      )),
    ),

    singlequoted_attribute_value: $ => seq('\'', optional(alias(repeat1(choice(
      alias($._attribute_entity, $.entity),
      token.immediate(/[^'&]+/),
      $._attribute_fragment,
    )), $.attribute_value)), '\''),

    doublequoted_attribute_value: $ => seq('"', optional(alias(repeat1(choice(
      alias($._attribute_entity, $.entity),
      token.immediate(/[^"&]+/),
      $._attribute_fragment,
    )), $.attribute_value)), '"'),

    text: _ => token(prec(1, /[^<&]+/)),
  },
});
