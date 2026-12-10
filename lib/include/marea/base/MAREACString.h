// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#if !defined(MAREA_INCLUDE_BASE_MAREACSTRING_H)
    #define MAREA_INCLUDE_BASE_MAREACSTRING_H

    #include "marea/base/MAREACTypes.h"
    #include "marea/base/MAREAMacros.h"
    #include "marea/base/MAREAHostContext.h"
    #include "marea/base/MAREATypeRegistry.h"

MAREA_BEGIN_EXTERN_C

    /**
     * @brief A growable UTF-8 byte buffer: the runtime layout of the language's string primitive. The
     * struct is open for the same reason MAREA_HostContext is open - a host-registered C function that
     * borrows a string needs the concrete layout to read and write it directly. A zero-initialized value
     * ({ 0 }) is the valid empty string: data is null, lengthInBytes and capacityInBytes are both zero.
     * The byte buffer belongs to one MAREA_String at a time. A memcpy or an assignment of the struct
     * copies the pointer, not the bytes, so both values share the buffer: only one of them may change or
     * free it, and a grow or a free through that one leaves the other with a pointer that is not valid.
     */
    typedef struct MAREA_ALIGNED(8) MAREA_String
    {
        MAREA_Character8 *data;
        MAREA_IntegerSize lengthInBytes;
        MAREA_IntegerSize capacityInBytes;
    } MAREA_String;

    /**
     * @brief Counts the scalar values of value: every byte that is not a UTF-8 continuation byte
     * (10xxxxxx), not the raw byte count.
     * @param value String to count. Must not be null.
     * @return The scalar-value count.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Uinteger64 MAREA_CALL MAREA_CStringLength(const MAREA_String *value);

    /**
     * @brief Counts the bytes of value directly, with no UTF-8 decoding, unlike MAREA_CStringLength.
     * @param value String to count. Must not be null.
     * @return value->lengthInBytes.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Uinteger64 MAREA_CALL MAREA_CStringLengthBytes(const MAREA_String *value);

    /**
     * @brief Tells whether value has no bytes: MAREA_CStringLengthBytes(value) == 0.
     * @param value String to test. Must not be null.
     * @return MAREA_BOOLEAN_TRUE when value has zero bytes, MAREA_BOOLEAN_FALSE otherwise.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_CStringIsEmpty(const MAREA_String *value);

    /**
     * @brief Tells whether needle occurs as a contiguous run of bytes inside haystack. An empty
     * needle always occurs, even in an empty haystack.
     * @param haystack String searched. Must not be null.
     * @param needle String searched for. Must not be null.
     * @return MAREA_BOOLEAN_TRUE when needle occurs in haystack, MAREA_BOOLEAN_FALSE otherwise.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_CStringContains(const MAREA_String *haystack, const MAREA_String *needle);

    /**
     * @brief Writes a new string to result with every ASCII uppercase letter of value turned to its
     * lowercase form; every other byte, including a non-ASCII one, passes through unchanged. value is
     * never modified. The empty string lowers to the empty string with no allocation. On a failed
     * allocation, raises MAREA_HOST_TRAP_OUT_OF_MEMORY on context and leaves result the empty string.
     * @param context Context of the call, for the allocator and the trap. Must not be null.
     * @param value String to read. Must not be null and must not alias result.
     * @param result String to write the new value to. Must not be null and must not alias value.
     */
    MAREA_EXTERN_DECL void MAREA_CALL MAREA_CStringToLowercase(MAREA_HostContext * context, const MAREA_String *value, MAREA_String *result);

    /**
     * @brief Writes a new string to result with every ASCII lowercase letter of value turned to its
     * uppercase form; every other byte, including a non-ASCII one, passes through unchanged. value is
     * never modified. The empty string uppers to the empty string with no allocation. On a failed
     * allocation, raises MAREA_HOST_TRAP_OUT_OF_MEMORY on context and leaves result the empty string.
     * @param context Context of the call, for the allocator and the trap. Must not be null.
     * @param value String to read. Must not be null and must not alias result.
     * @param result String to write the new value to. Must not be null and must not alias value.
     */
    MAREA_EXTERN_DECL void MAREA_CALL MAREA_CStringToUppercase(MAREA_HostContext * context, const MAREA_String *value, MAREA_String *result);

    /**
     * @brief Appends the bytes of suffix to target, growing target's storage first when it has no room.
     * Growth doubles the capacity (at least to 4 bytes) until target's bytes plus suffix's bytes fit,
     * through MAREA_HostContextAllocate, a copy of the live bytes, and MAREA_HostContextFree of the old
     * block. On a failed grow, raises MAREA_HOST_TRAP_OUT_OF_MEMORY on context and leaves target exactly
     * as it was: no partial write. A sum of the two lengths that does not fit in the size type is a failed
     * grow too.
     * @param context Context of the call, for the allocator and the trap. Must not be null.
     * @param target String to grow and append to. Must not be null and must not alias suffix.
     * @param suffix String whose bytes are appended. Must not be null and must not alias target.
     */
    MAREA_EXTERN_DECL void MAREA_CALL MAREA_CStringAppend(MAREA_HostContext * context, MAREA_String * target, const MAREA_String *suffix);

    /**
     * @brief Sets target's length to zero. Does not touch target's capacity and does not free its block.
     * @param target String to clear. Must not be null.
     */
    MAREA_EXTERN_DECL void MAREA_CALL MAREA_CStringClear(MAREA_String * target);

    /**
     * @brief Compares left and right by byte order. A string that is a prefix of a longer one compares
     * less than it.
     * @param left First string. Must not be null.
     * @param right Second string. Must not be null.
     * @return A negative value when left sorts before right, zero when they hold the same bytes, or a
     * positive value when left sorts after right.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Sinteger32 MAREA_CALL MAREA_CStringCompare(const MAREA_String *left, const MAREA_String *right);

    /**
     * @brief Registers the library c.string: length, length_bytes, is_empty, append, clear, compare,
     * contains, to_lowercase and to_uppercase above.
     * @param registry Registry to change. Must not be null.
     * @return MAREA_TYPE_REGISTRY_EXCEPT_SUCCESS, also when the c.string library is off in the mask of
     * the registry, which then holds none of its functions; otherwise the result of the registry
     * operation that failed.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_TypeRegistryExcept MAREA_CALL MAREA_CStringRegister(MAREA_TypeRegistry * registry);

MAREA_END_EXTERN_C

#endif /* MAREA_INCLUDE_BASE_MAREACSTRING_H */
