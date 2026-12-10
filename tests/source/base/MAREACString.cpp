// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "tests/dependencies.hpp"

#include "marea/base/MAREACString.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <string>

namespace
{
    MAREA_Null MAREA_CALL MAREA_failingAllocate(MAREA_IntegerSize size, MAREA_IntegerSize alignment)
    {
        (void)size;

        (void)alignment;

        return nullptr;
    }

    void MAREA_CALL MAREA_failingFree(MAREA_Null address)
    {
        (void)address;
    }

    struct MAREA_CStringFixture
    {
        MAREA_Arena *arena{ nullptr };
        MAREA_TypeRegistry *registry{ nullptr };

        explicit MAREA_CStringFixture(MAREA_LibraryMask mask = MAREA_LIBRARY_MASK_DEFAULT)
        {
            MAREA_IGNORE(MAREA_ArenaCreate(MAREA_INTEGER_SIZE(0), &arena));
            MAREA_IGNORE(MAREA_TypeRegistryCreate(arena, mask, &registry));
            MAREA_IGNORE(MAREA_CStringRegister(registry));
        }

        MAREA_CStringFixture(const MAREA_CStringFixture &) = delete;
        MAREA_CStringFixture &operator=(const MAREA_CStringFixture &) = delete;

        ~MAREA_CStringFixture()
        {
            MAREA_ArenaDestroy(arena);
        }

        MAREA_HostFunction MAREA_find(const char *name)
        {
            return MAREA_TypeRegistryFindFunction(registry, "c.string", MAREA_INTEGER_SIZE(8), name, static_cast<MAREA_IntegerSize>(std::strlen(name)));
        }
    };

    MAREA_String MAREA_stringOf(MAREA_HostContext &context, const char *text)
    {
        MAREA_String value{};

        MAREA_IntegerSize length{ static_cast<MAREA_IntegerSize>(std::strlen(text)) };

        if (length > 0) {
            MAREA_IGNORE(MAREA_HostContextAllocate(&context, length, MAREA_INTEGER_SIZE(1), reinterpret_cast<MAREA_Null *>(&value.data)));

            std::memcpy(value.data, text, static_cast<std::size_t>(length));
        }

        value.lengthInBytes = length;

        value.capacityInBytes = length;

        return value;
    }

    std::uint64_t MAREA_length(MAREA_HostContext &context, MAREA_HostFunction function, MAREA_String *value)
    {
        std::array<MAREA_Null, 33> arguments{};

        arguments[0] = value;

        std::uint64_t result{ 0 };

        function(&context, arguments.data(), &result);

        return result;
    }

    void MAREA_append(MAREA_HostContext &context, MAREA_HostFunction function, MAREA_String *target, MAREA_String *suffix)
    {
        std::array<MAREA_Null, 33> arguments{};

        arguments[0] = target;

        arguments[1] = suffix;

        function(&context, arguments.data(), nullptr);
    }

    void MAREA_clear(MAREA_HostContext &context, MAREA_HostFunction function, MAREA_String *target)
    {
        std::array<MAREA_Null, 33> arguments{};

        arguments[0] = target;

        function(&context, arguments.data(), nullptr);
    }

    std::int32_t MAREA_compare(MAREA_HostContext &context, MAREA_HostFunction function, MAREA_String *left, MAREA_String *right)
    {
        std::array<MAREA_Null, 33> arguments{};

        arguments[0] = left;

        arguments[1] = right;

        std::uint64_t bits{ 0 };

        function(&context, arguments.data(), &bits);

        return static_cast<std::int32_t>(static_cast<std::int64_t>(bits));
    }

    std::uint64_t MAREA_contains(MAREA_HostContext &context, MAREA_HostFunction function, MAREA_String *haystack, MAREA_String *needle)
    {
        std::array<MAREA_Null, 33> arguments{};

        arguments[0] = haystack;

        arguments[1] = needle;

        std::uint64_t result{ 0 };

        function(&context, arguments.data(), &result);

        return result;
    }

