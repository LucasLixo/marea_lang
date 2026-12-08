// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "marea/lex/MAREATokenKind.h"

#include <string.h>

static const MAREA_Character8 *const MAREA_G_TokenKindNames[] = {
    "END_OF_FILE",
    "ERROR",
    "IDENTIFIER",
    "INTEGER_LITERAL",
    "FLOAT_LITERAL",
    "STRING_LITERAL",
    "CHARACTER_LITERAL",

    "KEYWORD_AND",
    "KEYWORD_AS",
    "KEYWORD_BREAK",
    "KEYWORD_CASE",
    "KEYWORD_CONSTANT",
    "KEYWORD_CONTINUE",
    "KEYWORD_CONTRACT",
    "KEYWORD_COPY",
    "KEYWORD_DEFAULT",
    "KEYWORD_DO",
    "KEYWORD_EACH",
    "KEYWORD_ELSE",
    "KEYWORD_ELSEIF",
    "KEYWORD_END",
    "KEYWORD_ENUM",
    "KEYWORD_FALSE",
    "KEYWORD_FOR",
    "KEYWORD_FORK_JOIN",
    "KEYWORD_FUNCTION",
    "KEYWORD_IF",
    "KEYWORD_IMPLEMENTATION",
    "KEYWORD_IMPORT",
    "KEYWORD_IN",
    "KEYWORD_INTO",
    "KEYWORD_LOCAL",
    "KEYWORD_MOVE",
    "KEYWORD_MUTABLE",
    "KEYWORD_NAMESPACE",
    "KEYWORD_NOT",
    "KEYWORD_OPAQUE",
    "KEYWORD_OR",
    "KEYWORD_PARTITION",
    "KEYWORD_REQUIRE",
    "KEYWORD_RETURN",
    "KEYWORD_SPAWN",
    "KEYWORD_STRUCTURE",
    "KEYWORD_SWITCH",
    "KEYWORD_THEN",
    "KEYWORD_TRUE",
    "KEYWORD_TYPE",
    "KEYWORD_UNSAFE",
    "KEYWORD_WHERE",
    "KEYWORD_WHILE",
    "KEYWORD_WITH",

    "PLUS",
    "MINUS",
    "STAR",
    "SLASH",
    "PERCENT",
    "STAR_STAR",
    "PLUS_PERCENT",
    "MINUS_PERCENT",
    "STAR_PERCENT",
    "PLUS_PIPE",
    "MINUS_PIPE",
    "STAR_PIPE",
    "TILDE",
    "AMPERSAND",
    "PIPE",
    "CARET",
    "SHIFT_LEFT",
    "SHIFT_RIGHT",
    "EQUAL_EQUAL",
    "BANG_EQUAL",
    "LESS",
    "LESS_EQUAL",
    "GREATER",
    "GREATER_EQUAL",
    "EQUAL",
    "PLUS_EQUAL",
    "MINUS_EQUAL",
    "STAR_EQUAL",
    "SLASH_EQUAL",
    "PERCENT_EQUAL",
    "STAR_STAR_EQUAL",
    "SHIFT_LEFT_EQUAL",
    "SHIFT_RIGHT_EQUAL",
    "AMPERSAND_EQUAL",
    "PIPE_EQUAL",
    "CARET_EQUAL",

    "LEFT_PAREN",
    "RIGHT_PAREN",
    "LEFT_BRACKET",
    "RIGHT_BRACKET",
    "LEFT_BRACE",
    "RIGHT_BRACE",
    "COMMA",
    "SEMICOLON",
    "COLON",
    "DOT",
    "DOT_DOT",
    "BANG",
    "HASH_BRACKET",
    "HASH_BANG_BRACKET",
};

MAREA_STATIC_ASSERT(MAREA_ARRAY_SIZE(MAREA_G_TokenKindNames) == MAREA_TOKEN_KIND_COUNT, "MAREA_G_TokenKindNames must have one entry per token kind.");

typedef struct MAREA_G_KeywordRow
{
    const MAREA_Character8 *text;
    MAREA_IntegerSize length;
    MAREA_TokenKind kind;
} MAREA_G_KeywordRow;

