// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "tests/dependencies.hpp"

#include <cstdlib>

#include "MareaFrontend.h"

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