    MAREA_String MAREA_mapCase(MAREA_HostContext &context, MAREA_HostFunction function, MAREA_String *value)
    {
        std::array<MAREA_Null, 33> arguments{};

        arguments[0] = value;

        MAREA_String result{};

        function(&context, arguments.data(), &result);

        return result;
    }

    std::string MAREA_toText(const MAREA_String &value)
    {
        return std::string(value.data, static_cast<std::size_t>(value.lengthInBytes));
    }
} // namespace

TEST(MAREACString, ZeroInitializedStringIsTheValidEmptyString)
{
    GTEST_COUT << "Validating a zero-initialized MAREA_String is the empty string, length zero." << std::endl;

    MAREA_String value{};

    EXPECT_EQ(value.lengthInBytes, 0) << "A zero-initialized string has no bytes.";

    EXPECT_EQ(value.capacityInBytes, 0) << "A zero-initialized string has no storage.";
}

TEST(MAREACString, LengthCountsUtf8ScalarValuesNotRawBytes)
{
    GTEST_COUT << "Validating length counts scalar values by decoding lead bytes over a mix of one-, two-, "
                  "three- and four-byte UTF-8 sequences (library/alloctests/tests/str.rs's utf8_chars: "
                  "s.len() == 10 bytes, s.chars().count() == 4 scalar values for 'e', the two-byte "
                  "e-acute, the three-byte euro sign and the four-byte U+10000)."
               << std::endl;

    MAREA_HostContext context{};

    MAREA_IGNORE(MAREA_HostContextInitialize(&context, nullptr, nullptr));

    const char bytes[]{ 'e', '\xc3', '\xa9', '\xe2', '\x82', '\xac', '\xf0', '\x90', '\x80', '\x80' };

    MAREA_String value{};

    MAREA_IGNORE(MAREA_HostContextAllocate(&context, MAREA_INTEGER_SIZE(10), MAREA_INTEGER_SIZE(1), reinterpret_cast<MAREA_Null *>(&value.data)));

    std::memcpy(value.data, bytes, sizeof(bytes));

    value.lengthInBytes = MAREA_INTEGER_SIZE(10);

    value.capacityInBytes = MAREA_INTEGER_SIZE(10);

    MAREA_CStringFixture fixture;

    EXPECT_EQ(MAREA_length(context, fixture.MAREA_find("length"), &value), 4U) << "Four scalar values, not ten bytes.";

    MAREA_HostContextFree(&context, value.data);
}

TEST(MAREACString, LengthOfTheEmptyStringIsZero)
{
    GTEST_COUT << "Validating length of the zero-initialized empty string is zero." << std::endl;

    MAREA_HostContext context{};

    MAREA_IGNORE(MAREA_HostContextInitialize(&context, nullptr, nullptr));

    MAREA_String value{};

    MAREA_CStringFixture fixture;

    EXPECT_EQ(MAREA_length(context, fixture.MAREA_find("length"), &value), 0U) << "The empty string has no scalar values.";
}

TEST(MAREACString, LengthBytesCountsRawBytesNotUtf8ScalarValues)
{
    GTEST_COUT << "Validating length_bytes counts raw bytes, unlike length which decodes UTF-8 scalar "
                  "values (22_C_LIBRARIES.md section 6: ten bytes for the same four-scalar-value mix "
                  "LengthCountsUtf8ScalarValuesNotRawBytes uses)."
               << std::endl;

    MAREA_HostContext context{};

    MAREA_IGNORE(MAREA_HostContextInitialize(&context, nullptr, nullptr));

    const char bytes[]{ 'e', '\xc3', '\xa9', '\xe2', '\x82', '\xac', '\xf0', '\x90', '\x80', '\x80' };

    MAREA_String value{};

    MAREA_IGNORE(MAREA_HostContextAllocate(&context, MAREA_INTEGER_SIZE(10), MAREA_INTEGER_SIZE(1), reinterpret_cast<MAREA_Null *>(&value.data)));

    std::memcpy(value.data, bytes, sizeof(bytes));

    value.lengthInBytes = MAREA_INTEGER_SIZE(10);

    value.capacityInBytes = MAREA_INTEGER_SIZE(10);

    MAREA_CStringFixture fixture;

    EXPECT_EQ(MAREA_length(context, fixture.MAREA_find("length_bytes"), &value), 10U) << "Ten raw bytes, not four scalar values.";

    MAREA_HostContextFree(&context, value.data);
}