static const MAREA_G_KeywordRow MAREA_G_KeywordTable[] = {
    { .text = "and", .length = MAREA_INTEGER_SIZE(3), .kind = MAREA_TOKEN_KIND_KEYWORD_AND },
    { .text = "as", .length = MAREA_INTEGER_SIZE(2), .kind = MAREA_TOKEN_KIND_KEYWORD_AS },
    { .text = "break", .length = MAREA_INTEGER_SIZE(5), .kind = MAREA_TOKEN_KIND_KEYWORD_BREAK },
    { .text = "case", .length = MAREA_INTEGER_SIZE(4), .kind = MAREA_TOKEN_KIND_KEYWORD_CASE },
    { .text = "constant", .length = MAREA_INTEGER_SIZE(8), .kind = MAREA_TOKEN_KIND_KEYWORD_CONSTANT },
    { .text = "continue", .length = MAREA_INTEGER_SIZE(8), .kind = MAREA_TOKEN_KIND_KEYWORD_CONTINUE },
    { .text = "contract", .length = MAREA_INTEGER_SIZE(8), .kind = MAREA_TOKEN_KIND_KEYWORD_CONTRACT },
    { .text = "copy", .length = MAREA_INTEGER_SIZE(4), .kind = MAREA_TOKEN_KIND_KEYWORD_COPY },
    { .text = "default", .length = MAREA_INTEGER_SIZE(7), .kind = MAREA_TOKEN_KIND_KEYWORD_DEFAULT },
    { .text = "do", .length = MAREA_INTEGER_SIZE(2), .kind = MAREA_TOKEN_KIND_KEYWORD_DO },
    { .text = "each", .length = MAREA_INTEGER_SIZE(4), .kind = MAREA_TOKEN_KIND_KEYWORD_EACH },
    { .text = "else", .length = MAREA_INTEGER_SIZE(4), .kind = MAREA_TOKEN_KIND_KEYWORD_ELSE },
    { .text = "elseif", .length = MAREA_INTEGER_SIZE(6), .kind = MAREA_TOKEN_KIND_KEYWORD_ELSEIF },
    { .text = "end", .length = MAREA_INTEGER_SIZE(3), .kind = MAREA_TOKEN_KIND_KEYWORD_END },
    { .text = "enum", .length = MAREA_INTEGER_SIZE(4), .kind = MAREA_TOKEN_KIND_KEYWORD_ENUM },
    { .text = "false", .length = MAREA_INTEGER_SIZE(5), .kind = MAREA_TOKEN_KIND_KEYWORD_FALSE },
    { .text = "for", .length = MAREA_INTEGER_SIZE(3), .kind = MAREA_TOKEN_KIND_KEYWORD_FOR },
    { .text = "fork_join", .length = MAREA_INTEGER_SIZE(9), .kind = MAREA_TOKEN_KIND_KEYWORD_FORK_JOIN },
    { .text = "function", .length = MAREA_INTEGER_SIZE(8), .kind = MAREA_TOKEN_KIND_KEYWORD_FUNCTION },
    { .text = "if", .length = MAREA_INTEGER_SIZE(2), .kind = MAREA_TOKEN_KIND_KEYWORD_IF },
    { .text = "implementation", .length = MAREA_INTEGER_SIZE(14), .kind = MAREA_TOKEN_KIND_KEYWORD_IMPLEMENTATION },
    { .text = "import", .length = MAREA_INTEGER_SIZE(6), .kind = MAREA_TOKEN_KIND_KEYWORD_IMPORT },
    { .text = "in", .length = MAREA_INTEGER_SIZE(2), .kind = MAREA_TOKEN_KIND_KEYWORD_IN },
    { .text = "into", .length = MAREA_INTEGER_SIZE(4), .kind = MAREA_TOKEN_KIND_KEYWORD_INTO },
    { .text = "local", .length = MAREA_INTEGER_SIZE(5), .kind = MAREA_TOKEN_KIND_KEYWORD_LOCAL },
    { .text = "move", .length = MAREA_INTEGER_SIZE(4), .kind = MAREA_TOKEN_KIND_KEYWORD_MOVE },
    { .text = "mutable", .length = MAREA_INTEGER_SIZE(7), .kind = MAREA_TOKEN_KIND_KEYWORD_MUTABLE },
    { .text = "namespace", .length = MAREA_INTEGER_SIZE(9), .kind = MAREA_TOKEN_KIND_KEYWORD_NAMESPACE },
    { .text = "not", .length = MAREA_INTEGER_SIZE(3), .kind = MAREA_TOKEN_KIND_KEYWORD_NOT },
    { .text = "opaque", .length = MAREA_INTEGER_SIZE(6), .kind = MAREA_TOKEN_KIND_KEYWORD_OPAQUE },
    { .text = "or", .length = MAREA_INTEGER_SIZE(2), .kind = MAREA_TOKEN_KIND_KEYWORD_OR },
    { .text = "partition", .length = MAREA_INTEGER_SIZE(9), .kind = MAREA_TOKEN_KIND_KEYWORD_PARTITION },
    { .text = "require", .length = MAREA_INTEGER_SIZE(7), .kind = MAREA_TOKEN_KIND_KEYWORD_REQUIRE },
    { .text = "return", .length = MAREA_INTEGER_SIZE(6), .kind = MAREA_TOKEN_KIND_KEYWORD_RETURN },
    { .text = "spawn", .length = MAREA_INTEGER_SIZE(5), .kind = MAREA_TOKEN_KIND_KEYWORD_SPAWN },
    { .text = "structure", .length = MAREA_INTEGER_SIZE(9), .kind = MAREA_TOKEN_KIND_KEYWORD_STRUCTURE },
    { .text = "switch", .length = MAREA_INTEGER_SIZE(6), .kind = MAREA_TOKEN_KIND_KEYWORD_SWITCH },
    { .text = "then", .length = MAREA_INTEGER_SIZE(4), .kind = MAREA_TOKEN_KIND_KEYWORD_THEN },
    { .text = "true", .length = MAREA_INTEGER_SIZE(4), .kind = MAREA_TOKEN_KIND_KEYWORD_TRUE },
    { .text = "type", .length = MAREA_INTEGER_SIZE(4), .kind = MAREA_TOKEN_KIND_KEYWORD_TYPE },
    { .text = "unsafe", .length = MAREA_INTEGER_SIZE(6), .kind = MAREA_TOKEN_KIND_KEYWORD_UNSAFE },
    { .text = "where", .length = MAREA_INTEGER_SIZE(5), .kind = MAREA_TOKEN_KIND_KEYWORD_WHERE },
    { .text = "while", .length = MAREA_INTEGER_SIZE(5), .kind = MAREA_TOKEN_KIND_KEYWORD_WHILE },
    { .text = "with", .length = MAREA_INTEGER_SIZE(4), .kind = MAREA_TOKEN_KIND_KEYWORD_WITH },
};

MAREA_STATIC_ASSERT(MAREA_ARRAY_SIZE(MAREA_G_KeywordTable) == MAREA_INTEGER_SIZE(44), "MAREA_G_KeywordTable must have 44 rows.");

const MAREA_Character8 *MAREA_CALL MAREA_TokenKindGetName(MAREA_TokenKind kind)
{
    if (((MAREA_IntegerSize)kind) >= MAREA_ARRAY_SIZE(MAREA_G_TokenKindNames)) {
        return "UNKNOWN";
    }

    return MAREA_G_TokenKindNames[kind];
}

MAREA_TokenKind MAREA_CALL MAREA_TokenKindLookupKeyword(const MAREA_Character8 *text, MAREA_IntegerSize length)
{
    for (MAREA_IntegerSize index = MAREA_INTEGER_SIZE(0); index < MAREA_ARRAY_SIZE(MAREA_G_KeywordTable); index = (index + MAREA_INTEGER_SIZE(1))) {
        if ((MAREA_G_KeywordTable[index].length == length) && (memcmp(MAREA_G_KeywordTable[index].text, text, length) == 0)) {
            return MAREA_G_KeywordTable[index].kind;
        }
    }

    return MAREA_TOKEN_KIND_IDENTIFIER;
}
