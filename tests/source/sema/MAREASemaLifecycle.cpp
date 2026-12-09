// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "tests/dependencies.hpp"

#include "tests/MAREASemaHelpers.hpp"

namespace
{
    using Codes = std::vector<MAREA_Uinteger32>;

    constexpr MAREA_Uinteger32 CALLED_DIRECTLY{ MAREA_SEMA_DIAGNOSTIC_CODE_LIFECYCLE_OPERATOR_CALLED_DIRECTLY };
    constexpr MAREA_Uinteger32 NEEDS_CONCRETE_TYPE{ MAREA_SEMA_DIAGNOSTIC_CODE_LIFECYCLE_OPERATOR_NEEDS_CONCRETE_TYPE };
    constexpr MAREA_Uinteger32 BAD_SHAPE{ MAREA_SEMA_DIAGNOSTIC_CODE_LIFECYCLE_OPERATOR_BAD_SHAPE };
    constexpr MAREA_Uinteger32 OPERATOR_MISMATCH{ MAREA_SEMA_DIAGNOSTIC_CODE_OPERATOR_SIGNATURE_MISMATCH };
    constexpr MAREA_Uinteger32 UNDECLARED{ MAREA_SEMA_DIAGNOSTIC_CODE_UNDECLARED_NAME };
    constexpr MAREA_Uinteger32 DEFAULT_BEFORE_REQUIRED{ MAREA_SEMA_DIAGNOSTIC_CODE_DEFAULT_PARAMETER_BEFORE_REQUIRED };
    // INFO: operator on a free function is also a misplaced attribute by the placement matrix.
    constexpr MAREA_Uinteger32 MISPLACED{ MAREA_SEMA_DIAGNOSTIC_CODE_MISPLACED_ATTRIBUTE };

    const std::string POINT{ "structure Point x: sinteger32; end " };

    Codes MAREA_codesOf(const std::string &body)
    {
        MAREA_SemaFixture fixture([](const std::string &, const MAREA_AstNode **) { return MAREA_SEMA_IMPORT_RESULT_EXTERNAL; });

        if (fixture.MAREA_sema("namespace main; " + body) != MAREA_SEMA_EXCEPT_SUCCESS) {
            return { 0 };
        }

        return fixture.MAREA_semaCodes();
    }
} // namespace

TEST(MAREASemaLifecycle, WellFormedPairRaisesNothing)
{
    GTEST_COUT << "Validating a well formed construct and destroy pair raises nothing." << std::endl;

    EXPECT_TRUE(MAREA_codesOf(POINT + "implementation Point #[operator = \"construct\"] function make(x: sinteger32 = 0) end #[operator = \"destroy\"] function drop() end end").empty()) << "A defaulted construct and a bare destroy must raise nothing.";

    EXPECT_TRUE(MAREA_codesOf(POINT + "implementation Point #[operator = \"construct\"] function make() end end").empty()) << "A construct with no parameter must raise nothing.";

    EXPECT_TRUE(MAREA_codesOf("enum Color red; green; end implementation Color #[operator = \"destroy\"] function drop() end end").empty()) << "A destroy in the implementation of an enum must raise nothing.";
}

TEST(MAREASemaLifecycle, OtherOperatorsAreNotChecked)
{
    GTEST_COUT << "Validating other operators and plain functions keep any shape." << std::endl;

    EXPECT_TRUE(MAREA_codesOf(POINT + "implementation Point #[operator = \"+\"] function add(a: Point, b: Point): Point return copy a; end function area(a: Point): sinteger32 return 1; end end").empty()) << "A non lifecycle function must raise nothing.";
}

TEST(MAREASemaLifecycle, DestroyWithParameterIsBadShape)
{
    GTEST_COUT << "Validating a destroy with a parameter is a bad shape." << std::endl;

    EXPECT_EQ(MAREA_codesOf(POINT + "implementation Point #[operator = \"destroy\"] function drop(a: sinteger32) end end"), Codes{ BAD_SHAPE }) << "A destroy with a parameter must raise BAD_SHAPE.";
}

