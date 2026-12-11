// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "tests/dependencies.hpp"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>

#include "MareaFrontend.h"
#include "MareaTargetDescription.h"

namespace
{
    struct MAREA_FrontendRun
    {
        bool succeeded{ false };
        std::string errors;
    };

    MAREA_FrontendRun MAREA_lowerSource(const std::string &stem, const std::string &body, MAREA_LibraryMask mask)
    {
        MAREA_FrontendRun run{};
        MAREA_SemaTarget target{};
        MAREA_Arena *arena{ nullptr };
        MAREA_DiagnosticSink *sink{ nullptr };
        const MAREA_IrNode *module{ nullptr };

        MareaTargetDescriptionDetectHost(&target);

        const std::filesystem::path PREVIOUS_DIRECTORY{ std::filesystem::current_path() };

        std::filesystem::current_path(::testing::TempDir());

        const std::string PATH{ stem + ".marea" };
        std::FILE *source{ std::fopen(PATH.c_str(), "wb") };

        if (source != nullptr) {
            std::fputs(("namespace " + stem + ";\n" + body).c_str(), source);
            std::fclose(source);
        }

        std::FILE *errorStream{ std::tmpfile() };

        if ((source != nullptr) && (errorStream != nullptr) && (MAREA_ArenaCreate(0, &arena) == MAREA_ARENA_EXCEPT_SUCCESS) && (MAREA_DiagnosticSinkCreate(arena, &sink) == MAREA_DIAGNOSTIC_EXCEPT_SUCCESS)) {
            run.succeeded = (MareaFrontendLowerToIr(PATH.c_str(), mask, MAREA_SemaSettings{}, &target, nullptr, 0, arena, sink, errorStream, &module, nullptr) == MAREA_BOOLEAN_TRUE);
        }

        if (errorStream != nullptr) {
            char buffer[256];

            std::rewind(errorStream);

            while (std::fgets(buffer, sizeof(buffer), errorStream) != nullptr) {
                run.errors += buffer;
            }

            std::fclose(errorStream);
        }

        MAREA_ArenaDestroy(arena);
        std::filesystem::current_path(PREVIOUS_DIRECTORY);

        return run;
    }
} // namespace

TEST(MareaFrontend, DirectoryOfReturnsThePartBeforeTheLastSlash)
{
    char *nested = MareaFrontendDirectoryOf("a/b/c.marea");
    char *plain = MareaFrontendDirectoryOf("c.marea");

    ASSERT_NE(nested, nullptr) << "The directory of a nested path must be allocated.";

    ASSERT_NE(plain, nullptr) << "The directory of a plain name must be allocated.";

    EXPECT_STREQ(nested, "a/b") << "The directory is all before the last slash.";

    EXPECT_STREQ(plain, ".") << "A path with no slash is in the current directory.";

    std::free(nested);
    std::free(plain);
}

TEST(MareaFrontend, DirectoryOfAFileAtTheRootIsTheRoot)
{
    char *root = MareaFrontendDirectoryOf("/a.marea");

    ASSERT_NE(root, nullptr) << "The directory of a file at the root must be allocated.";

    EXPECT_STREQ(root, "/") << "An empty text would make the resolver search the current directory.";

    std::free(root);
}

TEST(MareaFrontend, LowerToIrRegistersTheShippedArrayLibrary)
{
    GTEST_COUT << "Validating a require of marea.array checks with the default library mask." << std::endl;

    const MAREA_FrontendRun RUN{ MAREA_lowerSource("marea_frontend_array", "require marea.array;\nfunction first(): sinteger32\n    local values: marea.array.Array<sinteger32, 4> = marea.array.Array<sinteger32, 4>{ 1, 2, 3, 4 };\n    return values[0];\nend\n", MAREA_LIBRARY_MASK_DEFAULT) };

    EXPECT_TRUE(RUN.succeeded) << "The source must check. Diagnostics: " << RUN.errors;

    EXPECT_EQ(RUN.errors, "") << "The check must print no diagnostic.";
}

#if defined(MAREA_TESTS_HAS_MATH_LIBRARY)
TEST(MareaFrontend, LowerToIrRegistersTheShippedMathLibrary)
{
    GTEST_COUT << "Validating a require of marea.math checks with the default library mask." << std::endl;

    const MAREA_FrontendRun RUN{ MAREA_lowerSource("marea_frontend_math", "require marea.math;\nfunction run()\nend\n", MAREA_LIBRARY_MASK_DEFAULT) };

    EXPECT_TRUE(RUN.succeeded) << "The source must check. Diagnostics: " << RUN.errors;

    EXPECT_EQ(RUN.errors, "") << "The check must print no diagnostic.";
}
#endif

TEST(MareaFrontend, FindEntryPointTellsTheTopLevelMainAndItsResult)
{
    GTEST_COUT << "Validating the entry point is the top-level function main and its result is known." << std::endl;

    MAREA_SemaTarget target{};
    MareaTargetDescriptionDetectHost(&target);

    const std::filesystem::path PREVIOUS_DIRECTORY{ std::filesystem::current_path() };

    std::filesystem::current_path(::testing::TempDir());

    const auto find = [&target](const std::string &stem, const std::string &body, MAREA_Boolean *outHasResult) -> int {
        MAREA_Arena *arena{ nullptr };
        MAREA_DiagnosticSink *sink{ nullptr };
        const MAREA_IrNode *module{ nullptr };
        int found{ -1 };
        std::FILE *source{ std::fopen((stem + ".marea").c_str(), "wb") };

        if (source == nullptr) {
            return found;
        }

        std::fputs(("namespace " + stem + ";\n" + body).c_str(), source);
        std::fclose(source);

        if ((MAREA_ArenaCreate(0, &arena) == MAREA_ARENA_EXCEPT_SUCCESS) && (MAREA_DiagnosticSinkCreate(arena, &sink) == MAREA_DIAGNOSTIC_EXCEPT_SUCCESS) && MareaFrontendLowerToIr((stem + ".marea").c_str(), MAREA_LIBRARY_MASK_DEFAULT, MAREA_SemaSettings{}, &target, nullptr, 0, arena, sink, stderr, &module, nullptr)) {
            found = MareaFrontendFindEntryPoint(module, outHasResult) ? 1 : 0;
        }

        MAREA_ArenaDestroy(arena);

        return found;
    };

    MAREA_Boolean hasResult{ MAREA_BOOLEAN_FALSE };

    EXPECT_EQ(find("marea_entry_value", "function main(): sinteger32\n    return 7;\nend\n", &hasResult), 1) << "A main with a result is found.";

    EXPECT_TRUE(hasResult) << "A sinteger32 main has a result.";

    EXPECT_EQ(find("marea_entry_void", "function main()\n    local value: sinteger32 = 1;\nend\n", &hasResult), 1) << "A main with no result is found.";

    EXPECT_FALSE(hasResult) << "A main with no result says so.";

    EXPECT_EQ(find("marea_entry_none", "function helper()\n    local value: sinteger32 = 1;\nend\n", &hasResult), 0) << "A library has no entry point.";

    std::filesystem::current_path(PREVIOUS_DIRECTORY);
}
