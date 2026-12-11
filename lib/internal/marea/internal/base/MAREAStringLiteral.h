// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#if !defined(MAREA_INTERNAL_BASE_MAREASTRINGLITERAL_H)
    #define MAREA_INTERNAL_BASE_MAREASTRINGLITERAL_H

    #include "marea/base/MAREACTypes.h"
    #include "marea/base/MAREAMacros.h"

MAREA_BEGIN_EXTERN_C

    /**
     * @brief Reads one hexadecimal digit of an escape.
     * @param digit The character to read.
     * @param outValue Receives the value of the digit. Must not be null.
     * @return True, or false when digit is not a hexadecimal digit.
     */
    MAREA_NODISCARD MAREA_FORCE_INLINE MAREA_Boolean MAREA_CALL MAREA_StringLiteralHexValue(const MAREA_Character8 digit, MAREA_Uinteger8 *outValue)
    {
        if ((digit >= '0') && (digit <= '9')) {
            *outValue = (MAREA_Uinteger8)(digit - '0');
        } else if ((digit >= 'a') && (digit <= 'f')) {
            *outValue = (MAREA_Uinteger8)((digit - 'a') + MAREA_UINTEGER_8(10));
        } else if ((digit >= 'A') && (digit <= 'F')) {
            *outValue = (MAREA_Uinteger8)((digit - 'A') + MAREA_UINTEGER_8(10));
        } else {
            return MAREA_BOOLEAN_FALSE;
        }

        return MAREA_BOOLEAN_TRUE;
    }

    /**
     * @brief Decodes the text between the quotes of a string literal with the escapes of the lexer, the one
     * decoder of every backend.
     * @param text The characters between the quotes. Must not be null.
     * @param length The count of characters in text.
     * @param outBytes Receives the bytes. Holds length bytes at least. Must not be null.
     * @param outCount Receives the count of bytes. Must not be null.
     * @return True, or false for a bad escape. The lexer refuses a bad escape, so no checked source gives false.
     */
    MAREA_NODISCARD MAREA_FORCE_INLINE MAREA_Boolean MAREA_CALL MAREA_StringLiteralDecode(const MAREA_Character8 *text, MAREA_IntegerSize length, MAREA_Character8 *outBytes, MAREA_IntegerSize *outCount)
    {
        MAREA_IntegerSize count = MAREA_INTEGER_SIZE(0);
        MAREA_IntegerSize at = MAREA_INTEGER_SIZE(0);

        while (at < length) {
            if (text[at] != '\\') {
                outBytes[count] = text[at];
                count += MAREA_INTEGER_SIZE(1);
                at += MAREA_INTEGER_SIZE(1);

                continue;
            }

            if ((at + MAREA_INTEGER_SIZE(1)) >= length) {
                return MAREA_BOOLEAN_FALSE;
            }

            const MAREA_Character8 ESCAPE = text[(at + MAREA_INTEGER_SIZE(1))];

            at += MAREA_INTEGER_SIZE(2);

            switch (ESCAPE) {
            case 'n':
                outBytes[count] = '\n';
                break;
            case 't':
                outBytes[count] = '\t';
                break;
            case 'r':
                outBytes[count] = '\r';
                break;
            case '0':
                outBytes[count] = '\0';
                break;
            case '\\':
                outBytes[count] = '\\';
                break;
            case '"':
                outBytes[count] = '"';
                break;
            case 'x':
            {
                MAREA_Uinteger8 high = MAREA_UINTEGER_8(0);
                MAREA_Uinteger8 low = MAREA_UINTEGER_8(0);

                if (((at + MAREA_INTEGER_SIZE(1)) >= length) || !MAREA_StringLiteralHexValue(text[at], &high) || !MAREA_StringLiteralHexValue(text[(at + MAREA_INTEGER_SIZE(1))], &low)) {
                    return MAREA_BOOLEAN_FALSE;
                }

                outBytes[count] = (MAREA_Character8)((high << MAREA_UINTEGER_8(4)) | low);
                at += MAREA_INTEGER_SIZE(2);

                break;
            }
            default:
                return MAREA_BOOLEAN_FALSE;
            }

            count += MAREA_INTEGER_SIZE(1);
        }

        *outCount = count;

        return MAREA_BOOLEAN_TRUE;
    }

MAREA_END_EXTERN_C

#endif /* MAREA_INTERNAL_BASE_MAREASTRINGLITERAL_H */