TEST(MAREASemaLifecycle, DestroyWithReturnIsBadShape)
{
    GTEST_COUT << "Validating a destroy with a return type is a bad shape." << std::endl;

    EXPECT_EQ(MAREA_codesOf(POINT + "implementation Point #[operator = \"destroy\"] function drop(): sinteger32 return 1; end end"), Codes{ BAD_SHAPE }) << "A destroy with a return type must raise BAD_SHAPE.";
}

TEST(MAREASemaLifecycle, ConstructWithReturnIsBadShape)
{
    GTEST_COUT << "Validating a construct with a return type is a bad shape." << std::endl;

    EXPECT_EQ(MAREA_codesOf(POINT + "implementation Point #[operator = \"construct\"] function make(): sinteger32 return 1; end end"), Codes{ BAD_SHAPE }) << "A construct with a return type must raise BAD_SHAPE.";
}

TEST(MAREASemaLifecycle, ConstructWithRequiredParameterIsBadShape)
{
    GTEST_COUT << "Validating a construct with a parameter that has no default is a bad shape." << std::endl;

    EXPECT_EQ(MAREA_codesOf(POINT + "implementation Point #[operator = \"construct\"] function make(x: sinteger32) end end"), Codes{ BAD_SHAPE }) << "A required parameter must raise BAD_SHAPE.";

    EXPECT_EQ(MAREA_codesOf(POINT + "implementation Point #[operator = \"construct\"] function make(x: sinteger32 = 1, y: sinteger32) end end"), (Codes{ BAD_SHAPE, DEFAULT_BEFORE_REQUIRED })) << "A required parameter after a defaulted one must raise BAD_SHAPE once.";
}

TEST(MAREASemaLifecycle, TwoShapeFaultsRaiseOnce)
{
    GTEST_COUT << "Validating a function with two shape faults raises one diagnostic." << std::endl;

    EXPECT_EQ(MAREA_codesOf(POINT + "implementation Point #[operator = \"construct\"] function make(x: sinteger32): sinteger32 return 1; end end"), Codes{ BAD_SHAPE }) << "One function must raise BAD_SHAPE once.";
}

TEST(MAREASemaLifecycle, TopLevelFunctionNeedsAnImplementation)
{
    GTEST_COUT << "Validating a lifecycle function outside an implementation is rejected." << std::endl;

    EXPECT_EQ(MAREA_codesOf("#[operator = \"construct\"] function make() end"), (Codes{ MISPLACED, NEEDS_CONCRETE_TYPE })) << "A top level construct must raise NEEDS_CONCRETE_TYPE.";

    EXPECT_EQ(MAREA_codesOf("#[operator = \"destroy\"] function drop() end"), (Codes{ MISPLACED, NEEDS_CONCRETE_TYPE })) << "A top level destroy must raise NEEDS_CONCRETE_TYPE.";
}

TEST(MAREASemaLifecycle, GenericImplementationIsRejected)
{
    GTEST_COUT << "Validating a lifecycle function of a generic implementation is rejected." << std::endl;

    EXPECT_EQ(MAREA_codesOf("structure Box<Item> inner: Item; end implementation<Item> Box<Item> #[operator = \"destroy\"] function drop() end end"), Codes{ NEEDS_CONCRETE_TYPE }) << "A generic implementation must raise NEEDS_CONCRETE_TYPE.";
}

TEST(MAREASemaLifecycle, GenericFunctionIsRejected)
{
    GTEST_COUT << "Validating a generic lifecycle function is rejected." << std::endl;

    EXPECT_EQ(MAREA_codesOf(POINT + "implementation Point #[operator = \"construct\"] function make<Item>() end end"), Codes{ NEEDS_CONCRETE_TYPE }) << "A generic function must raise NEEDS_CONCRETE_TYPE.";
}

