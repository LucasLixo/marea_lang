// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "tests/dependencies.hpp"

#include "tests/MAREAIrHelpers.hpp"

namespace
{
    const std::string MAREA_SHADOW_PRELUDE{ "structure Box x: sinteger32; end implementation Box #[operator = \"destroy\"] function drop() end end function sink(value: Box) end " };

    void MAREA_collectDestroyed(const MAREA_IrNode *node, std::vector<std::string> &names)
    {
        if (MAREA_IrNodeGetKind(node) == MAREA_IR_KIND_DESTROY_CALL) {
            names.push_back(MAREA_irText(MAREA_irChild(node, 0)));
        }

        for (MAREA_IntegerSize index{ 0 }; index < MAREA_IrNodeGetChildCount(node); ++index) {
            MAREA_collectDestroyed(MAREA_irChild(node, index), names);
        }
    }

    // The last function of the module, which is run, after the source is lowered.
    const MAREA_IrNode *MAREA_lowerRun(const std::string &source, MAREA_IrFixture &fixture)
    {
        if (fixture.MAREA_lower("namespace main; " + source) != MAREA_IR_EXCEPT_SUCCESS) {
            return nullptr;
        }

        return MAREA_irChild(fixture.module, MAREA_IrNodeGetChildCount(fixture.module) - 1);
    }

    std::vector<std::string> MAREA_destroyedBy(const std::string &body)
    {
        MAREA_IrFixture fixture;

        const MAREA_IrNode *function{ MAREA_lowerRun(MAREA_SHADOW_PRELUDE + "function run(flag: boolean) " + body + " end", fixture) };

        std::vector<std::string> names;

        if (function != nullptr) {
            MAREA_collectDestroyed(function, names);
        }

        return names;
    }

    std::string MAREA_renderRun(const std::string &source)
    {
        MAREA_IrFixture fixture;

        const MAREA_IrNode *function{ MAREA_lowerRun(source, fixture) };

        return (function == nullptr) ? "<lower failed>" : MAREA_irRender(function);
    }
} // namespace

TEST(MAREAIrShadowing, ReturnInABlockThatRedeclaresADestructibleDestroysEachLocalOnce)
{
    GTEST_COUT << "Validating an early return destroys the inner local and the outer one, each by its own name." << std::endl;

    EXPECT_EQ(MAREA_destroyedBy("local a: Box = Box(); if flag then local a: Box = Box(); return; end"), (std::vector<std::string>{ "$shadow0_a", "a", "a" })) << "The inner local is destroyed first, then the outer one, then the outer one at the end.";
}

TEST(MAREAIrShadowing, BreakInABlockThatRedeclaresADestructibleDestroysTheInnerLocal)
{
    GTEST_COUT << "Validating a break destroys the inner local and keeps the outer one for the end of the function." << std::endl;

    EXPECT_EQ(MAREA_destroyedBy("local a: Box = Box(); while flag do local a: Box = Box(); break; end"), (std::vector<std::string>{ "$shadow0_a", "a" })) << "The loop destroys only its own local.";
}

TEST(MAREAIrShadowing, MoveOfTheInnerLocalKeepsTheDestroyOfTheOuterOne)
{
    GTEST_COUT << "Validating a move of the inner local does not stop the destroy of the outer one." << std::endl;

    EXPECT_EQ(MAREA_destroyedBy("local a: Box = Box(); if flag then local a: Box = Box(); sink(move a); end"), (std::vector<std::string>{ "a" })) << "Only the outer local is destroyed.";
}

TEST(MAREAIrShadowing, EveryDeclarationOfARepeatedNameGetsItsOwnName)
{
    GTEST_COUT << "Validating each nested declaration has its own ir name and each read follows it." << std::endl;

    EXPECT_EQ(MAREA_renderRun("function run(a: sinteger32) if a > 0 then local b: sinteger32 = a; if b > 0 then local a: sinteger32 = b; a += 1; end end if a > 1 then local a: sinteger32 = 2; a += 1; end a += 1; end"),
              "(FUNCTION_DECLARATION run (PARAMETER_LIST (PARAMETER a :sinteger32)) (BLOCK (IF_STATEMENT (BINARY_EXPRESSION op=GREATER (IDENTIFIER a) (INTEGER_LITERAL 0)) (BLOCK (LOCAL_DECLARATION b :sinteger32 (IDENTIFIER a)) (IF_STATEMENT (BINARY_EXPRESSION op=GREATER (IDENTIFIER b) (INTEGER_LITERAL 0)) (BLOCK (LOCAL_DECLARATION $shadow0_a :sinteger32 (IDENTIFIER b)) (ASSIGNMENT op=PLUS_EQUAL (IDENTIFIER $shadow0_a) (INTEGER_LITERAL 1)))))) (IF_STATEMENT (BINARY_EXPRESSION op=GREATER (IDENTIFIER a) (INTEGER_LITERAL 1)) (BLOCK (LOCAL_DECLARATION $shadow1_a :sinteger32 (INTEGER_LITERAL 2)) (ASSIGNMENT op=PLUS_EQUAL (IDENTIFIER $shadow1_a) (INTEGER_LITERAL 1)))) (ASSIGNMENT op=PLUS_EQUAL (IDENTIFIER a) (INTEGER_LITERAL 1))))")
        << "A read after the inner block names the outer declaration again.";
}

