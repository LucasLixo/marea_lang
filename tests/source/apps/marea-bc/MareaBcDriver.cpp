// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "tests/dependencies.hpp"

#include <cstdio>
#include <filesystem>
#include <string>

#include "MareaBcDriver.h"
#include "MareaTargetDescription.h"

namespace
{
    std::string MAREA_scratchPath(const char *suffix)
    {
        return std::string(::testing::TempDir()) + "marea-bc-driver-test" + suffix;
    }

    /* Sema's own namespace-matches-file-path check (apply marea-cc-and-bc-tools' own "Do not touch":
     * sema is driven, never changed) compares the whole given path, end to end, against the dotted
     * namespace. examples/basics/operators.marea's own namespace is "basics.operators", so the input
     * path given to the driver must be exactly "basics/operators.marea", relative to examples/ - the
     * same shape a caller cd'd into examples/ would give. This fixture moves the process there for the
     * one test's duration and restores the previous directory afterward. */
    class MareaBcDriverExamplesTest : public ::testing::Test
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

TEST_F(MareaBcDriverExamplesTest, CompileProducesABytecodeModule)
{
    MAREA_SemaTarget target{};
    MareaTargetDescriptionDetectHost(&target);

    const std::string outputPath = MAREA_scratchPath(".mbc");

    ASSERT_TRUE(MareaBcDriverCompile(FIXTURE_PATH, outputPath.c_str(), MAREA_LIBRARY_MASK_DEFAULT, MAREA_SemaSettings{}, &target, nullptr, 0, stderr));

    std::FILE *file = std::fopen(outputPath.c_str(), "rb");
    ASSERT_NE(file, nullptr);
    std::fclose(file);
}

TEST_F(MareaBcDriverExamplesTest, CompileWorksWithAnEmptyLibraryMask)
{
    // INFO: none of the shipped libraries (lib-array-vector-tuple and the rest) are built yet, so this
    // proves marea-bc runs correctly with every one of them disabled, not only with the default mask.
    MAREA_SemaTarget target{};
    MareaTargetDescriptionDetectHost(&target);

    const std::string outputPath = MAREA_scratchPath("-empty-mask.mbc");

    ASSERT_TRUE(MareaBcDriverCompile(FIXTURE_PATH, outputPath.c_str(), MAREA_LIBRARY_FLAG_NONE, MAREA_SemaSettings{}, &target, nullptr, 0, stderr));
}

TEST(MareaBcDriver, CompileFailsOnAMissingInputFile)
{
    MAREA_SemaTarget target{};
    MareaTargetDescriptionDetectHost(&target);

    const std::string outputPath = MAREA_scratchPath("-missing.mbc");

    ASSERT_FALSE(MareaBcDriverCompile("/no/such/file.marea", outputPath.c_str(), MAREA_LIBRARY_MASK_DEFAULT, MAREA_SemaSettings{}, &target, nullptr, 0, stderr));
}

TEST_F(MareaBcDriverExamplesTest, DisassembleThenAssembleRoundTripsByteIdentically)
{
    MAREA_SemaTarget target{};
    MareaTargetDescriptionDetectHost(&target);

    const std::string modulePath = MAREA_scratchPath("-roundtrip.mbc");
    const std::string textPath = MAREA_scratchPath("-roundtrip.mbca");
    const std::string reassembledPath = MAREA_scratchPath("-roundtrip-2.mbc");

    ASSERT_TRUE(MareaBcDriverCompile(FIXTURE_PATH, modulePath.c_str(), MAREA_LIBRARY_MASK_DEFAULT, MAREA_SemaSettings{}, &target, nullptr, 0, stderr));
    ASSERT_TRUE(MareaBcDriverDisassemble(modulePath.c_str(), textPath.c_str(), stderr));
    ASSERT_TRUE(MareaBcDriverAssemble(textPath.c_str(), reassembledPath.c_str(), stderr));

    std::FILE *original = std::fopen(modulePath.c_str(), "rb");
    std::FILE *reassembled = std::fopen(reassembledPath.c_str(), "rb");
    ASSERT_NE(original, nullptr);
    ASSERT_NE(reassembled, nullptr);

    int originalByte;
    int reassembledByte;

    do {
        originalByte = std::fgetc(original);
        reassembledByte = std::fgetc(reassembled);
        ASSERT_EQ(originalByte, reassembledByte);
    } while (originalByte != EOF);

    std::fclose(original);
    std::fclose(reassembled);
}

TEST_F(MareaBcDriverExamplesTest, DumpTokensListsAtLeastOneToken)
{
    const std::string outputPath = MAREA_scratchPath("-tokens.txt");
    std::FILE *outFile = std::fopen(outputPath.c_str(), "wb");
    ASSERT_NE(outFile, nullptr);

    ASSERT_TRUE(MareaBcDriverDumpTokens(FIXTURE_PATH, outFile, stderr));
    std::fclose(outFile);

    std::FILE *readBack = std::fopen(outputPath.c_str(), "rb");
    ASSERT_NE(readBack, nullptr);
    char firstLine[256] = { 0 };
    ASSERT_NE(std::fgets(firstLine, sizeof(firstLine), readBack), nullptr);
    std::fclose(readBack);

    ASSERT_NE(std::string(firstLine).find("kind="), std::string::npos);
}

TEST_F(MareaBcDriverExamplesTest, DumpAstPrintsTheCompilationUnitRoot)
{
    const std::string outputPath = MAREA_scratchPath("-ast.txt");
    std::FILE *outFile = std::fopen(outputPath.c_str(), "wb");
    ASSERT_NE(outFile, nullptr);

    ASSERT_TRUE(MareaBcDriverDumpAst(FIXTURE_PATH, outFile, stderr));
    std::fclose(outFile);

    std::FILE *readBack = std::fopen(outputPath.c_str(), "rb");
    ASSERT_NE(readBack, nullptr);
    char firstLine[256] = { 0 };
    ASSERT_NE(std::fgets(firstLine, sizeof(firstLine), readBack), nullptr);
    std::fclose(readBack);

    ASSERT_NE(std::string(firstLine).find("COMPILATION_UNIT"), std::string::npos);
}

TEST_F(MareaBcDriverExamplesTest, DumpIrPrintsTheModuleHeader)
{
    MAREA_SemaTarget target{};
    MareaTargetDescriptionDetectHost(&target);

    const std::string outputPath = MAREA_scratchPath("-ir.txt");
    std::FILE *outFile = std::fopen(outputPath.c_str(), "wb");
    ASSERT_NE(outFile, nullptr);

    ASSERT_TRUE(MareaBcDriverDumpIr(FIXTURE_PATH, MAREA_LIBRARY_MASK_DEFAULT, MAREA_SemaSettings{}, &target, nullptr, 0, outFile, stderr));
    std::fclose(outFile);

    std::FILE *readBack = std::fopen(outputPath.c_str(), "rb");
    ASSERT_NE(readBack, nullptr);
    char firstLine[256] = { 0 };
    ASSERT_NE(std::fgets(firstLine, sizeof(firstLine), readBack), nullptr);
    std::fclose(readBack);

    ASSERT_NE(std::string(firstLine).find("MODULE"), std::string::npos);
}

TEST(MareaBcDriver, DumpIrGivesTheBuildSettingsToSema)
{
    MAREA_SemaTarget target{};
    MareaTargetDescriptionDetectHost(&target);

    const std::filesystem::path previousDirectory = std::filesystem::current_path();

    std::filesystem::current_path(::testing::TempDir());

    std::FILE *source = std::fopen("marea_bc_settings.marea", "wb");

    ASSERT_NE(source, nullptr) << "The source of the test must open.";

    std::fputs("namespace marea_bc_settings;\nconstant LEVEL: sinteger32 = build_value!(\"LEVEL\", sinteger32, 2);\n", source);
    std::fclose(source);

    MAREA_SemaSetting pairs[1] = { { reinterpret_cast<const MAREA_Character8 *>("LEVEL"), reinterpret_cast<const MAREA_Character8 *>("high") } };
    MAREA_SemaSettings settings{};
    settings.pairs = pairs;
    settings.count = 1;

    std::FILE *outFile = std::fopen("marea_bc_settings.txt", "wb");

    ASSERT_NE(outFile, nullptr) << "The output of the test must open.";

    EXPECT_TRUE(MareaBcDriverDumpIr("marea_bc_settings.marea", MAREA_LIBRARY_MASK_DEFAULT, MAREA_SemaSettings{}, &target, nullptr, 0, outFile, stderr)) << "The source is correct with its default value.";

    EXPECT_FALSE(MareaBcDriverDumpIr("marea_bc_settings.marea", MAREA_LIBRARY_MASK_DEFAULT, settings, &target, nullptr, 0, outFile, stderr)) << "A setting that is not a sinteger32 must reach sema and be rejected.";

    std::fclose(outFile);
    std::filesystem::current_path(previousDirectory);
}

TEST(MareaBcDriver, CompileAcceptsARequireOfAShippedLibrary)
{
    GTEST_COUT << "Validating marea-bc checks a require of marea.array with the default library mask." << std::endl;

    MAREA_SemaTarget target{};
    MareaTargetDescriptionDetectHost(&target);

    const std::filesystem::path PREVIOUS_DIRECTORY = std::filesystem::current_path();

    std::filesystem::current_path(::testing::TempDir());

    std::FILE *source = std::fopen("marea_bc_array.marea", "wb");

    ASSERT_NE(source, nullptr) << "The source of the test must open.";

    std::fputs("namespace marea_bc_array;\nrequire marea.array;\nfunction first(): sinteger32\n    local values: marea.array.Array<sinteger32, 4> = marea.array.Array<sinteger32, 4>{ 1, 2, 3, 4 };\n    return values[0];\nend\n", source);
    std::fclose(source);

    EXPECT_TRUE(MareaBcDriverCompile("marea_bc_array.marea", "marea_bc_array.mbc", MAREA_LIBRARY_MASK_DEFAULT, MAREA_SemaSettings{}, &target, nullptr, 0, stderr)) << "A require of an enabled shipped library must check.";

    std::filesystem::current_path(PREVIOUS_DIRECTORY);
}

#if defined(__linux__)
TEST_F(MareaBcDriverExamplesTest, DumpModesFailWhenTheListingCannotBeWritten)
{
    MAREA_SemaTarget target{};
    MareaTargetDescriptionDetectHost(&target);

    std::FILE *full = std::fopen("/dev/full", "wb");

    ASSERT_NE(full, nullptr) << "Linux gives /dev/full.";

    EXPECT_FALSE(MareaBcDriverDumpTokens(FIXTURE_PATH, full, stderr)) << "A lost token listing is a failure.";

    std::clearerr(full);

    EXPECT_FALSE(MareaBcDriverDumpAst(FIXTURE_PATH, full, stderr)) << "A lost AST dump is a failure.";

    std::clearerr(full);

    EXPECT_FALSE(MareaBcDriverDumpIr(FIXTURE_PATH, MAREA_LIBRARY_MASK_DEFAULT, MAREA_SemaSettings{}, &target, nullptr, 0, full, stderr)) << "A lost IR dump is a failure.";

    std::fclose(full);
}
#endif

namespace
{
    struct MAREA_BcRun
    {
        bool succeeded{ false };
        int exitCode{ -1 };
        std::string errors;
    };

