// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "tests/dependencies.hpp"

#include "tests/MAREAParityHelpers.hpp"

#include <cstdint>
#include <string>
#include <vector>

TEST(MAREACgenString, AStringIsTakenReturnedAndComparedAsInTheVm)
{
    GTEST_COUT << "Validating a string local from a literal with escapes, a string parameter and result, == and != compiled by the C compiler." << std::endl;

    const std::string SOURCE{ "namespace main; constant NAME: string = \"marea\"; function echo(s: string): string return s; end function same(): boolean local a: string = \"tab:\\t quote:\\\" end ?\?= \\\\\"; local b: string = echo(a); return (b == a) and not (b != a) and (echo(NAME) == \"marea\"); end function differ(): boolean return (\"a\\0b\" != \"a\\0c\") and (\"ab\" != \"a\") and (echo(\"\") == \"\") and (\"\\x41\\x62\" == \"Ab\") and (\"a\\01\" != \"a\\x01\"); end" };

    const MAREA_ParityResult RESULT{ MAREA_parityCheck(SOURCE, {}) };

    ASSERT_TRUE(RESULT.failures.empty()) << RESULT.MAREA_failures();

    EXPECT_EQ(MAREA_parityValue(RESULT.MAREA_outcome("same()")), 1) << "A copy of a string has the same text.";

    EXPECT_EQ(MAREA_parityValue(RESULT.MAREA_outcome("differ()")), 1) << "The length and every byte decide, a NUL included.";
}

TEST(MAREACgenString, ALiteralLongerThanTheLimitOfAC11StringCompiles)
{
    GTEST_COUT << "Validating a literal past 4095 bytes compiles with -Wpedantic." << std::endl;

    const std::string TEXT(5000, 'a');

    const MAREA_ParityResult RESULT{ MAREA_parityCheck("namespace main; function f(): boolean local s: string = \"" + TEXT + "\"; return s == \"" + TEXT + "\"; end", {}) };

    ASSERT_TRUE(RESULT.failures.empty()) << RESULT.MAREA_failures();

    EXPECT_EQ(MAREA_parityValue(RESULT.MAREA_outcome("f()")), 1) << "The two literals are equal.";
}

TEST(MAREACgenString, AStringInATupleComparesByItsText)
{
    GTEST_COUT << "Validating a tuple that holds a string compares the text, as in the vm." << std::endl;

    const MAREA_ParityResult RESULT{ MAREA_parityCheck("namespace main; require marea.tuple; function f(a: sinteger32): boolean local x: marea.tuple.Tuple<string, sinteger32> = marea.tuple.Tuple<string, sinteger32>{ \"k\", a }; local y: marea.tuple.Tuple<string, sinteger32> = marea.tuple.Tuple<string, sinteger32>{ \"k\", 1 }; return x == y; end", {}) };

    ASSERT_TRUE(RESULT.failures.empty()) << RESULT.MAREA_failures();
}

TEST(MAREACgenString, AnOrderOfTwoStringsIsReported)
{
    GTEST_COUT << "Validating < of two strings is a diagnostic, as in the vm." << std::endl;

    EXPECT_EQ(MAREA_parityRejected("namespace main; function f(): boolean return \"a\" < \"b\"; end").count(MAREA_CGEN_DIAGNOSTIC_CODE_UNSUPPORTED_TYPE), 1U) << "A string has no order.";
}

TEST(MAREACgenString, AStringArgumentOfAHostCallGivesTheBytesTheVmGives)
{
    GTEST_COUT << "Validating a literal, a local and a returned string reach a MAREA_HOST_VALUE(string) function byte for byte." << std::endl;

    const MAREA_ParityHost HOST{ MAREA_parityHost() };

    const MAREA_ParityResult RESULT{ MAREA_parityCheck(MAREA_PARITY_HOST_PRELUDE + "function echo(s: string): string return s; end function f(): sinteger32 local s: string = \"a\\0\\t?\\xff\"; return host.text(s) + host.text(\"\") + host.text(echo(\"bc\")); end", {}, &HOST) };

    ASSERT_TRUE(RESULT.failures.empty()) << RESULT.MAREA_failures();

    EXPECT_EQ(MAREA_parityValue(RESULT.MAREA_outcome("f()")), 7) << "5 bytes, none and 2 bytes.";

    EXPECT_EQ(RESULT.MAREA_outcome("f()").log, (std::vector<std::int64_t>{ 5, 'a', 0, '\t', '?', 255, 0, 2, 'b', 'c' })) << "The host reads the decoded bytes, a NUL included.";
}

TEST(MAREACgenString, AHostCallThatGivesAStringIsReported)
{
    GTEST_COUT << "Validating a host call that gives a string is a diagnostic, as in the vm: no rule says who owns its text." << std::endl;

    const MAREA_ParityHost HOST{ MAREA_parityHost() };

    EXPECT_EQ(MAREA_parityRejected(MAREA_PARITY_HOST_PRELUDE + "function f() local s: string = host.label(); end", &HOST).count(MAREA_CGEN_DIAGNOSTIC_CODE_UNSUPPORTED_TYPE), 1U) << "A string result cannot cross.";
}
