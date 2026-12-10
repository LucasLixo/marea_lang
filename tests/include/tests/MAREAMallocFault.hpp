// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#if !defined(MAREA_TESTS_MAREAMALLOCFAULT_HPP)
    #define MAREA_TESTS_MAREAMALLOCFAULT_HPP

    #include <cstdlib>

    #if defined(__GLIBC__) && defined(__linux__)
        #define MAREA_TESTS_CAN_FAIL_MALLOC 1
    #else
        #define MAREA_TESTS_CAN_FAIL_MALLOC 0
    #endif

    #if MAREA_TESTS_CAN_FAIL_MALLOC

void MAREA_failEveryMalloc(bool fail);

void MAREA_failMallocCall(long call);

bool MAREA_mallocCallFailed();

    #endif

#endif