TEST(MAREASemaLifecycle, WrongContainerIsRejected)
{
    GTEST_COUT << "Validating a lifecycle function of a type that is not a structure or an enum is rejected." << std::endl;

    EXPECT_EQ(MAREA_codesOf("type Id = sinteger32; implementation Id #[operator = \"destroy\"] function drop() end end"), Codes{ NEEDS_CONCRETE_TYPE }) << "An implementation of an alias must raise NEEDS_CONCRETE_TYPE.";
}

TEST(MAREASemaLifecycle, DirectCallByNameIsRejected)
{
    GTEST_COUT << "Validating a direct call of a lifecycle function by name is rejected." << std::endl;

    const std::string TYPE{ POINT + "implementation Point #[operator = \"construct\"] function make() end #[operator = \"destroy\"] function drop() end end " };

    EXPECT_EQ(MAREA_codesOf(TYPE + "function run() make(); end"), (Codes{ UNDECLARED, CALLED_DIRECTLY })) << "A call of construct by name must raise CALLED_DIRECTLY.";

    EXPECT_EQ(MAREA_codesOf(TYPE + "function run() drop(); end"), (Codes{ UNDECLARED, CALLED_DIRECTLY })) << "A call of destroy by name must raise CALLED_DIRECTLY.";

    EXPECT_EQ(MAREA_codesOf("#[operator = \"destroy\"] function drop() end function run() drop(); end"), (Codes{ MISPLACED, NEEDS_CONCRETE_TYPE, CALLED_DIRECTLY })) << "A call of a top level lifecycle function must raise CALLED_DIRECTLY.";
}

TEST(MAREASemaLifecycle, DirectCallByStaticFormIsRejected)
{
    GTEST_COUT << "Validating a direct call of a lifecycle function by the static form is rejected." << std::endl;

    const std::string TYPE{ POINT + "implementation Point #[operator = \"construct\"] function make() end #[operator = \"destroy\"] function drop() end end " };

    EXPECT_EQ(MAREA_codesOf(TYPE + "function run() Point.make(); end"), Codes{ CALLED_DIRECTLY }) << "Type.construct() must raise CALLED_DIRECTLY.";

    EXPECT_EQ(MAREA_codesOf(TYPE + "function run() Point.drop(); end"), Codes{ CALLED_DIRECTLY }) << "Type.destroy() must raise CALLED_DIRECTLY.";
}

TEST(MAREASemaLifecycle, DirectCallOnValueIsRejected)
{
    GTEST_COUT << "Validating a direct call of a lifecycle function on a value is rejected." << std::endl;

    const std::string TYPE{ POINT + "implementation Point #[operator = \"construct\"] function make() end #[operator = \"destroy\"] function drop() end end " };

    EXPECT_EQ(MAREA_codesOf(TYPE + "function run() local p: Point = Point{ x = 1 }; p.drop(); end"), Codes{ CALLED_DIRECTLY }) << "A destroy call on a local must raise CALLED_DIRECTLY once.";

    EXPECT_EQ(MAREA_codesOf(TYPE + "function run(p: Point) p.drop(); end"), Codes{ CALLED_DIRECTLY }) << "A destroy call on a parameter must raise CALLED_DIRECTLY.";

    EXPECT_EQ(MAREA_codesOf(POINT + "implementation Point #[operator = \"destroy\"] function drop() end function again(self: Point) self.drop(); end end"), Codes{ CALLED_DIRECTLY }) << "A destroy call on self typed as the type must raise CALLED_DIRECTLY.";

    EXPECT_EQ(MAREA_codesOf(TYPE + "function run(p: Point) p.make(); end"), Codes{ CALLED_DIRECTLY }) << "A construct call on a parameter must raise CALLED_DIRECTLY.";

    EXPECT_EQ(MAREA_codesOf(TYPE + "structure Box inner: Point; end function run(b: Box) b.inner.drop(); end"), Codes{ CALLED_DIRECTLY }) << "A destroy call on a field must raise CALLED_DIRECTLY.";
}

