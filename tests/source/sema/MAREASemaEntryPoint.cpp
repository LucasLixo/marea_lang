// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "tests/dependencies.hpp"

#include "tests/MAREASemaHelpers.hpp"

namespace
{
    using Codes = std::vector<MAREA_Uinteger32>;

    Codes MAREA_codesOf(const std::string &source, const std::string &path = "main.marea")
    {
        MAREA_SemaFixture fixture([](const std::string &, const MAREA_AstNode **) { return MAREA_SEMA_IMPORT_RESULT_EXTERNAL; });

        if (fixture.MAREA_sema(source, path) != MAREA_SEMA_EXCEPT_SUCCESS) {
            return { 0 };
        }

        return fixture.MAREA_semaCodes();
    }

    const Codes INVALID = { MAREA_SEMA_DIAGNOSTIC_CODE_INVALID_ENTRY_POINT };
} // namespace

TEST(MAREASemaEntryPoint, MainWithoutParameterIsAccepted)
{
    GTEST_COUT << "Validating the two entry point signatures raise nothing." << std::endl;

    EXPECT_TRUE(MAREA_codesOf("namespace main; function main(): sinteger32 return 0; end").empty()) << "An exit code result must raise nothing.";

    EXPECT_TRUE(MAREA_codesOf("namespace main; function main() end").empty()) << "No result must raise nothing.";

    EXPECT_TRUE(MAREA_codesOf("namespace main; type Code = sinteger32; function main(): Code return 0; end").empty()) << "An alias of sinteger32 must raise nothing.";

    EXPECT_TRUE(MAREA_codesOf("namespace tools.runner; function main(): sinteger32 return 0; end", "tools/runner.marea").empty()) << "Another namespace must raise nothing.";
}

TEST(MAREASemaEntryPoint, MainWithParameterIsRejected)
{
    GTEST_COUT << "Validating a main with a parameter raises the entry point code." << std::endl;

    EXPECT_EQ(MAREA_codesOf("namespace main; function main(a: sinteger32): sinteger32 return a; end"), INVALID) << "One parameter must be rejected.";

    EXPECT_EQ(MAREA_codesOf("namespace main; require c.array; function main(arguments: c.array<string>) end"), INVALID) << "An argument array must be rejected.";

    EXPECT_EQ(MAREA_codesOf("namespace tools.runner; function main(x: sinteger32) end", "tools/runner.marea"), INVALID) << "Every namespace must be checked.";
}

TEST(MAREASemaEntryPoint, MainWithOtherResultIsRejected)
{
    GTEST_COUT << "Validating a main with another result type raises the entry point code." << std::endl;

    EXPECT_EQ(MAREA_codesOf("namespace main; function main(): float32 return 0.0; end"), INVALID) << "A float result must be rejected.";

    EXPECT_EQ(MAREA_codesOf("namespace main; function main(): sinteger64 return 0; end"), INVALID) << "A wider integer result must be rejected.";

    EXPECT_EQ(MAREA_codesOf("namespace main; function main(): boolean return true; end"), INVALID) << "A boolean result must be rejected.";
}

TEST(MAREASemaEntryPoint, GenericMainIsRejected)
{
    GTEST_COUT << "Validating a generic main raises the entry point code." << std::endl;

    EXPECT_EQ(MAREA_codesOf("namespace main; function main<T>() end"), INVALID) << "A generic main has no instance to run.";
}

TEST(MAREASemaEntryPoint, NamespaceWithoutMainIsAccepted)
{
    GTEST_COUT << "Validating a main namespace with no main function raises nothing." << std::endl;

    EXPECT_TRUE(MAREA_codesOf("namespace main; function helper() end").empty()) << "A missing main must raise nothing.";
}

TEST(MAREASemaEntryPoint, OtherFunctionsAndMethodsAreNotChecked)
{
    GTEST_COUT << "Validating only the top-level function named main is checked." << std::endl;

    EXPECT_TRUE(MAREA_codesOf("namespace main; function other(x: sinteger32): boolean return true; end").empty()) << "Another function must raise nothing.";

    EXPECT_TRUE(MAREA_codesOf("namespace main; structure Point x: sinteger32; end implementation Point function main(self: Point): sinteger32 return self.x; end end").empty()) << "A method is not the entry point.";
}
