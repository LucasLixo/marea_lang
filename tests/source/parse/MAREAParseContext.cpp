// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "tests/dependencies.hpp"

#include "tests/MAREAParseHelpers.hpp"

#include "marea/internal/lex/MAREALexInternal.h"

// INFO: gcc defines __SANITIZE_ADDRESS__ under the address sanitizer, and clang tells it through __has_feature only.
#if defined(__SANITIZE_ADDRESS__)
    #define MAREA_G_ADDRESS_SANITIZER 1
#elif defined(__has_feature)
    #if __has_feature(address_sanitizer)
        #define MAREA_G_ADDRESS_SANITIZER 1
    #endif
#endif

#if defined(__linux__) && !defined(MAREA_G_ADDRESS_SANITIZER)
    #include <sys/resource.h>
    #include <unistd.h>

    #include <fstream>

namespace
{
    constexpr MAREA_IntegerSize CHUNK_SIZE{ MAREA_INTEGER_SIZE(64) * 1024 * 1024 };

    rlim_t MAREA_addressSpaceInUse()
    {
        std::ifstream statm{ "/proc/self/statm" };

        rlim_t pages{ 0 };

        statm >> pages;

        return pages * static_cast<rlim_t>(sysconf(_SC_PAGESIZE));
    }

    void MAREA_exhaust(MAREA_Arena *arena)
    {
        for (MAREA_IntegerSize size{ CHUNK_SIZE }; size > 0; size /= 2) {
            MAREA_Null memory{ nullptr };

            while (MAREA_ArenaAllocate(arena, size, MAREA_INTEGER_SIZE(1), &memory) == MAREA_ARENA_EXCEPT_SUCCESS) {
            }
        }
    }
} // namespace

TEST(MAREAParseContext, ParseReportsOutOfMemoryWhenTheSinkCannotTakeADiagnostic)
{
    GTEST_COUT << "Validating a parse whose diagnostic is lost to a full sink arena does not report success." << std::endl;

    MAREA_Arena *treeArena{ nullptr };

    ASSERT_EQ(MAREA_ArenaCreate(CHUNK_SIZE, &treeArena), MAREA_ARENA_EXCEPT_SUCCESS) << "The tree arena must be created.";

    MAREA_Arena *sinkArena{ nullptr };

    ASSERT_EQ(MAREA_ArenaCreate(CHUNK_SIZE, &sinkArena), MAREA_ARENA_EXCEPT_SUCCESS) << "The sink arena must be created.";

    MAREA_DiagnosticSink *sink{ nullptr };

    ASSERT_EQ(MAREA_DiagnosticSinkCreate(sinkArena, &sink), MAREA_DIAGNOSTIC_EXCEPT_SUCCESS) << "The sink must be created.";

    MAREA_LexContext *lexContext{ nullptr };

    ASSERT_EQ(MAREA_LexContextCreate(treeArena, sink, &lexContext), MAREA_LEX_EXCEPT_SUCCESS) << "The lex context must be created.";

    MAREA_TokenList *list{ nullptr };

    ASSERT_EQ(MAREA_LexTokenize(lexContext, "", MAREA_INTEGER_SIZE(0), &list), MAREA_LEX_EXCEPT_SUCCESS) << "An empty source must lex.";

    MAREA_ParseContext *context{ nullptr };

    ASSERT_EQ(MAREA_ParseContextCreate(treeArena, sink, &context), MAREA_PARSE_EXCEPT_SUCCESS) << "The parse context must be created.";

    rlimit before{};

    ASSERT_EQ(getrlimit(RLIMIT_AS, &before), 0) << "The address space limit must be readable.";

    rlimit tight{ before };

    tight.rlim_cur = MAREA_addressSpaceInUse() + static_cast<rlim_t>(CHUNK_SIZE / 4);

    ASSERT_EQ(setrlimit(RLIMIT_AS, &tight), 0) << "The address space limit must be lowered.";

    MAREA_exhaust(sinkArena);

    const MAREA_AstNode *root{ nullptr };

    const MAREA_ParseExcept RESULT{ MAREA_ParseCompilationUnit(context, list, &root) };

    ASSERT_EQ(setrlimit(RLIMIT_AS, &before), 0) << "The address space limit must be restored.";

    EXPECT_EQ(MAREA_DiagnosticSinkGetCount(sink), MAREA_INTEGER_SIZE(0)) << "The sink could not take the missing namespace diagnostic.";

    EXPECT_EQ(RESULT, MAREA_PARSE_EXCEPT_ERROR_OUT_OF_MEMORY) << "A lost diagnostic is an out of memory failure.";

    MAREA_ArenaDestroy(sinkArena);

    MAREA_ArenaDestroy(treeArena);
}
#endif