TEST(MAREASemaLifecycle, CallOnValueOfOtherMeaningIsNotRejected)
{
    GTEST_COUT << "Validating a call on a value that is no lifecycle call raises nothing." << std::endl;

    const std::string TYPE{ POINT + "implementation Point #[operator = \"destroy\"] function drop() end function area() end end structure Other y: sinteger32; end implementation Other function drop() end end " };

    EXPECT_TRUE(MAREA_codesOf(TYPE + "function run(p: Point) p.area(); end").empty()) << "A plain member on a value must raise nothing.";

    EXPECT_TRUE(MAREA_codesOf(TYPE + "function run(o: Other) o.drop(); end").empty()) << "A same-named plain member of another type must raise nothing.";

    EXPECT_TRUE(MAREA_codesOf(TYPE + "function run() local o: Other = Other{ y = 1 }; o.drop(); end").empty()) << "A same-named plain member on a local of another type must raise nothing.";

    EXPECT_TRUE(MAREA_codesOf(TYPE + "implementation Point function again(self: Self) self.drop(); end end").empty()) << "A receiver typed Self is a recorded gap and raises nothing.";

    for (const MAREA_Uinteger32 CODE : MAREA_codesOf(TYPE + "function run() local p: Point = Point{ x = 1 }; p.next().drop(); end")) {
        EXPECT_NE(CODE, CALLED_DIRECTLY) << "A receiver of unknown type is never guessed.";
    }
}

TEST(MAREASemaLifecycle, OrdinaryCallsAreNotRejected)
{
    GTEST_COUT << "Validating a call of an ordinary function or a hidden name is not rejected." << std::endl;

    const std::string TYPE{ POINT + "implementation Point #[operator = \"destroy\"] function drop() end function area() end end " };

    EXPECT_TRUE(MAREA_codesOf(TYPE + "function run() Point.area(); end").empty()) << "A call of a plain member must raise nothing.";

    EXPECT_TRUE(MAREA_codesOf(TYPE + "function drop() end function run() drop(); end").empty()) << "A top level function of the same name hides the member.";
}

TEST(MAREASemaLifecycle, OperatorSignatureOutsideTheTableIsRejected)
{
    GTEST_COUT << "Validating an operator function whose signature does not fit its operator is rejected." << std::endl;

    EXPECT_EQ(MAREA_codesOf(POINT + "implementation Point #[operator = \"+\"] function add(self: Point): sinteger32 return 1; end end"), Codes{ OPERATOR_MISMATCH }) << "A + with one parameter must raise OPERATOR_SIGNATURE_MISMATCH.";

    EXPECT_EQ(MAREA_codesOf(POINT + "implementation Point #[operator = \"+\"] function add(self: Point, a: Point, b: Point): Point return copy a; end end"), Codes{ OPERATOR_MISMATCH }) << "A + with three parameters must raise OPERATOR_SIGNATURE_MISMATCH.";

    EXPECT_EQ(MAREA_codesOf(POINT + "implementation Point #[operator = \"+\"] function add(self: Point, a: Point) end end"), Codes{ OPERATOR_MISMATCH }) << "A + without a result must raise OPERATOR_SIGNATURE_MISMATCH.";

    EXPECT_EQ(MAREA_codesOf(POINT + "implementation Point #[operator = \"+\"] function add(a: sinteger32, b: Point): Point return copy b; end end"), Codes{ OPERATOR_MISMATCH }) << "A + whose first parameter is not the type must raise OPERATOR_SIGNATURE_MISMATCH.";

    EXPECT_EQ(MAREA_codesOf(POINT + "implementation Point #[operator = \"==\"] function same(self: Point, other: Point): sinteger32 return 1; end end"), Codes{ OPERATOR_MISMATCH }) << "An == that does not return boolean must raise OPERATOR_SIGNATURE_MISMATCH.";

    EXPECT_EQ(MAREA_codesOf(POINT + "implementation Point #[operator = \"~\"] function flip(self: Point, other: Point): Point return copy self; end end"), Codes{ OPERATOR_MISMATCH }) << "A ~ with two parameters must raise OPERATOR_SIGNATURE_MISMATCH.";

    EXPECT_EQ(MAREA_codesOf(POINT + "implementation Point #[operator = \"[]\"] function at(self: Point): sinteger32 return 1; end end"), Codes{ OPERATOR_MISMATCH }) << "A [] with one parameter must raise OPERATOR_SIGNATURE_MISMATCH.";

    EXPECT_EQ(MAREA_codesOf(POINT + "implementation Point #[operator = \"+=\"] function grow(self: Point) end end"), Codes{ OPERATOR_MISMATCH }) << "A += with one parameter must raise OPERATOR_SIGNATURE_MISMATCH.";
}

