// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

// Internal API: no public source is long enough to bring the token list to a capacity that overflows.

#include "tests/dependencies.hpp"

#include "marea/internal/lex/MAREALexInternal.h"
#include "tests/MAREALexHelpers.hpp"

TEST(MAREALexInternal, LexTokenListAppendRejectsACapacityThatOverflows)
{
    GTEST_COUT << "Validating a token list whose next byte size does not fit reports out of memory." << std::endl;

    MAREA_LexFixture fixture;

    MAREA_Token storage{};

    const MAREA_IntegerSize CAPACITY{ (MAREA_INTEGER_SIZE_MAXIMUM / (MAREA_INTEGER_SIZE(2) * sizeof(MAREA_Token))) + MAREA_INTEGER_SIZE(1) };

    MAREA_TokenList list{};

    list.arena = MAREA_LexContextGetArena(fixture.context);
    list.items = &storage;
    list.count = CAPACITY;
    list.capacity = CAPACITY;

    EXPECT_EQ(MAREA_LexTokenListAppend(&list, MAREA_TOKEN_KIND_IDENTIFIER, nullptr, MAREA_UINTEGER_32(0), MAREA_TokenGetPosition(nullptr)), MAREA_LEX_EXCEPT_ERROR_OUT_OF_MEMORY) << "A byte size that does not fit must be out of memory.";

    EXPECT_EQ(list.count, CAPACITY) << "A failed append must not change the count.";

    EXPECT_EQ(list.items, &storage) << "A failed append must not replace the items.";
}
