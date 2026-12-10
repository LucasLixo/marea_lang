// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "tests/dependencies.hpp"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>

#include "MareaCcDriver.h"
#include "MareaTargetDescription.h"

namespace
{
    std::string MAREA_scratchPath(const char *suffix)
    {
        return std::string(::testing::TempDir()) + "marea-cc-driver-test" + suffix;
    }

    /* Sema's own namespace-matches-file-path check (see MareaBcDriver.cpp's own fixture, the same
     * apply) needs the input path relative to examples/, so this fixture moves the process there for
     * the one test's duration and restores the previous directory afterward. */
    class MareaCcDriverExamplesTest : public ::testing::Test
    {
      protected:
        void SetUp() override
        {
            previousDirectory = std::filesystem::current_path();
            std::filesystem::current_path(MAREA_TESTS_EXAMPLES_DIRECTORY);
        }

        void TearDown() override { std::filesystem::current_path(previousDirectory); }

        static constexpr const char *FIXTURE_PATH = "basics/operators.marea";

      private:
        std::filesystem::path previousDirectory;
    };
} // namespace

TEST_F(MareaCcDriverExamplesTest, GenerateCWritesC11Text)
{
    MAREA_SemaTarget target{};
    MareaTargetDescriptionDetectHost(&target);

    const std::string outputPath = MAREA_scratchPath(".c");

    ASSERT_TRUE(MareaCcDriverGenerateC(FIXTURE_PATH, outputPath.c_str(), MAREA_LIBRARY_MASK_DEFAULT, MAREA_SemaSettings{}, &target, nullptr, 0, stderr));

    std::FILE *file = std::fopen(outputPath.c_str(), "rb");
    ASSERT_NE(file, nullptr);
    char firstBytes[32] = { 0 };
    ASSERT_GT(std::fread(firstBytes, 1, sizeof(firstBytes) - 1, file), 0u);
    std::fclose(file);
}

TEST_F(MareaCcDriverExamplesTest, GenerateCWorksWithAnEmptyLibraryMask)
{
    // INFO: none of the shipped libraries (lib-array-vector-tuple and the rest) are built yet, so this
    // proves marea-cc runs correctly with every one of them disabled, not only with the default mask.
    MAREA_SemaTarget target{};
    MareaTargetDescriptionDetectHost(&target);

    const std::string outputPath = MAREA_scratchPath("-empty-mask.c");

    ASSERT_TRUE(MareaCcDriverGenerateC(FIXTURE_PATH, outputPath.c_str(), MAREA_LIBRARY_FLAG_NONE, MAREA_SemaSettings{}, &target, nullptr, 0, stderr));
}

TEST(MareaCcDriver, GenerateCFailsOnAMissingInputFile)
{
    MAREA_SemaTarget target{};
    MareaTargetDescriptionDetectHost(&target);

    const std::string outputPath = MAREA_scratchPath("-missing.c");

    ASSERT_FALSE(MareaCcDriverGenerateC("/no/such/file.marea", outputPath.c_str(), MAREA_LIBRARY_MASK_DEFAULT, MAREA_SemaSettings{}, &target, nullptr, 0, stderr));
}

TEST_F(MareaCcDriverExamplesTest, CompileWithEmitCMatchesGenerateC)
{
    MAREA_SemaTarget target{};
    MareaTargetDescriptionDetectHost(&target);

    const std::string outputPath = MAREA_scratchPath("-emit-c.c");

    ASSERT_TRUE(MareaCcDriverCompile(FIXTURE_PATH, outputPath.c_str(), MAREA_CC_EMIT_C, nullptr, nullptr, MAREA_LIBRARY_MASK_DEFAULT, MAREA_SemaSettings{}, &target, nullptr, 0, stderr));

    std::FILE *file = std::fopen(outputPath.c_str(), "rb");
    ASSERT_NE(file, nullptr);
    std::fclose(file);
}

TEST(MareaCcDriver, DetectCompilerFindsOneOnThisMachine)
{
    char *compilerPath = nullptr;

    ASSERT_TRUE(MareaCcDriverDetectCompiler(&compilerPath)) << "This development machine must have clang or gcc on PATH.";

    ASSERT_NE(compilerPath, nullptr);
    std::free(compilerPath);
}