TEST(MAREAParseContext, CreateRejectsNullArguments)
{
    GTEST_COUT << "Validating MAREA_ParseContextCreate rejects null arguments." << std::endl;

    MAREA_Arena *arena{ nullptr };

    ASSERT_EQ(MAREA_ArenaCreate(MAREA_INTEGER_SIZE(0), &arena), MAREA_ARENA_EXCEPT_SUCCESS) << "The arena must be created.";

    MAREA_DiagnosticSink *sink{ nullptr };

    ASSERT_EQ(MAREA_DiagnosticSinkCreate(arena, &sink), MAREA_DIAGNOSTIC_EXCEPT_SUCCESS) << "The sink must be created.";

    MAREA_ParseContext *context{ nullptr };

    EXPECT_EQ(MAREA_ParseContextCreate(nullptr, sink, &context), MAREA_PARSE_EXCEPT_ERROR_NULL_POINTER) << "A null arena must be rejected.";

    EXPECT_EQ(MAREA_ParseContextCreate(arena, nullptr, &context), MAREA_PARSE_EXCEPT_ERROR_NULL_POINTER) << "A null sink must be rejected.";

    EXPECT_EQ(MAREA_ParseContextCreate(arena, sink, nullptr), MAREA_PARSE_EXCEPT_ERROR_NULL_POINTER) << "A null out pointer must be rejected.";

    MAREA_ArenaDestroy(arena);
}

TEST(MAREAParseContext, GettersReturnWhatWasGiven)
{
    GTEST_COUT << "Validating the context getters return the arena and the sink it was created with." << std::endl;

    MAREA_ParseFixture fixture;

    ASSERT_NE(fixture.context, nullptr) << "The fixture must create a context.";

    EXPECT_EQ(MAREA_ParseContextGetArena(fixture.context), fixture.lexer.arena) << "The arena must be the one given.";

    EXPECT_EQ(MAREA_ParseContextGetDiagnostics(fixture.context), fixture.lexer.sink) << "The sink must be the one given.";
}

TEST(MAREAParseContext, GettersOnNullReturnNull)
{
    GTEST_COUT << "Validating the context getters accept null." << std::endl;

    EXPECT_EQ(MAREA_ParseContextGetArena(nullptr), nullptr) << "A null context has no arena.";

    EXPECT_EQ(MAREA_ParseContextGetDiagnostics(nullptr), nullptr) << "A null context has no sink.";
}

TEST(MAREAParseContext, ParseRejectsATokenListWithNoToken)
{
    GTEST_COUT << "Validating a token list with no token, which only the internal API can make, is refused." << std::endl;

    MAREA_ParseFixture fixture;

    const MAREA_TokenList list{};

    const MAREA_AstNode *root{ nullptr };

    EXPECT_EQ(MAREA_ParseCompilationUnit(fixture.context, &list, &root), MAREA_PARSE_EXCEPT_ERROR_NULL_POINTER) << "A list with no token must be refused.";

    EXPECT_EQ(root, nullptr) << "No tree is given back.";
}

TEST(MAREAParseContext, ParseRejectsNullArguments)
{
    GTEST_COUT << "Validating MAREA_ParseCompilationUnit rejects null arguments." << std::endl;

    MAREA_ParseFixture fixture;

    ASSERT_EQ(fixture.lexer.MAREA_lex("namespace main;"), MAREA_LEX_EXCEPT_SUCCESS) << "Lexing must succeed.";

    const MAREA_AstNode *root{ nullptr };

    EXPECT_EQ(MAREA_ParseCompilationUnit(nullptr, fixture.lexer.list, &root), MAREA_PARSE_EXCEPT_ERROR_NULL_POINTER) << "A null context must be rejected.";

    EXPECT_EQ(MAREA_ParseCompilationUnit(fixture.context, nullptr, &root), MAREA_PARSE_EXCEPT_ERROR_NULL_POINTER) << "A null list must be rejected.";

    EXPECT_EQ(MAREA_ParseCompilationUnit(fixture.context, fixture.lexer.list, nullptr), MAREA_PARSE_EXCEPT_ERROR_NULL_POINTER) << "A null out pointer must be rejected.";
}