TEST(MAREACString, LengthBytesOfTheEmptyStringIsZero)
{
    GTEST_COUT << "Validating length_bytes of the zero-initialized empty string is zero." << std::endl;

    MAREA_HostContext context{};

    MAREA_IGNORE(MAREA_HostContextInitialize(&context, nullptr, nullptr));

    MAREA_String value{};

    MAREA_CStringFixture fixture;

    EXPECT_EQ(MAREA_length(context, fixture.MAREA_find("length_bytes"), &value), 0U) << "The empty string has no bytes.";
}

TEST(MAREACString, IsEmptyIsTrueOnlyWhenLengthBytesIsZero)
{
    GTEST_COUT << "Validating is_empty is length_bytes(value) == 0 (22_C_LIBRARIES.md section 6): true "
                  "on the zero-initialized string, false once it holds bytes."
               << std::endl;

    MAREA_HostContext context{};

    MAREA_IGNORE(MAREA_HostContextInitialize(&context, nullptr, nullptr));

    MAREA_String empty{};

    MAREA_CStringFixture fixture;

    EXPECT_EQ(MAREA_length(context, fixture.MAREA_find("is_empty"), &empty), 1U) << "The zero-initialized string is empty.";

    MAREA_String abc{ MAREA_stringOf(context, "abc") };

    EXPECT_EQ(MAREA_length(context, fixture.MAREA_find("is_empty"), &abc), 0U) << "A string holding bytes is not empty.";

    MAREA_HostContextFree(&context, abc.data);
}

TEST(MAREACString, AppendGrowsAnEmptyStringAndConcatenates)
{
    GTEST_COUT << "Validating append (string.rs's test_push_str/test_add_assign: push_str(''), push_str('abc') "
                  "then a longer multi-byte suffix) grows an empty string's storage and concatenates its bytes."
               << std::endl;

    MAREA_HostContext context{};

    MAREA_IGNORE(MAREA_HostContextInitialize(&context, nullptr, nullptr));

    MAREA_String target{};

    MAREA_CStringFixture fixture;

    MAREA_HostFunction append{ fixture.MAREA_find("append") };

    MAREA_String emptySuffix{ MAREA_stringOf(context, "") };

    MAREA_append(context, append, &target, &emptySuffix);

    EXPECT_EQ(target.lengthInBytes, 0) << "Appending the empty suffix changes nothing.";

    MAREA_String abc{ MAREA_stringOf(context, "abc") };

    MAREA_append(context, append, &target, &abc);

    EXPECT_EQ(MAREA_toText(target), "abc") << "The target now holds the suffix.";

    MAREA_String more{ MAREA_stringOf(context, "defghijkl") };

    MAREA_append(context, append, &target, &more);

    EXPECT_EQ(MAREA_toText(target), "abcdefghijkl") << "A second append concatenates again.";

    MAREA_HostContextFree(&context, target.data);

    MAREA_HostContextFree(&context, emptySuffix.data);

    MAREA_HostContextFree(&context, abc.data);

    MAREA_HostContextFree(&context, more.data);
}