    /* Writes source as the file stem.marea of the temporary directory, whose namespace is stem, and runs it. */
    MAREA_BcRun MAREA_runSource(const std::string &stem, const std::string &body)
    {
        MAREA_BcRun run{};
        MAREA_SemaTarget target{};
        MareaTargetDescriptionDetectHost(&target);

        const std::filesystem::path PREVIOUS_DIRECTORY = std::filesystem::current_path();

        std::filesystem::current_path(::testing::TempDir());

        std::FILE *source = std::fopen((stem + ".marea").c_str(), "wb");
        std::FILE *errorStream = std::tmpfile();

        if (source != nullptr) {
            std::fputs(("namespace " + stem + ";\n" + body).c_str(), source);
            std::fclose(source);
        }

        if ((source != nullptr) && (errorStream != nullptr)) {
            run.succeeded = (MareaBcDriverRun((stem + ".marea").c_str(), MAREA_LIBRARY_MASK_DEFAULT, MAREA_SemaSettings{}, &target, nullptr, 0, errorStream, &run.exitCode) == MAREA_BOOLEAN_TRUE);

            char buffer[256];

            std::rewind(errorStream);

            while (std::fgets(buffer, sizeof(buffer), errorStream) != nullptr) {
                run.errors += buffer;
            }
        }

        if (errorStream != nullptr) {
            std::fclose(errorStream);
        }

        std::filesystem::current_path(PREVIOUS_DIRECTORY);

        return run;
    }
} // namespace

TEST(MareaBcDriver, RunGivesTheResultOfMain)
{
    GTEST_COUT << "Validating run executes main in the vm and gives its result." << std::endl;

    const MAREA_BcRun RUN = MAREA_runSource("marea_bc_run_result", "function main(): sinteger32\n    return 7;\nend\n");

    ASSERT_TRUE(RUN.succeeded) << RUN.errors;

    EXPECT_EQ(RUN.exitCode, 7) << "The exit code is the result of main.";
}

TEST(MareaBcDriver, RunGivesZeroForAMainWithNoResult)
{
    GTEST_COUT << "Validating a main that returns nothing gives the exit code 0." << std::endl;

    const MAREA_BcRun RUN = MAREA_runSource("marea_bc_run_void", "function main()\n    local value: sinteger32 = 1;\nend\n");

    ASSERT_TRUE(RUN.succeeded) << RUN.errors;

    EXPECT_EQ(RUN.exitCode, 0) << "A main with no result exits 0.";
}

TEST(MareaBcDriver, RunExecutesAProgramThatRequiresAShippedLibrary)
{
    GTEST_COUT << "Validating run registers the shipped libraries in the vm." << std::endl;

    const MAREA_BcRun RUN = MAREA_runSource("marea_bc_run_array", "require marea.array;\nfunction main(): sinteger32\n    local values: marea.array.Array<sinteger32, 4> = marea.array.Array<sinteger32, 4>{ 1, 2, 3, 4 };\n    return values[0] + values[3];\nend\n");

    ASSERT_TRUE(RUN.succeeded) << RUN.errors;

    EXPECT_EQ(RUN.exitCode, 5) << "The library type works in the vm.";
}

TEST(MareaBcDriver, RunFailsAndNamesTheCodeOfATrap)
{
    GTEST_COUT << "Validating a trap is a diagnostic and a failure." << std::endl;

    const MAREA_BcRun RUN = MAREA_runSource("marea_bc_run_trap", "function divide(a: sinteger32): sinteger32\n    return 10 / a;\nend\nfunction main(): sinteger32\n    return divide(0);\nend\n");

    EXPECT_FALSE(RUN.succeeded) << "A trap is not a success.";

    EXPECT_EQ(RUN.errors, "error: trap 1\n") << "The message gives the trap code.";
}

TEST(MareaBcDriver, RunFailsWithNoMain)
{
    GTEST_COUT << "Validating run needs an entry point." << std::endl;

    const MAREA_BcRun RUN = MAREA_runSource("marea_bc_run_library", "function helper()\n    local value: sinteger32 = 1;\nend\n");

    EXPECT_FALSE(RUN.succeeded) << "A library cannot run.";

    EXPECT_NE(RUN.errors.find("no function 'main'"), std::string::npos) << RUN.errors;
}

TEST(MareaBcDriver, RunFailsOnADiagnostic)
{
    GTEST_COUT << "Validating a program that does not check is not run." << std::endl;

    const MAREA_BcRun RUN = MAREA_runSource("marea_bc_run_bad", "function main(a: sinteger32) end\n");

    EXPECT_FALSE(RUN.succeeded) << "A bad main does not run.";

    EXPECT_NE(RUN.errors.find("3094"), std::string::npos) << RUN.errors;
}
