// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "tests/MAREAMallocFault.hpp"

#if MAREA_TESTS_CAN_FAIL_MALLOC

    #include <atomic>
    #include <cstddef>

namespace
{

    std::atomic<bool> MAREA_G_FAIL_EVERY{ false };
    std::atomic<long> MAREA_G_CALLS_LEFT{ 0 };
    std::atomic<bool> MAREA_G_CALL_FAILED{ false };

} // namespace

extern "C" void *__libc_malloc(std::size_t size);

extern "C" void *malloc(std::size_t size) noexcept
{
    if (MAREA_G_FAIL_EVERY.load()) {
        return nullptr;
    }

    if ((MAREA_G_CALLS_LEFT.load() > 0) && (MAREA_G_CALLS_LEFT.fetch_sub(1) == 1)) {
        MAREA_G_CALL_FAILED.store(true);

        return nullptr;
    }

    return __libc_malloc(size);
}

void MAREA_failEveryMalloc(bool fail)
{
    MAREA_G_FAIL_EVERY.store(fail);
}

void MAREA_failMallocCall(long call)
{
    if (call > 0) {
        MAREA_G_CALL_FAILED.store(false);
    }

    MAREA_G_CALLS_LEFT.store(call);
}

bool MAREA_mallocCallFailed()
{
    return MAREA_G_CALL_FAILED.load();
}

#endif