TEST(MAREACString, AppendGrowsCapacityByMaxOfFourOrTwiceCapacity)
{
    GTEST_COUT << "Validating append's growth sequence is max(4, 2 * capacity), the same rule marea.vector "
                  "reuses (DECISIONS rows 24, 41, 46): 0 -> 4 -> 8 -> 16 as the target's length crosses each "
                  "threshold."
               << std::endl;

    MAREA_HostContext context{};

    MAREA_IGNORE(MAREA_HostContextInitialize(&context, nullptr, nullptr));

    MAREA_String target{};

    MAREA_CStringFixture fixture;

    MAREA_HostFunction append{ fixture.MAREA_find("append") };

    MAREA_String one{ MAREA_stringOf(context, "a") };

    MAREA_append(context, append, &target, &one);

    EXPECT_EQ(target.capacityInBytes, 4) << "The first grow from zero capacity is max(4, 0) = 4.";

    MAREA_String four{ MAREA_stringOf(context, "bcde") };

    MAREA_append(context, append, &target, &four);

    EXPECT_EQ(target.lengthInBytes, 5) << "5 bytes now held.";

    EXPECT_EQ(target.capacityInBytes, 8) << "5 bytes needs more than 4, so capacity doubles to max(4, 2 * 4) = 8.";

    MAREA_String five{ MAREA_stringOf(context, "fghij") };

    MAREA_append(context, append, &target, &five);

    EXPECT_EQ(target.lengthInBytes, 10) << "10 bytes now held.";

    EXPECT_EQ(target.capacityInBytes, 16) << "10 bytes needs more than 8, so capacity doubles again to max(4, 2 * 8) = 16.";

    MAREA_HostContextFree(&context, target.data);

    MAREA_HostContextFree(&context, one.data);

    MAREA_HostContextFree(&context, four.data);

    MAREA_HostContextFree(&context, five.data);
}

TEST(MAREACString, ClearSetsLengthToZeroAndKeepsCapacity)
{
    GTEST_COUT << "Validating clear (string.rs's test_str_clear) sets length to zero and keeps capacity, on "
                  "an empty and on a non-empty string."
               << std::endl;

    MAREA_HostContext context{};

    MAREA_IGNORE(MAREA_HostContextInitialize(&context, nullptr, nullptr));

    MAREA_String target{};

    MAREA_CStringFixture fixture;

    MAREA_HostFunction clear{ fixture.MAREA_find("clear") };

    MAREA_clear(context, clear, &target);

    EXPECT_EQ(target.lengthInBytes, 0) << "Clearing an already-empty string stays at zero.";

    EXPECT_EQ(target.capacityInBytes, 0) << "No storage was ever allocated.";

    MAREA_HostFunction append{ fixture.MAREA_find("append") };

    MAREA_String abc{ MAREA_stringOf(context, "abc") };

    MAREA_append(context, append, &target, &abc);

    MAREA_IntegerSize capacityBeforeClear{ target.capacityInBytes };

    MAREA_clear(context, clear, &target);

    EXPECT_EQ(target.lengthInBytes, 0) << "A non-empty string becomes the empty string.";

    EXPECT_EQ(target.capacityInBytes, capacityBeforeClear) << "The storage capacity is kept, not released.";

    MAREA_HostContextFree(&context, target.data);

    MAREA_HostContextFree(&context, abc.data);
}

TEST(MAREACString, CompareGivesTheSignOfTheByteOrderComparison)
{
    GTEST_COUT << "Validating compare returns negative, zero or positive by the byte order of the two "
                  "strings, including a prefix relationship (22_C_LIBRARIES.md D4)."
               << std::endl;

    MAREA_HostContext context{};

    MAREA_IGNORE(MAREA_HostContextInitialize(&context, nullptr, nullptr));

    MAREA_CStringFixture fixture;

    MAREA_HostFunction compare{ fixture.MAREA_find("compare") };

    MAREA_String abc{ MAREA_stringOf(context, "abc") };

    MAREA_String abcCopy{ MAREA_stringOf(context, "abc") };

    MAREA_String abd{ MAREA_stringOf(context, "abd") };

    MAREA_String ab{ MAREA_stringOf(context, "ab") };

    EXPECT_EQ(MAREA_compare(context, compare, &abc, &abcCopy), 0) << "Equal byte sequences compare equal.";

    EXPECT_LT(MAREA_compare(context, compare, &abc, &abd), 0) << "abc sorts before abd.";

    EXPECT_GT(MAREA_compare(context, compare, &abd, &abc), 0) << "abd sorts after abc.";

    EXPECT_LT(MAREA_compare(context, compare, &ab, &abc), 0) << "A prefix sorts before the longer string it prefixes.";

    EXPECT_GT(MAREA_compare(context, compare, &abc, &ab), 0) << "The longer string sorts after its own prefix.";

    MAREA_HostContextFree(&context, abc.data);

    MAREA_HostContextFree(&context, abcCopy.data);

    MAREA_HostContextFree(&context, abd.data);

    MAREA_HostContextFree(&context, ab.data);
}

