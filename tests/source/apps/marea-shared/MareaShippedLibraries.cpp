// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "tests/dependencies.hpp"

#include <cstdio>
#include <cstring>
#include <string>

#include "MareaShippedLibraries.h"

namespace
{
    class MareaShippedLibrariesTest : public ::testing::Test
    {
      protected:
        void SetUp() override
        {
            ASSERT_EQ(MAREA_ArenaCreate(0, &arena), MAREA_ARENA_EXCEPT_SUCCESS) << "The arena of the test must exist.";
        }

        void TearDown() override { MAREA_ArenaDestroy(arena); }

        MAREA_TypeRegistry *MAREA_registry(MAREA_LibraryMask mask)
        {
            MAREA_TypeRegistry *registry{ nullptr };

            MAREA_IGNORE(MAREA_TypeRegistryCreate(arena, mask, &registry));

            return registry;
        }

        MAREA_Arena *arena{ nullptr };
    };

    MAREA_SemaImportResult MAREA_resolve(MAREA_TypeRegistry *registry, const char *namespaceText)
    {
        MAREA_SemaImportResult result{ MAREA_SEMA_IMPORT_RESULT_FOUND };
        const MAREA_AstNode *root{ nullptr };

        MareaShippedLibrariesResolve(registry, reinterpret_cast<const MAREA_Character8 *>(namespaceText), static_cast<MAREA_IntegerSize>(std::strlen(namespaceText)), &result, &root);

        return result;
    }
} // namespace

TEST_F(MareaShippedLibrariesTest, RegisterAddsTheTypesOfEveryEnabledLibrary)
{
    GTEST_COUT << "Validating the default mask registers the type of each shipped container library." << std::endl;

    MAREA_TypeRegistry *registry{ MAREA_registry(MAREA_LIBRARY_MASK_DEFAULT) };

    ASSERT_NE(registry, nullptr) << "The registry of the test must exist.";

    EXPECT_TRUE(MareaShippedLibrariesRegister(registry, stderr)) << "Every shipped library must register.";

    EXPECT_NE(MAREA_TypeRegistryFind(registry, "marea.array", 11, "Array", 5), nullptr) << "marea.array must hold Array.";

    EXPECT_NE(MAREA_TypeRegistryFind(registry, "marea.vector", 12, "Vector", 6), nullptr) << "marea.vector must hold Vector.";

    EXPECT_NE(MAREA_TypeRegistryFind(registry, "marea.memory", 12, "Owned", 5), nullptr) << "marea.memory must hold Owned.";
}

TEST_F(MareaShippedLibrariesTest, RegisterSkipsALibraryWhoseBitIsOff)
{
    GTEST_COUT << "Validating a library that the mask turns off registers no type." << std::endl;

    MAREA_TypeRegistry *registry{ MAREA_registry(MAREA_LIBRARY_FLAG_MAREA_VECTOR) };

    ASSERT_NE(registry, nullptr) << "The registry of the test must exist.";

    EXPECT_TRUE(MareaShippedLibrariesRegister(registry, stderr)) << "A mask with one library must register.";

    EXPECT_EQ(MAREA_TypeRegistryFind(registry, "marea.array", 11, "Array", 5), nullptr) << "marea.array is off.";

    EXPECT_NE(MAREA_TypeRegistryFind(registry, "marea.vector", 12, "Vector", 6), nullptr) << "marea.vector is on.";
}

TEST_F(MareaShippedLibrariesTest, RegisterFailsWithAMessageOnAMissingDependency)
{
    GTEST_COUT << "Validating marea.memory with no c.memory fails and names the library." << std::endl;

    MAREA_TypeRegistry *registry{ MAREA_registry(MAREA_LIBRARY_FLAG_MAREA_MEMORY) };

    ASSERT_NE(registry, nullptr) << "The registry of the test must exist.";

    std::FILE *errorStream{ std::tmpfile() };

    ASSERT_NE(errorStream, nullptr) << "The error stream of the test must open.";

    EXPECT_FALSE(MareaShippedLibrariesRegister(registry, errorStream)) << "A missing dependency must fail.";

    char buffer[256]{};

    std::rewind(errorStream);

    const bool READ{ std::fgets(buffer, sizeof(buffer), errorStream) != nullptr };

    std::fclose(errorStream);

    ASSERT_TRUE(READ) << "The failure must print a message.";

    EXPECT_NE(std::string(buffer).find("marea.memory"), std::string::npos) << "The message must name the library: " << buffer;
}