TEST(MAREAIrShadowing, SiblingBlocksKeepTheSourceName)
{
    GTEST_COUT << "Validating two sibling blocks that declare the same name are not renamed." << std::endl;

    EXPECT_EQ(MAREA_renderRun("function run(flag: boolean) if flag then local a: sinteger32 = 1; end if flag then local a: sinteger32 = 2; end local a: sinteger32 = 3; end").find("$shadow"), std::string::npos) << "No declaration hides another one.";
}

TEST(MAREAIrShadowing, LoopBindersThatRepeatANameAreRenamedWithTheirReads)
{
    GTEST_COUT << "Validating a for range variable that repeats an outer name is renamed in the loop and its step." << std::endl;

    const std::string RENDERED{ MAREA_renderRun("function run() local i: sinteger32 = 9; if i > 0 then for i in 0 .. 3 do local t: sinteger32 = i; continue; end end i += 1; end") };

    EXPECT_NE(RENDERED.find("(LOCAL_DECLARATION $shadow0_i :sinteger32 flags=1 (INTEGER_LITERAL 0))"), std::string::npos) << RENDERED;

    EXPECT_NE(RENDERED.find("(LOCAL_DECLARATION t :sinteger32 (IDENTIFIER $shadow0_i))"), std::string::npos) << RENDERED;

std::size_t outerReads{ 0 };

    for (std::size_t at{ RENDERED.find("(IDENTIFIER i)") }; at != std::string::npos; at = RENDERED.find("(IDENTIFIER i)", at + 1)) {
        ++outerReads;
    }

    EXPECT_EQ(outerReads, 2U) << "Only the test of the branch and the last statement read the outer name: " << RENDERED;
}

TEST(MAREAIrShadowing, ContinueOfADoWhileReadsTheOuterNameNotTheBodyLocal)
{
    GTEST_COUT << "Validating the test that a continue gets reads the outer name when the body declares it again." << std::endl;

    const std::string RENDERED{ MAREA_renderRun("function run(flag: boolean) local x: sinteger32 = 0; do local x: sinteger32 = 7; if flag then continue; end while x < 3 end end") };

    EXPECT_NE(RENDERED.find("(LOCAL_DECLARATION $shadow0_x :sinteger32 (INTEGER_LITERAL 7))"), std::string::npos) << RENDERED;

    EXPECT_NE(RENDERED.find("(BINARY_EXPRESSION op=LESS (IDENTIFIER x) (INTEGER_LITERAL 3))"), std::string::npos) << RENDERED;

    EXPECT_EQ(RENDERED.find("op=LESS (IDENTIFIER $shadow0_x)"), std::string::npos) << RENDERED;
}

TEST(MAREAIrShadowing, DoWhileBodyLocalThatRepeatsAModuleConstantIsRenamed)
{
    GTEST_COUT << "Validating the condition of a do while reads a module constant that the body declares again." << std::endl;

    const std::string RENDERED{ MAREA_renderRun("constant limit: sinteger32 = 3; function run(flag: boolean) local i: sinteger32 = 0; do local limit: sinteger32 = 0; i += 1; if flag then continue; end while i < limit end end") };

    EXPECT_NE(RENDERED.find("(LOCAL_DECLARATION $shadow0_limit :sinteger32 (INTEGER_LITERAL 0))"), std::string::npos) << RENDERED;
}

TEST(MAREAIrShadowing, DoWhileBodyReadsAnImportAliasThatTheConditionAlsoReads)
{
    GTEST_COUT << "Validating a name of the condition that is an import alias still lowers to the original in the body." << std::endl;

    MAREA_IrFixture fixture{ [](const std::string &, const MAREA_AstNode **) { return MAREA_SEMA_IMPORT_RESULT_EXTERNAL; } };

    ASSERT_EQ(fixture.MAREA_lower("namespace main; import collections.limits { MAX as LIMIT }; function run() local x: sinteger32 = 0; do x = LIMIT; while x < LIMIT end end"), MAREA_IR_EXCEPT_SUCCESS) << "The source must lower.";

    const std::string RENDERED{ MAREA_irRender(MAREA_irChild(fixture.module, MAREA_IrNodeGetChildCount(fixture.module) - 1)) };

    EXPECT_EQ(RENDERED.find("(IDENTIFIER LIMIT)"), std::string::npos) << "No read keeps the alias: " << RENDERED;
}
