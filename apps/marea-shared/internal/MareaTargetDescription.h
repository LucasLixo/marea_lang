// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#if !defined(MAREA_APPS_SHARED_MAREATARGETDESCRIPTION_H)
    #define MAREA_APPS_SHARED_MAREATARGETDESCRIPTION_H

    #include "marea/base/MAREACTypes.h"
    #include "marea/sema/MAREASema.h"

MAREA_BEGIN_EXTERN_C

    /**
     * @brief Fills target with the host this tool itself was compiled for: architecture, operating
     * system, compiler, endianness and pointer width, detected once from the tool's own compile-time
     * predefined macros. features/featureCount hold sse2 or neon when the compiler of the tool has it,
     * and are empty on any other target.
     * @param target Target to fill. Must not be null.
     */
    void MareaTargetDescriptionDetectHost(MAREA_SemaTarget * target);

    /**
     * @brief Applies the --target-feature flags to a target that MareaTargetDescriptionDetectHost filled
     * and that the other --target-* flags may have changed. A given list replaces the detected one. With
     * no list, the detected features stay, unless the architecture is no longer the one of the host.
     * @param target Target to change. Must not be null.
     * @param features Given feature names. May be null when featureCount is 0. The target keeps the
     * pointer, so the list must outlive it.
     * @param featureCount Number of entries in features.
     */
    void MareaTargetDescriptionApplyFeatures(MAREA_SemaTarget * target, const MAREA_Character8 *const *features, MAREA_IntegerSize featureCount);

    /**
     * @brief Reads the value of --target-pointer-width: decimal digits only, from 1 to the largest
     * uinteger32.
     * @param text NUL-terminated value. Must not be null.
     * @param outWidth Receives the width. Must not be null. Left unchanged on failure.
     * @return MAREA_BOOLEAN_TRUE on success, MAREA_BOOLEAN_FALSE otherwise.
     */
    MAREA_Boolean MareaTargetDescriptionParsePointerWidth(const char *text, MAREA_Uinteger32 *outWidth);

MAREA_END_EXTERN_C

#endif /* MAREA_APPS_SHARED_MAREATARGETDESCRIPTION_H */