TEST_F(MareaShippedLibrariesTest, ResolveAnswersExternalForAnEnabledLibraryAndItsMembers)
{
    GTEST_COUT << "Validating the require resolver knows an enabled library and every path below it." << std::endl;

    MAREA_TypeRegistry *registry{ MAREA_registry(MAREA_LIBRARY_MASK_DEFAULT) };

    ASSERT_NE(registry, nullptr) << "The registry of the test must exist.";

    EXPECT_EQ(MAREA_resolve(registry, "marea.array"), MAREA_SEMA_IMPORT_RESULT_EXTERNAL) << "An enabled library is external.";

    EXPECT_EQ(MAREA_resolve(registry, "marea.array.Array"), MAREA_SEMA_IMPORT_RESULT_EXTERNAL) << "A path below an enabled library is external.";

    EXPECT_EQ(MAREA_resolve(registry, "marea.tasks"), MAREA_SEMA_IMPORT_RESULT_EXTERNAL) << "marea.tasks is in the default mask.";

#if defined(MAREA_TESTS_HAS_MATH_LIBRARY)
    EXPECT_EQ(MAREA_resolve(registry, "marea.math"), MAREA_SEMA_IMPORT_RESULT_EXTERNAL) << "marea.math is in the default mask.";
#endif
}

TEST_F(MareaShippedLibrariesTest, ResolveAnswersNotFoundForAnUnknownOrDisabledNamespace)
{
    GTEST_COUT << "Validating the require resolver does not know a disabled library or a name that only starts the same." << std::endl;

    MAREA_TypeRegistry *registry{ MAREA_registry(MAREA_LIBRARY_FLAG_MAREA_VECTOR) };

    ASSERT_NE(registry, nullptr) << "The registry of the test must exist.";

    EXPECT_EQ(MAREA_resolve(registry, "marea.array"), MAREA_SEMA_IMPORT_RESULT_NOT_FOUND) << "A disabled library is not found.";

    EXPECT_EQ(MAREA_resolve(registry, "marea.vectors"), MAREA_SEMA_IMPORT_RESULT_NOT_FOUND) << "A longer last segment is another name.";

    EXPECT_EQ(MAREA_resolve(registry, "demo.io"), MAREA_SEMA_IMPORT_RESULT_NOT_FOUND) << "A host library is not shipped.";

    EXPECT_EQ(MAREA_resolve(nullptr, "marea.vector"), MAREA_SEMA_IMPORT_RESULT_NOT_FOUND) << "No registry knows no library.";
}

TEST_F(MareaShippedLibrariesTest, RegisterAddsTheFunctionsOfTheCStringAndCCharacterLibraries)
{
    GTEST_COUT << "Validating the default mask registers c.string and c.character, and a require of each is external." << std::endl;

    MAREA_TypeRegistry *registry{ MAREA_registry(MAREA_LIBRARY_MASK_DEFAULT) };

    ASSERT_NE(registry, nullptr) << "The registry of the test must exist.";

    EXPECT_TRUE(MareaShippedLibrariesRegister(registry, stderr)) << "Every shipped library must register.";

    EXPECT_NE(MAREA_TypeRegistryFindFunction(registry, reinterpret_cast<const MAREA_Character8 *>("c.string"), 8, reinterpret_cast<const MAREA_Character8 *>("length"), 6), nullptr) << "c.string must hold length.";

    EXPECT_NE(MAREA_TypeRegistryFindFunction(registry, reinterpret_cast<const MAREA_Character8 *>("c.character"), 11, reinterpret_cast<const MAREA_Character8 *>("is_alphanumeric"), 15), nullptr) << "c.character must hold is_alphanumeric.";

    EXPECT_EQ(MAREA_resolve(registry, "c.string"), MAREA_SEMA_IMPORT_RESULT_EXTERNAL) << "c.string is in the default mask.";

    EXPECT_EQ(MAREA_resolve(registry, "c.character"), MAREA_SEMA_IMPORT_RESULT_EXTERNAL) << "c.character is in the default mask.";
}
