// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.
// INFO: the three overrides come before every include, because that is how a caller gives them to the header.

#define MAREA_THREAD_LOCAL  overridden_thread_local
#define MAREA_ASM(symbol)   overridden_asm
#define MAREA_HAS_ASM_LABEL 42

#include "tests/dependencies.hpp"

#include "marea/base/MAREAMacros.h"

TEST(MAREAMacros, ThreadLocalKeepsAnOverride)
{
    GTEST_COUT << "Validating MAREAMacros.h keeps a MAREA_THREAD_LOCAL defined before it." << std::endl;

    EXPECT_STREQ(MAREA_STRINGIFY(MAREA_THREAD_LOCAL), "overridden_thread_local") << "The caller's thread-local keyword must win.";
}

TEST(MAREAMacros, AsmKeepsAnOverride)
{
    GTEST_COUT << "Validating MAREAMacros.h keeps a MAREA_ASM defined before it." << std::endl;

    EXPECT_STREQ(MAREA_STRINGIFY(MAREA_ASM("symbol")), "overridden_asm") << "The caller's asm label must win.";
}

TEST(MAREAMacros, HasAsmLabelKeepsAnOverride)
{
    GTEST_COUT << "Validating MAREAMacros.h keeps a MAREA_HAS_ASM_LABEL defined before it." << std::endl;

    EXPECT_EQ(MAREA_HAS_ASM_LABEL, 42) << "The caller's flag must win.";
}
