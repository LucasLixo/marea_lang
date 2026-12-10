// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "tests/dependencies.hpp"

#include "tests/MAREAIrHelpers.hpp"

namespace
{
    const std::string MAREA_SELF_PRELUDE{ "namespace main; structure Point x: sinteger32; end implementation Point #[operator = \"construct\"] function init(x: sinteger32 = 0) end function make(): Point return Point{ x = 1 }; end " };

    bool MAREA_mentionsSelf(const MAREA_IrNode *node)
    {
        const std::string RESOLVED{ (MAREA_IrNodeGetResolvedType(node) == nullptr) ? std::string() : std::string(MAREA_IrNodeGetResolvedType(node), MAREA_IrNodeGetResolvedTypeLength(node)) };

        if ((MAREA_irText(node) == "Self") || (MAREA_irTypeName(node) == "Self") || (RESOLVED.find("Self") != std::string::npos)) {
            return true;
        }

        for (MAREA_IntegerSize index{ 0 }; index < MAREA_IrNodeGetChildCount(node); ++index) {
            if (MAREA_mentionsSelf(MAREA_irChild(node, index))) {
                return true;
            }
        }

        return false;
    }

    std::string MAREA_callerOf(const std::string &members, const std::string &rest)
    {
        MAREA_IrFixture fixture;

        if (fixture.MAREA_lower(MAREA_SELF_PRELUDE + members + " end " + rest) != MAREA_IR_EXCEPT_SUCCESS) {
            return "<lower failed>";
        }

        const MAREA_IrNode *run{ MAREA_irChild(fixture.module, MAREA_IrNodeGetChildCount(fixture.module) - 1) };

        return MAREA_mentionsSelf(run) ? "<Self in the caller> " + MAREA_irRender(run) : MAREA_irRender(run);
    }

    std::string MAREA_callerOfDefault(const std::string &value)
    {
        return MAREA_callerOf("function take(v: Point = " + value + ") end", "function run() Point.take(); end");
    }

    std::string MAREA_runWithArgument(const std::string &argument)
    {
        return "(FUNCTION_DECLARATION run (PARAMETER_LIST) (BLOCK (EXPRESSION_STATEMENT (CALL_EXPRESSION (MEMBER_ACCESS (IDENTIFIER Point) (IDENTIFIER take)) (ARGUMENT_LIST " + argument + ")))))";
    }
} // namespace

TEST(MAREAIrSelfDefaults, StaticCallThroughSelfNamesTheTypeInTheCaller)
{
    GTEST_COUT << "Validating a default Self.make() filled outside the implementation names the type." << std::endl;

    EXPECT_EQ(MAREA_callerOfDefault("Self.make()"), MAREA_runWithArgument("(CALL_EXPRESSION (MEMBER_ACCESS (IDENTIFIER Point) (IDENTIFIER make)) (ARGUMENT_LIST))")) << "The caller has no Self.";
}

TEST(MAREAIrSelfDefaults, ConstructCallThroughSelfIsAConstructCallOfTheType)
{
    GTEST_COUT << "Validating a default Self(2) filled outside the implementation constructs the type." << std::endl;

    EXPECT_EQ(MAREA_callerOfDefault("Self(2)"), MAREA_runWithArgument("(CONSTRUCT_CALL :Point (ARGUMENT_LIST (INTEGER_LITERAL 2)))")) << "The caller has no Self.";
}

TEST(MAREAIrSelfDefaults, LiteralOfSelfIsALiteralOfTheTypeAndRunsItsConstruct)
{
    GTEST_COUT << "Validating a default Self{ x = 1 } filled outside the implementation builds the type and runs construct." << std::endl;

    EXPECT_EQ(MAREA_callerOfDefault("Self{ x = 1 }"), MAREA_runWithArgument("(CONSTRUCT_CALL :Point (ARGUMENT_LIST (INTEGER_LITERAL 0)) (LITERAL_VALUE :Point (FIELD_ENTRY x (INTEGER_LITERAL 1))))")) << "The caller has no Self.";
}

TEST(MAREAIrSelfDefaults, DefaultFilledInAnotherImplementationNamesTheTypeThatDeclaresIt)
{
    GTEST_COUT << "Validating Self in a default means the type of its function, not the type of the caller." << std::endl;

    MAREA_IrFixture fixture;

    ASSERT_EQ(fixture.MAREA_lower(MAREA_SELF_PRELUDE + "function take(v: Point = Self.make()) end end structure Other y: sinteger32; end implementation Other function use() Point.take(); end end"), MAREA_IR_EXCEPT_SUCCESS) << "The source must lower.";

    const MAREA_IrNode *use{ MAREA_irChild(fixture.module, MAREA_IrNodeGetChildCount(fixture.module) - 1) };

    EXPECT_NE(MAREA_irRender(use).find("(MEMBER_ACCESS (IDENTIFIER Point) (IDENTIFIER make))"), std::string::npos) << MAREA_irRender(use);

    EXPECT_FALSE(MAREA_mentionsSelf(use)) << MAREA_irRender(use);
}

TEST(MAREAIrSelfDefaults, ResolvedTypeThatHoldsSelfAsAnArgumentNamesTheType)
{
    GTEST_COUT << "Validating a Self inside the type arguments of a default does not reach the caller." << std::endl;

    MAREA_IrFixture fixture;

    ASSERT_EQ(fixture.MAREA_lower("namespace main; require demo.vector; structure Point x: sinteger32; end structure SelfPoint x: sinteger32; end implementation Point function take(v: demo.vector<Self> = demo.vector<Self>{}) end function pair(v: demo.table<SelfPoint, Self> = demo.table<SelfPoint, Self>{}) end end function run() Point.take(); Point.pair(); end"),
              MAREA_IR_EXCEPT_SUCCESS)
        << "The source must lower.";

    const MAREA_IrNode *block{ MAREA_irChild(MAREA_irChild(fixture.module, MAREA_IrNodeGetChildCount(fixture.module) - 1), 1) };

    const std::vector<std::string> EXPECTED{ "demo.vector<Point>", "demo.table<SelfPoint,Point>" };

    ASSERT_EQ(MAREA_IrNodeGetChildCount(block), EXPECTED.size()) << "The caller has one statement for each call.";

    for (std::size_t index{ 0 }; index < EXPECTED.size(); ++index) {
        const MAREA_IrNode *call{ MAREA_irChild(MAREA_irChild(block, index), 0) };

        const MAREA_IrNode *value{ MAREA_irChild(MAREA_irChild(call, 1), 0) };

        EXPECT_EQ(std::string(MAREA_IrNodeGetResolvedType(value), MAREA_IrNodeGetResolvedTypeLength(value)), EXPECTED[index]) << "The default has the type that Self stands for.";
    }
}
