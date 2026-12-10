// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "tests/dependencies.hpp"

#include "tests/MAREAIrHelpers.hpp"
#include "tests/MAREAMallocFault.hpp"

#if MAREA_TESTS_CAN_FAIL_MALLOC

namespace
{

    // Lowers source once for each malloc call that lowering makes, with that one call failing.
    void MAREA_sweep(const std::string &source)
    {
        MAREA_IrFixture fixture{ [](const std::string &, const MAREA_AstNode **) { return MAREA_SEMA_IMPORT_RESULT_EXTERNAL; } };

        ASSERT_EQ(fixture.MAREA_lower(source), MAREA_IR_EXCEPT_SUCCESS) << "The source must lower with memory: " << source;

        for (long call{ 1 }; call < 10000; ++call) {
            MAREA_Arena *arena{ nullptr };
            MAREA_IrContext *context{ nullptr };
            const MAREA_IrNode *module{ nullptr };

            ASSERT_EQ(MAREA_ArenaCreate(MAREA_INTEGER_SIZE(1), &arena), MAREA_ARENA_EXCEPT_SUCCESS) << "The arena must be created.";

            ASSERT_EQ(MAREA_IrContextCreate(arena, fixture.sema.parser.lexer.sink, &context), MAREA_IR_EXCEPT_SUCCESS) << "The context must be created.";

            MAREA_failMallocCall(call);

            const MAREA_IrExcept RESULT{ MAREA_IrLowerCompilationUnit(context, fixture.typedRoot, &module) };

            MAREA_failMallocCall(0);

            MAREA_ArenaDestroy(arena);

            if (!MAREA_mallocCallFailed()) {
                EXPECT_EQ(RESULT, MAREA_IR_EXCEPT_SUCCESS) << "Lowering with memory must succeed.";

                return;
            }

            ASSERT_EQ(RESULT, MAREA_IR_EXCEPT_ERROR_OUT_OF_MEMORY) << "A failed malloc number " << call << " must not be lost: " << source;
        }

        FAIL() << "The sweep did not reach the last malloc call.";
    }

} // namespace

TEST(MAREAIrOutOfMemory, StaticReceiverThroughAnAliasOfADottedNameReportsOutOfMemory)
{
    GTEST_COUT << "Validating every failed allocation of a static call through a local alias is reported." << std::endl;

    MAREA_sweep("namespace main; require types.structures as ts; type Shape = ts.Shape; function run() Shape.make(); end");
}

TEST(MAREAIrOutOfMemory, RenamedLocalsAndFilledDefaultsReportOutOfMemory)
{
    GTEST_COUT << "Validating every failed allocation of the renamed locals, the do while and a default with Self is reported." << std::endl;

    MAREA_sweep("namespace main; structure Box x: sinteger32; end implementation Box #[operator = \"destroy\"] function drop() end function make(): sinteger32 return 1; end function take(v: sinteger32 = Self.make()) end end "
                "function run(flag: boolean) local a: Box = Box(); for i in 0 .. 3 do local a: Box = Box(); Box.take(); do local flag: boolean = false; if flag then continue; end while flag end end end");
}

#else

TEST(MAREAIrOutOfMemory, NeedsAFailingMalloc)
{
    GTEST_COUT << "Validating nothing here: this platform cannot make malloc fail." << std::endl;

    GTEST_SKIP() << "A failing malloc is only available on glibc.";
}

#endif