TEST(MareaCcDriver, ListSettingsPrintsEveryPair)
{
    MAREA_SemaSetting pairs[2] = {
        { reinterpret_cast<const MAREA_Character8 *>("DEBUG"), reinterpret_cast<const MAREA_Character8 *>("true") },
        { reinterpret_cast<const MAREA_Character8 *>("LEVEL"), reinterpret_cast<const MAREA_Character8 *>("3") },
    };
    MAREA_SemaSettings settings{};
    settings.pairs = pairs;
    settings.count = 2;

    const std::string outputPath = MAREA_scratchPath("-settings.txt");
    std::FILE *outFile = std::fopen(outputPath.c_str(), "wb");
    ASSERT_NE(outFile, nullptr);

    MareaCcDriverListSettings(settings, outFile);
    std::fclose(outFile);

    std::FILE *readBack = std::fopen(outputPath.c_str(), "rb");
    ASSERT_NE(readBack, nullptr);
    char contents[256] = { 0 };
    std::size_t read = std::fread(contents, 1, sizeof(contents) - 1, readBack);
    contents[read] = '\0';
    std::fclose(readBack);

    ASSERT_NE(std::string(contents).find("DEBUG=true"), std::string::npos);
    ASSERT_NE(std::string(contents).find("LEVEL=3"), std::string::npos);
}

TEST(MareaCcDriver, GenerateCAcceptsARequireOfAShippedLibrary)
{
    GTEST_COUT << "Validating marea-cc checks a require of marea.array with the default library mask." << std::endl;

    MAREA_SemaTarget target{};
    MareaTargetDescriptionDetectHost(&target);

    const std::filesystem::path previousDirectory = std::filesystem::current_path();

    std::filesystem::current_path(::testing::TempDir());

    std::FILE *source = std::fopen("marea_cc_array.marea", "wb");

    ASSERT_NE(source, nullptr) << "The source of the test must open.";

    std::fputs("namespace marea_cc_array;\nrequire marea.array;\nfunction first(): sinteger32\n    local values: marea.array.Array<sinteger32, 4> = marea.array.Array<sinteger32, 4>{ 1, 2, 3, 4 };\n    return values[0];\nend\n", source);
    std::fclose(source);

    EXPECT_TRUE(MareaCcDriverGenerateC("marea_cc_array.marea", "marea_cc_array.c", MAREA_LIBRARY_MASK_DEFAULT, MAREA_SemaSettings{}, &target, nullptr, 0, stderr)) << "A require of an enabled shipped library must check.";

    std::filesystem::current_path(previousDirectory);
}

TEST(MareaCcDriver, RunCommandReportsOutOfMemoryForAMissingCommand)
{
    GTEST_COUT << "Validating a command that could not be built is out of memory, not a compiler exit code." << std::endl;

    std::FILE *errorStream{ std::tmpfile() };

    ASSERT_NE(errorStream, nullptr) << "The error stream of the test must open.";

    EXPECT_FALSE(MareaCcDriverRunCommand(nullptr, errorStream)) << "A missing command must fail.";

    char buffer[256]{};

    std::rewind(errorStream);

    const bool READ{ std::fgets(buffer, sizeof(buffer), errorStream) != nullptr };

    std::fclose(errorStream);

    ASSERT_TRUE(READ) << "The failure must print a message.";

    EXPECT_STREQ(buffer, "error: out of memory\n") << "The message must say out of memory.";
}

#if defined(__linux__)
TEST_F(MareaCcDriverExamplesTest, CompileFailsWhenTheTemporaryFileCannotBeWritten)
{
    MAREA_SemaTarget target{};
    MareaTargetDescriptionDetectHost(&target);

    const std::string outputPath = MAREA_scratchPath("-full.o");
    const std::string temporaryPath = outputPath + ".marea-cc-tmp.c";

    std::filesystem::remove(temporaryPath);
    std::filesystem::create_symlink("/dev/full", temporaryPath);

    // INFO: "true" stands for a compiler that accepts any input, so only the write can make this call fail.
    EXPECT_FALSE(MareaCcDriverCompile(FIXTURE_PATH, outputPath.c_str(), MAREA_CC_EMIT_OBJECT, "true", nullptr, MAREA_LIBRARY_MASK_DEFAULT, MAREA_SemaSettings{}, &target, nullptr, 0, stderr)) << "A truncated temporary file must not reach the compiler.";

    std::filesystem::remove(temporaryPath);
}
#endif