TEST(MAREACString, ContainsFindsAnOccurringNeedleAndMissesOneThatDoesNotOccur)
{
    GTEST_COUT << "Validating contains finds a needle inside a haystack and reports false when it does "
                  "not occur, including at the very start and end of the haystack (22_C_LIBRARIES.md "
                  "section 6)."
               << std::endl;

    MAREA_HostContext context{};

    MAREA_IGNORE(MAREA_HostContextInitialize(&context, nullptr, nullptr));

    MAREA_CStringFixture fixture;

    MAREA_HostFunction contains{ fixture.MAREA_find("contains") };

    MAREA_String haystack{ MAREA_stringOf(context, "abcdef") };

    MAREA_String middle{ MAREA_stringOf(context, "cd") };

    MAREA_String prefix{ MAREA_stringOf(context, "ab") };

    MAREA_String suffix{ MAREA_stringOf(context, "ef") };

    MAREA_String missing{ MAREA_stringOf(context, "xyz") };

    EXPECT_EQ(MAREA_contains(context, contains, &haystack, &middle), 1U) << "'cd' occurs in the middle of 'abcdef'.";

    EXPECT_EQ(MAREA_contains(context, contains, &haystack, &prefix), 1U) << "'ab' occurs at the start of 'abcdef'.";

    EXPECT_EQ(MAREA_contains(context, contains, &haystack, &suffix), 1U) << "'ef' occurs at the end of 'abcdef'.";

    EXPECT_EQ(MAREA_contains(context, contains, &haystack, &missing), 0U) << "'xyz' does not occur in 'abcdef'.";

    MAREA_HostContextFree(&context, haystack.data);

    MAREA_HostContextFree(&context, middle.data);

    MAREA_HostContextFree(&context, prefix.data);

    MAREA_HostContextFree(&context, suffix.data);

    MAREA_HostContextFree(&context, missing.data);
}

TEST(MAREACString, ContainsIsTrueForAnEmptyNeedleAndFalseForANeedleLongerThanTheHaystack)
{
    GTEST_COUT << "Validating contains treats an empty needle as always found, and a needle longer "
                  "than the haystack as never found (22_C_LIBRARIES.md section 6: 'an empty needle is "
                  "true')."
               << std::endl;

    MAREA_HostContext context{};

    MAREA_IGNORE(MAREA_HostContextInitialize(&context, nullptr, nullptr));

    MAREA_CStringFixture fixture;

    MAREA_HostFunction contains{ fixture.MAREA_find("contains") };

    MAREA_String haystack{ MAREA_stringOf(context, "abc") };

    MAREA_String empty{};

    MAREA_String tooLong{ MAREA_stringOf(context, "abcd") };

    EXPECT_EQ(MAREA_contains(context, contains, &haystack, &empty), 1U) << "An empty needle always occurs.";

    EXPECT_EQ(MAREA_contains(context, contains, &empty, &empty), 1U) << "An empty needle occurs even in an empty haystack.";

    EXPECT_EQ(MAREA_contains(context, contains, &haystack, &tooLong), 0U) << "A needle longer than the haystack never occurs.";

    MAREA_HostContextFree(&context, haystack.data);

    MAREA_HostContextFree(&context, tooLong.data);
}

