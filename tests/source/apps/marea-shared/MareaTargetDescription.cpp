// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "tests/dependencies.hpp"

#include "MareaTargetDescription.h"

#include <cstring>

TEST(MareaTargetDescription, FillsEveryTextField)
{
    MAREA_SemaTarget target{};

    MareaTargetDescriptionDetectHost(&target);

    ASSERT_NE(target.architecture, nullptr);
    ASSERT_NE(target.operatingSystem, nullptr);
    ASSERT_NE(target.compiler, nullptr);
    ASSERT_NE(target.endianness, nullptr);
}

// INFO: this build machine is confirmed x86_64 with gcc or clang (see the apply report), so sse2 is real hardware
// and toolchain support, not a guess: marea.math's auto backend needs this feature present to pick intrinsics or
// vector_extension over scalar on this machine (MAREA_G_BackendNameAvailable, lib/source/marea/sema/MAREASemaAttribute.c).
#if (defined(__GNUC__) || defined(__clang__)) && (defined(__x86_64__) || defined(_M_X64))
TEST(MareaTargetDescription, DetectsSse2OnX86_64WithGccOrClang)
{
    MAREA_SemaTarget target{};

    MareaTargetDescriptionDetectHost(&target);

    ASSERT_NE(target.features, nullptr);
    ASSERT_EQ(target.featureCount, 1);
    EXPECT_STREQ(target.features[0], "sse2");
}
#endif

// INFO: a target with neither selector keeps the empty feature list: no feature is invented for a target this
// function does not detect.
#if !((defined(__GNUC__) || defined(__clang__)) && (defined(__x86_64__) || defined(_M_X64))) && !((defined(__GNUC__) || defined(__clang__)) && defined(__aarch64__))
TEST(MareaTargetDescription, LeavesFeaturesEmptyOnAnUndetectedTarget)
{
    MAREA_SemaTarget target{};

    MareaTargetDescriptionDetectHost(&target);

    ASSERT_EQ(target.features, nullptr);
    ASSERT_EQ(target.featureCount, 0);
}
#endif

TEST(MareaTargetDescription, PointerWidthMatchesThisProcess)
{
    MAREA_SemaTarget target{};

    MareaTargetDescriptionDetectHost(&target);

    ASSERT_EQ(target.pointerWidth, static_cast<MAREA_Uinteger32>(sizeof(void *) * 8));
}

TEST(MareaTargetDescription, NullTargetDoesNotCrash)
{
    MareaTargetDescriptionDetectHost(nullptr);
}

TEST(MareaTargetDescription, ApplyFeaturesKeepsTheHostFeaturesWhenNoneIsGiven)
{
    MAREA_SemaTarget host{};
    MareaTargetDescriptionDetectHost(&host);

    MAREA_SemaTarget target = host;

    MareaTargetDescriptionApplyFeatures(&target, nullptr, 0);

    EXPECT_EQ(target.features, host.features) << "No flag means the features of the host.";

    EXPECT_EQ(target.featureCount, host.featureCount) << "No flag means the features of the host.";
}

TEST(MareaTargetDescription, ApplyFeaturesReplacesTheListWithTheGivenOne)
{
    MAREA_SemaTarget target{};
    MareaTargetDescriptionDetectHost(&target);

    const MAREA_Character8 *given[2] = { "avx2", "sse2" };

    MareaTargetDescriptionApplyFeatures(&target, given, 2);

    EXPECT_EQ(target.features, given) << "A given list replaces the detected one.";

    EXPECT_EQ(target.featureCount, 2U) << "A given list replaces the detected one.";
}

TEST(MareaTargetDescription, ApplyFeaturesDropsTheHostFeaturesForAnotherArchitecture)
{
    MAREA_SemaTarget target{};
    MareaTargetDescriptionDetectHost(&target);

    target.architecture = "riscv64";

    MareaTargetDescriptionApplyFeatures(&target, nullptr, 0);

    EXPECT_EQ(target.features, nullptr) << "The host has no say about the features of another architecture.";

    EXPECT_EQ(target.featureCount, 0U) << "The host has no say about the features of another architecture.";
}

TEST(MareaTargetDescription, ParsePointerWidthReadsAPositiveDecimalNumber)
{
    MAREA_Uinteger32 width = 0;

    EXPECT_TRUE(MareaTargetDescriptionParsePointerWidth("32", &width)) << "A decimal number is a width.";

    EXPECT_EQ(width, 32U) << "The width is the number of the text.";
}

TEST(MareaTargetDescription, ParsePointerWidthRejectsATextThatIsNotAWidth)
{
    const char *rejected[] = { "", "banana", "64bits", "-64", "+64", " 64", "0", "4294967296", "99999999999999999999" };

    for (const char *text : rejected) {
        MAREA_Uinteger32 width = 7;

        EXPECT_FALSE(MareaTargetDescriptionParsePointerWidth(text, &width)) << "Not a width: " << text;

        EXPECT_EQ(width, 7U) << "A rejected text leaves the width as it was: " << text;
    }
}