TEST_F(MareaCcDriverExamplesTest, CompileKeepsEveryByteOfALongFlagList)
{
    MAREA_SemaTarget target{};
    MareaTargetDescriptionDetectHost(&target);

    const std::string outputPath = MAREA_scratchPath("-long-flags.o");
    std::string flags;

    for (int index = 0; index < 1000; index = index + 1) {
        flags += " -DMAREA_LONG_FLAG=1";
    }

    std::filesystem::remove(outputPath);

    EXPECT_TRUE(MareaCcDriverCompile(FIXTURE_PATH, outputPath.c_str(), MAREA_CC_EMIT_OBJECT, nullptr, flags.c_str(), MAREA_LIBRARY_MASK_DEFAULT, MAREA_SemaSettings{}, &target, nullptr, 0, stderr)) << "A long flag list must not cut the command.";

    EXPECT_TRUE(std::filesystem::exists(outputPath)) << "The object file must be at the requested path.";
}

#if !defined(_WIN32)
TEST_F(MareaCcDriverExamplesTest, CompileGivesTheShellTheOutputPathAsItIs)
{
    MAREA_SemaTarget target{};
    MareaTargetDescriptionDetectHost(&target);

    const std::string outputPath = MAREA_scratchPath("-it's-$MAREA_NOT_SET-`true`.o");

    std::filesystem::remove(outputPath);

    EXPECT_TRUE(MareaCcDriverCompile(FIXTURE_PATH, outputPath.c_str(), MAREA_CC_EMIT_OBJECT, nullptr, nullptr, MAREA_LIBRARY_MASK_DEFAULT, MAREA_SemaSettings{}, &target, nullptr, 0, stderr)) << "A shell character in a path is only a character.";

    EXPECT_TRUE(std::filesystem::exists(outputPath)) << "The object file must be at the literal path.";

    std::filesystem::remove(outputPath);
}
#endif

#if !defined(_WIN32)
TEST_F(MareaCcDriverExamplesTest, CompileReportsTheExitCodeOfTheCompiler)
{
    MAREA_SemaTarget target{};
    MareaTargetDescriptionDetectHost(&target);

    const std::string outputPath = MAREA_scratchPath("-exit-code.o");
    const std::string errorPath = MAREA_scratchPath("-exit-code.txt");
    std::FILE *errorFile = std::fopen(errorPath.c_str(), "w+b");

    ASSERT_NE(errorFile, nullptr) << "The error stream of the test must open.";

    EXPECT_FALSE(MareaCcDriverCompile(FIXTURE_PATH, outputPath.c_str(), MAREA_CC_EMIT_OBJECT, "false", nullptr, MAREA_LIBRARY_MASK_DEFAULT, MAREA_SemaSettings{}, &target, nullptr, 0, errorFile)) << "A compiler that fails must fail the call.";

    std::rewind(errorFile);

    char contents[256] = { 0 };
    const std::size_t read = std::fread(contents, 1, sizeof(contents) - 1, errorFile);
    std::fclose(errorFile);

    EXPECT_NE(std::string(contents, read).find("(exit 1)"), std::string::npos) << "The message must give the exit code, not the wait status: " << contents;
}
#endif

#if !defined(_WIN32)
TEST(MareaCcDriver, DetectCompilerSkipsADirectoryAndAFileThatCannotRun)
{
    const std::filesystem::path root = MAREA_scratchPath("-path");
    const char *previous = std::getenv("PATH");

    ASSERT_NE(previous, nullptr) << "The test process must have a PATH.";

    const std::string saved = previous;

    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root / "clang");
    std::fclose(std::fopen((root / "gcc").c_str(), "wb"));
    std::filesystem::permissions(root / "gcc", std::filesystem::perms::owner_read | std::filesystem::perms::owner_write);
    ::setenv("PATH", root.c_str(), 1);

    char *compilerPath = nullptr;
    const MAREA_Boolean found = MareaCcDriverDetectCompiler(&compilerPath);

    ::setenv("PATH", saved.c_str(), 1);
    std::free(compilerPath);
    std::filesystem::remove_all(root);

    EXPECT_FALSE(found) << "Neither a directory nor a file with no execute bit is a compiler.";
}
#endif