TEST(MAREACString, AppendRaisesOutOfMemoryAndLeavesTheTargetUnchangedWhenTheHostAllocatorFails)
{
    GTEST_COUT << "Validating append raises MAREA_HOST_TRAP_OUT_OF_MEMORY and leaves the target string "
                  "unchanged when the host allocator cannot grow its storage."
               << std::endl;

    MAREA_HostContext context{};

    MAREA_IGNORE(MAREA_HostContextInitialize(&context, nullptr, nullptr));

    MAREA_IGNORE(MAREA_HostContextInitialize(&context, MAREA_failingAllocate, MAREA_failingFree));

    MAREA_String target{};

    MAREA_CStringFixture fixture;

    MAREA_HostFunction append{ fixture.MAREA_find("append") };

    MAREA_String abc{};

    abc.data = const_cast<char *>("abc");

    abc.lengthInBytes = MAREA_INTEGER_SIZE(3);

    abc.capacityInBytes = MAREA_INTEGER_SIZE(3);

    MAREA_append(context, append, &target, &abc);

    EXPECT_EQ(context.trap, MAREA_HOST_TRAP_OUT_OF_MEMORY) << "The failed grow raises the out-of-memory trap.";

    EXPECT_EQ(target.lengthInBytes, 0) << "The target is unchanged: still the empty string.";

    EXPECT_EQ(target.capacityInBytes, 0) << "No storage was ever attached to the target.";
}

TEST(MAREACString, AppendRaisesOutOfMemoryWhenTheLengthSumWouldWrap)
{
    GTEST_COUT << "Validating append refuses two lengths whose sum does not fit in the size type, and writes nothing." << std::endl;

    MAREA_HostContext context{};

    ASSERT_EQ(MAREA_HostContextInitialize(&context, MAREA_failingAllocate, MAREA_failingFree), MAREA_HOST_CONTEXT_EXCEPT_SUCCESS) << "The context must take the failing allocator.";

    std::array<char, 8> storage{};

    MAREA_String target{};

    target.data = storage.data() + 4;

    target.lengthInBytes = SIZE_MAX;

    target.capacityInBytes = SIZE_MAX;

    std::array<char, 2> bytes{ 'x', 'y' };

    const MAREA_String SUFFIX{ bytes.data(), MAREA_INTEGER_SIZE(2), MAREA_INTEGER_SIZE(2) };

    MAREA_CStringAppend(&context, &target, &SUFFIX);

    EXPECT_EQ(context.trap, MAREA_HOST_TRAP_OUT_OF_MEMORY) << "A length that cannot be held raises the out-of-memory trap.";

    EXPECT_EQ(target.lengthInBytes, SIZE_MAX) << "The target keeps its length.";

    EXPECT_EQ(storage, (std::array<char, 8>{})) << "No byte is written.";
}

TEST(MAREACString, AppendRaisesOutOfMemoryWhenDoublingTheCapacityWouldWrap)
{
    GTEST_COUT << "Validating append of a length above half the size type asks the allocator once, and never loops." << std::endl;

    MAREA_HostContext context{};

    ASSERT_EQ(MAREA_HostContextInitialize(&context, MAREA_failingAllocate, MAREA_failingFree), MAREA_HOST_CONTEXT_EXCEPT_SUCCESS) << "The context must take the failing allocator.";

    const std::size_t HALF{ (SIZE_MAX / 2) + 1 };

    char storage{ 0 };

    MAREA_String target{};

    target.data = &storage;

    target.lengthInBytes = HALF;

    target.capacityInBytes = HALF;

    std::array<char, 1> bytes{ 'x' };

    const MAREA_String SUFFIX{ bytes.data(), MAREA_INTEGER_SIZE(1), MAREA_INTEGER_SIZE(1) };

    MAREA_CStringAppend(&context, &target, &SUFFIX);

    EXPECT_EQ(context.trap, MAREA_HOST_TRAP_OUT_OF_MEMORY) << "The failed grow raises the out-of-memory trap.";

    EXPECT_EQ(target.lengthInBytes, HALF) << "The target keeps its length.";

    EXPECT_EQ(target.capacityInBytes, HALF) << "The target keeps its capacity.";
}

