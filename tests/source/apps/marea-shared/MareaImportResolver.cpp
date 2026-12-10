// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "tests/dependencies.hpp"

#include <cstdio>
#include <cstring>
#include <string>

#include "MareaImportResolver.h"

namespace
{
    class MareaImportResolverTest : public ::testing::Test
    {
      protected:
        void SetUp() override
        {
            ASSERT_EQ(MAREA_ArenaCreate(0, &arena), MAREA_ARENA_EXCEPT_SUCCESS);
            ASSERT_EQ(MAREA_DiagnosticSinkCreate(arena, &sink), MAREA_DIAGNOSTIC_EXCEPT_SUCCESS);
        }

        void TearDown() override { MAREA_ArenaDestroy(arena); }

        MAREA_Arena *arena{ nullptr };
        MAREA_DiagnosticSink *sink{ nullptr };
    };
} // namespace

TEST_F(MareaImportResolverTest, FindsAnExistingNamespaceUnderThePrimaryDirectory)
{
    MareaImportResolverState state{};

    MareaImportResolverInit(&state, arena, sink, nullptr, 0, reinterpret_cast<const MAREA_Character8 *>(MAREA_TESTS_EXAMPLES_DIRECTORY));

    MAREA_SemaImportResult result{};
    const MAREA_AstNode *root{ nullptr };
    const char *namespaceText = "basics.operators";

    MareaImportResolverResolve(&state, reinterpret_cast<const MAREA_Character8 *>(namespaceText), static_cast<MAREA_IntegerSize>(strlen(namespaceText)), &result, &root);

    ASSERT_EQ(result, MAREA_SEMA_IMPORT_RESULT_FOUND);
    ASSERT_NE(root, nullptr);
}

TEST_F(MareaImportResolverTest, AnswersNotFoundWhenNoFileMatches)
{
    MareaImportResolverState state{};

    MareaImportResolverInit(&state, arena, sink, nullptr, 0, reinterpret_cast<const MAREA_Character8 *>(MAREA_TESTS_EXAMPLES_DIRECTORY));

    MAREA_SemaImportResult result{};
    const MAREA_AstNode *root{ nullptr };
    const char *namespaceText = "no.such.namespace";

    MareaImportResolverResolve(&state, reinterpret_cast<const MAREA_Character8 *>(namespaceText), static_cast<MAREA_IntegerSize>(strlen(namespaceText)), &result, &root);

    ASSERT_EQ(result, MAREA_SEMA_IMPORT_RESULT_NOT_FOUND);
}

TEST_F(MareaImportResolverTest, SearchesIncludeDirectoriesWhenThePrimaryDoesNotMatch)
{
    MareaImportResolverState state{};
    const MAREA_Character8 *includeDirectories[1] = { reinterpret_cast<const MAREA_Character8 *>(MAREA_TESTS_EXAMPLES_DIRECTORY) };

    MareaImportResolverInit(&state, arena, sink, includeDirectories, 1, reinterpret_cast<const MAREA_Character8 *>("/does/not/exist"));

    MAREA_SemaImportResult result{};
    const MAREA_AstNode *root{ nullptr };
    const char *namespaceText = "basics.operators";

    MareaImportResolverResolve(&state, reinterpret_cast<const MAREA_Character8 *>(namespaceText), static_cast<MAREA_IntegerSize>(strlen(namespaceText)), &result, &root);

    ASSERT_EQ(result, MAREA_SEMA_IMPORT_RESULT_FOUND);
    ASSERT_NE(root, nullptr);
}

TEST_F(MareaImportResolverTest, ADiagnosticOfAnImportedFileNamesThatFile)
{
    const std::string directory{ ::testing::TempDir() };
    std::FILE *source = std::fopen((directory + "/marea_broken_import.marea").c_str(), "wb");

    ASSERT_NE(source, nullptr) << "The imported file of the test must open.";

    std::fputs("namespace marea_broken_import;\n$\n", source);
    std::fclose(source);

    MareaImportResolverState state{};

    MareaImportResolverInit(&state, arena, sink, nullptr, 0, reinterpret_cast<const MAREA_Character8 *>(directory.c_str()));

    MAREA_SemaImportResult result{};
    const MAREA_AstNode *root{ nullptr };
    const char *namespaceText = "marea_broken_import";

    MareaImportResolverResolve(&state, reinterpret_cast<const MAREA_Character8 *>(namespaceText), static_cast<MAREA_IntegerSize>(strlen(namespaceText)), &result, &root);

    const MAREA_Diagnostic *diagnostic{ nullptr };

    ASSERT_EQ(MAREA_DiagnosticSinkGetAt(sink, 0, &diagnostic), MAREA_DIAGNOSTIC_EXCEPT_SUCCESS) << "The broken file must give a diagnostic.";

    const MAREA_SourcePosition position = MAREA_DiagnosticGetPosition(diagnostic);

    ASSERT_NE(position.file, nullptr) << "A diagnostic of a file has a file name.";

    EXPECT_NE(std::string(reinterpret_cast<const char *>(position.file)).find("marea_broken_import.marea"), std::string::npos) << "The name is: " << position.file;
}

TEST_F(MareaImportResolverTest, AFileWithALexOrParseErrorIsFoundNotMissing)
{
    GTEST_COUT << "Validating a broken file that exists is found, so its own diagnostics are not hidden by an unresolved import." << std::endl;

    const std::string DIRECTORY{ ::testing::TempDir() };
    const char *const FILES[2][2] = { { "marea_lex_broken", "namespace marea_lex_broken;\n$\n" }, { "marea_parse_broken", "namespace marea_parse_broken;\nfunction\n" } };

    for (const auto &file : FILES) {
        std::FILE *source = std::fopen((DIRECTORY + "/" + file[0] + ".marea").c_str(), "wb");

        ASSERT_NE(source, nullptr) << "The imported file of the test must open.";

        std::fputs(file[1], source);
        std::fclose(source);

        MareaImportResolverState state{};

        MareaImportResolverInit(&state, arena, sink, nullptr, 0, reinterpret_cast<const MAREA_Character8 *>(DIRECTORY.c_str()));

        MAREA_SemaImportResult result{ MAREA_SEMA_IMPORT_RESULT_NOT_FOUND };
        const MAREA_AstNode *root{ nullptr };
        const MAREA_IntegerSize ERRORS_BEFORE{ MAREA_DiagnosticSinkGetErrorCount(sink) };

        MareaImportResolverResolve(&state, reinterpret_cast<const MAREA_Character8 *>(file[0]), static_cast<MAREA_IntegerSize>(strlen(file[0])), &result, &root);

        EXPECT_EQ(result, MAREA_SEMA_IMPORT_RESULT_FOUND) << "A broken file that exists must be found: " << file[0];

        EXPECT_GT(MAREA_DiagnosticSinkGetErrorCount(sink), ERRORS_BEFORE) << "The broken file must give its own diagnostic: " << file[0];
    }
}