TEST(MAREASemaLifecycle, OperatorSignatureInTheTableIsAccepted)
{
    GTEST_COUT << "Validating an operator function that fits its operator raises nothing." << std::endl;

    EXPECT_TRUE(MAREA_codesOf(POINT + "implementation Point #[operator = \"+\"] function add(self: Point, other: Point): Point return copy self; end #[operator = \"*\"] function scale(self: Point, factor: float64): Point return copy self; end end").empty()) << "The + and * shapes of the methods example must raise nothing.";

    EXPECT_TRUE(MAREA_codesOf(POINT + "implementation Point #[operator = \"-\"] function negate(self: Point): Point return copy self; end #[operator = \"-\"] function subtract(self: Point, other: Point): Point return copy self; end end").empty()) << "A - with one and with two parameters must raise nothing.";

    EXPECT_TRUE(MAREA_codesOf(POINT + "implementation Point #[operator = \"==\"] function same(self: Point, other: Point): boolean return true; end #[operator = \"[]\"] function at(self: Point, index: sinteger32): sinteger32 return 1; end #[operator = \"+=\"] function grow(self: Point, other: Point) end end").empty()) << "A boolean ==, a [] with an index and a += must raise nothing.";
}

TEST(MAREASemaLifecycle, DirectCallThroughParenthesesIsRejected)
{
    GTEST_COUT << "Validating parentheses around the receiver do not hide a direct lifecycle call." << std::endl;

    const std::string HEAD{ POINT + "implementation Point #[operator = \"destroy\"] function drop() end end " };

    EXPECT_EQ(MAREA_codesOf(HEAD + "function f() (Point).drop(); end"), Codes{ CALLED_DIRECTLY }) << "A destroy called on a parenthesized type name must raise the direct call code.";
}

TEST(MAREASemaLifecycle, DirectCallWithAParenthesizedCalleeIsRejected)
{
    GTEST_COUT << "Validating parentheses around the callee do not hide a direct lifecycle call." << std::endl;

    const std::string HEAD{ POINT + "implementation Point #[operator = \"destroy\"] function drop() end end " };

    EXPECT_EQ(MAREA_codesOf(HEAD + "function f() (Point.drop)(); end"), Codes{ CALLED_DIRECTLY }) << "A parenthesized destroy callee must raise the direct call code.";
}

TEST(MAREASemaLifecycle, DirectCallOnAConstantIsRejected)
{
    GTEST_COUT << "Validating a destroy called on a file constant is a direct call." << std::endl;

    const std::string HEAD{ POINT + "implementation Point #[operator = \"destroy\"] function drop() end end constant ORIGIN: Point = Point{ x = 1 }; " };

    EXPECT_EQ(MAREA_codesOf(HEAD + "function f() ORIGIN.drop(); end"), Codes{ CALLED_DIRECTLY }) << "A destroy called on a constant must raise the direct call code.";
}
