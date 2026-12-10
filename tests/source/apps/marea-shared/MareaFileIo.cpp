// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "tests/dependencies.hpp"

#include "MareaFileIo.h"

// INFO: /dev/full accepts the open and fails when the buffered bytes reach the device, which is at the close.
#if defined(__linux__)
TEST(MareaFileIo, WriteAllFailsWhenTheCloseFails)
{
    EXPECT_FALSE(MareaFileIoWriteAll("/dev/full", "x", 1)) << "A write that the device refuses must be a failure.";
}
#endif