TEST(MAREACString, ToLowercaseReturnsANewStringWithAsciiLettersLoweredAndOthersUnchanged)
{
    GTEST_COUT << "Validating to_lowercase (22_C_LIBRARIES.md section 6: 'a new string, ASCII letters "
                  "only in v1') lowers ASCII letters and passes every other byte through unchanged, "
                  "leaving the input string untouched."
               << std::endl;

    MAREA_HostContext context{};

    MAREA_IGNORE(MAREA_HostContextInitialize(&context, nullptr, nullptr));

    MAREA_CStringFixture fixture;

    MAREA_HostFunction toLowercase{ fixture.MAREA_find("to_lowercase") };

    MAREA_String value{ MAREA_stringOf(context, "AbC-123") };

    MAREA_String result{ MAREA_mapCase(context, toLowercase, &value) };

    EXPECT_EQ(MAREA_toText(result), "abc-123") << "ASCII letters are lowered, digits and punctuation pass through.";

    EXPECT_EQ(MAREA_toText(value), "AbC-123") << "The input string is not mutated.";

    MAREA_HostContextFree(&context, value.data);

    MAREA_HostContextFree(&context, result.data);
}

TEST(MAREACString, ToLowercaseOfTheEmptyStringIsTheEmptyString)
{
    GTEST_COUT << "Validating to_lowercase of the zero-initialized empty string gives the empty string, "
                  "with no allocation."
               << std::endl;

    MAREA_HostContext context{};

    MAREA_IGNORE(MAREA_HostContextInitialize(&context, nullptr, nullptr));

    MAREA_CStringFixture fixture;

    MAREA_HostFunction toLowercase{ fixture.MAREA_find("to_lowercase") };

    MAREA_String value{};

    MAREA_String result{ MAREA_mapCase(context, toLowercase, &value) };

    EXPECT_EQ(result.lengthInBytes, 0) << "The empty string lowers to the empty string.";
}

TEST(MAREACString, ToUppercaseReturnsANewStringWithAsciiLettersRaisedAndOthersUnchanged)
{
    GTEST_COUT << "Validating to_uppercase (22_C_LIBRARIES.md section 6: 'a new string, ASCII letters "
                  "only in v1') raises ASCII letters and passes every other byte through unchanged, "
                  "leaving the input string untouched."
               << std::endl;

    MAREA_HostContext context{};

    MAREA_IGNORE(MAREA_HostContextInitialize(&context, nullptr, nullptr));

    MAREA_CStringFixture fixture;

    MAREA_HostFunction toUppercase{ fixture.MAREA_find("to_uppercase") };

    MAREA_String value{ MAREA_stringOf(context, "AbC-123") };

    MAREA_String result{ MAREA_mapCase(context, toUppercase, &value) };

    EXPECT_EQ(MAREA_toText(result), "ABC-123") << "ASCII letters are raised, digits and punctuation pass through.";

    EXPECT_EQ(MAREA_toText(value), "AbC-123") << "The input string is not mutated.";

    MAREA_HostContextFree(&context, value.data);

    MAREA_HostContextFree(&context, result.data);
}

TEST(MAREACString, ToUppercaseOfTheEmptyStringIsTheEmptyString)
{
    GTEST_COUT << "Validating to_uppercase of the zero-initialized empty string gives the empty string, "
                  "with no allocation."
               << std::endl;

    MAREA_HostContext context{};

    MAREA_IGNORE(MAREA_HostContextInitialize(&context, nullptr, nullptr));

    MAREA_CStringFixture fixture;

    MAREA_HostFunction toUppercase{ fixture.MAREA_find("to_uppercase") };

    MAREA_String value{};

    MAREA_String result{ MAREA_mapCase(context, toUppercase, &value) };

    EXPECT_EQ(result.lengthInBytes, 0) << "The empty string uppers to the empty string.";
}

TEST(MAREACString, ARegistryWithTheCStringBitOffRegistersNoFunctionOfThisLibrary)
{
    GTEST_COUT << "Validating MAREA_TypeRegistryRegisterInternalFunction's no-op contract: a disabled library "
                  "bit leaves every function of c.string unregistered."
               << std::endl;

    MAREA_CStringFixture fixture{ MAREA_LIBRARY_MASK_DEFAULT & ~MAREA_LIBRARY_FLAG_C_STRING };

    EXPECT_EQ(fixture.MAREA_find("length"), nullptr) << "The library bit was off, so nothing was registered.";
}
