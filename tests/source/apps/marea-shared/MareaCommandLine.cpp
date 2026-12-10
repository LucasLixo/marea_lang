// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "tests/dependencies.hpp"

#include <cstdio>
#include <string>

#include "MareaCommandLine.h"

namespace
{
    std::string MAREA_readStream(std::FILE *stream)
    {
        std::string text;
        char buffer[256];

        std::rewind(stream);

        while (std::fgets(buffer, sizeof(buffer), stream) != nullptr) {
            text += buffer;
        }

        return text;
    }
} // namespace

TEST(MareaCommandLine, AppendAddsEntriesUpToTheCapacity)
{
    GTEST_COUT << "Validating an append stores each value until the list is full." << std::endl;

    const char *entries[2]{};
    MAREA_IntegerSize count{ 0 };

    EXPECT_TRUE(MareaCommandLineAppend(entries, 2, &count, "first", "--include", stderr)) << "The first entry must fit.";

    EXPECT_TRUE(MareaCommandLineAppend(entries, 2, &count, "second", "--include", stderr)) << "The second entry must fit.";

    EXPECT_EQ(count, static_cast<MAREA_IntegerSize>(2)) << "Both entries must be counted.";

    EXPECT_STREQ(entries[1], "second") << "The entries must keep their order.";
}

TEST(MareaCommandLine, AppendPastTheCapacityFailsAndNamesTheFlagAndTheLimit)
{
    GTEST_COUT << "Validating one entry too many is an error that names the flag and the limit, not an unexpected argument." << std::endl;

    const char *entries[1]{};
    MAREA_IntegerSize count{ 0 };
    std::FILE *errorStream{ std::tmpfile() };

    ASSERT_NE(errorStream, nullptr) << "The error stream of the test must open.";

    EXPECT_TRUE(MareaCommandLineAppend(entries, 1, &count, "first", "--target-feature", errorStream)) << "The first entry must fit.";

    EXPECT_FALSE(MareaCommandLineAppend(entries, 1, &count, "second", "--target-feature", errorStream)) << "An entry past the capacity must fail.";

    EXPECT_EQ(count, static_cast<MAREA_IntegerSize>(1)) << "A refused entry must not be counted.";

    const std::string MESSAGE{ MAREA_readStream(errorStream) };

    std::fclose(errorStream);

    EXPECT_NE(MESSAGE.find("too many --target-feature"), std::string::npos) << "The message must name the flag: " << MESSAGE;

    EXPECT_NE(MESSAGE.find("at most 1"), std::string::npos) << "The message must give the limit: " << MESSAGE;
}

TEST(MareaCommandLine, IsInputPathRejectsAnArgumentThatLooksLikeAFlag)
{
    GTEST_COUT << "Validating an unknown flag is not taken as the input path." << std::endl;

    EXPECT_TRUE(MareaCommandLineIsInputPath("main.marea")) << "A file name is an input path.";

    EXPECT_FALSE(MareaCommandLineIsInputPath("--unknown")) << "An unknown long flag is not an input path.";

    EXPECT_FALSE(MareaCommandLineIsInputPath("-x")) << "An unknown short flag is not an input path.";

    EXPECT_FALSE(MareaCommandLineIsInputPath("")) << "An empty argument is not an input path.";
}
