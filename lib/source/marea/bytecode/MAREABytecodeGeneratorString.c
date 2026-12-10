// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "marea/internal/bytecode/MAREABytecodeGeneratorInternal.h"

#include "marea/ir/MAREAIrLayout.h"

#include <string.h>

// INFO: a string is an immutable slice of static text. Its value is a tuple of two words, the address of the text
// and its length, so the paths of a tuple carry it; the text of a literal is a string of the pool.

// INFO: the vm keeps an address in 64 bits, so a string of the bytecode has the layout of 8-byte pointers.
#define MAREA_G_VM_POINTER_SIZE MAREA_UINTEGER_64(8)

static const MAREA_Character8 MAREA_G_STRING_NAME[] = "string";

static const MAREA_Character8 *const MAREA_G_MEMBER_NAMES[] = { "data", "length" };

MAREA_BytecodeExcept MAREA_CALL MAREA_BytecodeGeneratorStringKind(MAREA_BytecodeGenerator *generator, MAREA_Uinteger32 *outAggregateIndex)
{
    for (MAREA_IntegerSize index = MAREA_INTEGER_SIZE(0); index < generator->aggregateCount; index += MAREA_INTEGER_SIZE(1)) {
        if (generator->aggregates[index].isString) {
            *outAggregateIndex = (MAREA_Uinteger32)index;

            return MAREA_BYTECODE_EXCEPT_SUCCESS;
        }
    }

    MAREA_Uinteger64 size = MAREA_UINTEGER_64(0);
    MAREA_Uinteger64 alignment = MAREA_UINTEGER_64(0);
    MAREA_Uinteger64 lengthOffset = MAREA_UINTEGER_64(0);

    if (MAREA_IrGetStringLayout(MAREA_G_VM_POINTER_SIZE, &size, &alignment, &lengthOffset) != MAREA_IR_LAYOUT_EXCEPT_SUCCESS) {
        return MAREA_BYTECODE_EXCEPT_ERROR_OUT_OF_RANGE;
    }

    MAREA_Null memory = MAREA_NULLPTR;

    if (MAREA_ArenaAllocate(generator->arena, (MAREA_ARRAY_SIZE(MAREA_G_MEMBER_NAMES) * sizeof(MAREA_BytecodeGeneratorElement)), MAREA_ALIGNOF(MAREA_BytecodeGeneratorElement), &memory) != MAREA_ARENA_EXCEPT_SUCCESS) {
        return MAREA_BYTECODE_EXCEPT_ERROR_OUT_OF_MEMORY;
    }

    MAREA_BytecodeGeneratorElement *elements = memory;

    elements[0] = (MAREA_BytecodeGeneratorElement){ .offset = MAREA_UINTEGER_64(0), .aggregate = MAREA_BYTECODE_NONE, .kind = MAREA_BYTECODE_NUMBER_KIND_UINTEGER_64 };
    elements[1] = (MAREA_BytecodeGeneratorElement){ .offset = lengthOffset, .aggregate = MAREA_BYTECODE_NONE, .kind = MAREA_BYTECODE_NUMBER_KIND_UINTEGER_64 };

    MAREA_BytecodeGeneratorAggregate made = { 0 };

    made.name = MAREA_G_STRING_NAME;
    made.nameLength = (sizeof(MAREA_G_STRING_NAME) - MAREA_INTEGER_SIZE(1));
    made.size = size;
    made.alignment = alignment;
    made.count = MAREA_ARRAY_SIZE(MAREA_G_MEMBER_NAMES);
    made.elementAggregate = MAREA_BYTECODE_NONE;
    made.isTuple = MAREA_BOOLEAN_TRUE;
    made.isString = MAREA_BOOLEAN_TRUE;
    made.elements = elements;

    MAREA_Uinteger32 word = MAREA_UINTEGER_32(0);
    MAREA_Uinteger32 nameString = MAREA_UINTEGER_32(0);

    MAREA_BYTECODE_TRY(MAREA_BytecodeGeneratorTypeIndex(generator, MAREA_BYTECODE_NUMBER_KIND_UINTEGER_64, &word));
    MAREA_BYTECODE_TRY(MAREA_BytecodeModuleAddString(generator->module, made.name, made.nameLength, &nameString));

    const MAREA_BytecodeTypeInfo INFO = {
        .size = size,
        .count = MAREA_UINTEGER_64(0),
        .name = nameString,
        .element = MAREA_BYTECODE_NONE,
        .alignment = (MAREA_Uinteger32)alignment,
        .memberCount = MAREA_UINTEGER_32(0),
        .kind = MAREA_BYTECODE_TYPE_KIND_STRUCTURE,
    };

    MAREA_BYTECODE_TRY(MAREA_BytecodeModuleAddType(generator->module, &INFO, &made.typeIndex));

    for (MAREA_IntegerSize member = MAREA_INTEGER_SIZE(0); member < MAREA_ARRAY_SIZE(MAREA_G_MEMBER_NAMES); member += MAREA_INTEGER_SIZE(1)) {
        MAREA_Uinteger32 memberName = MAREA_UINTEGER_32(0);

        MAREA_BYTECODE_TRY(MAREA_BytecodeModuleAddString(generator->module, MAREA_G_MEMBER_NAMES[member], strlen(MAREA_G_MEMBER_NAMES[member]), &memberName));

        const MAREA_BytecodeMemberInfo MEMBER_INFO = {
            .value = elements[member].offset,
            .name = memberName,
            .type = word,
        };

        MAREA_BYTECODE_TRY(MAREA_BytecodeModuleAddMember(generator->module, made.typeIndex, &MEMBER_INFO));
    }

    MAREA_Null items = MAREA_NULLPTR;

    MAREA_BYTECODE_TRY(MAREA_BytecodeGeneratorGrow(generator, generator->aggregates, &generator->aggregateCapacity, generator->aggregateCount, sizeof(MAREA_BytecodeGeneratorAggregate), MAREA_ALIGNOF(MAREA_BytecodeGeneratorAggregate), &items));

    generator->aggregates = items;
    generator->aggregates[generator->aggregateCount] = made;

    *outAggregateIndex = (MAREA_Uinteger32)generator->aggregateCount;

    generator->aggregateCount += MAREA_INTEGER_SIZE(1);

    return MAREA_BYTECODE_EXCEPT_SUCCESS;
}

static MAREA_Boolean MAREA_CALL MAREA_G_HexValue(MAREA_Character8 digit, MAREA_Uinteger8 *outValue)
{
    if ((digit >= '0') && (digit <= '9')) {
        *outValue = (MAREA_Uinteger8)(digit - '0');
    } else if ((digit >= 'a') && (digit <= 'f')) {
        *outValue = (MAREA_Uinteger8)((digit - 'a') + 10);
    } else if ((digit >= 'A') && (digit <= 'F')) {
        *outValue = (MAREA_Uinteger8)((digit - 'A') + 10);
    } else {
        return MAREA_BOOLEAN_FALSE;
    }

    return MAREA_BOOLEAN_TRUE;
}

// INFO: decodes the text between the quotes with the escapes of the lexer. The lexer already refused a bad escape, so a false result is an ir that no checked source gives.
static MAREA_Boolean MAREA_CALL MAREA_G_Decode(const MAREA_Character8 *text, MAREA_IntegerSize length, MAREA_Character8 *outBytes, MAREA_IntegerSize *outCount)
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

            if (((at + MAREA_INTEGER_SIZE(1)) >= length) || !MAREA_G_HexValue(text[at], &high) || !MAREA_G_HexValue(text[(at + MAREA_INTEGER_SIZE(1))], &low)) {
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

MAREA_BytecodeExcept MAREA_CALL MAREA_BytecodeGeneratorConstructString(MAREA_BytecodeGenerator *generator, const MAREA_IrNode *node, MAREA_Uinteger32 destinationAddress)
{
    const MAREA_Character8 *text = MAREA_IrNodeGetText(node);
    const MAREA_IntegerSize LENGTH = MAREA_IrNodeGetTextLength(node);

    if ((text == MAREA_NULLPTR) || (LENGTH < MAREA_INTEGER_SIZE(2)) || (text[0] != '"') || (text[(LENGTH - MAREA_INTEGER_SIZE(1))] != '"')) {
        return MAREA_BytecodeGeneratorFail(generator, node, MAREA_BYTECODE_DIAGNOSTIC_CODE_UNSUPPORTED_CONSTRUCT, "A string literal has no quotes.");
    }

    MAREA_Null memory = MAREA_NULLPTR;

    // INFO: a decoded text is never longer than the text between the quotes; one byte more keeps the request above zero.
    if (MAREA_ArenaAllocate(generator->arena, (LENGTH - MAREA_INTEGER_SIZE(1)), MAREA_INTEGER_SIZE(1), &memory) != MAREA_ARENA_EXCEPT_SUCCESS) {
        return MAREA_BYTECODE_EXCEPT_ERROR_OUT_OF_MEMORY;
    }

    MAREA_Character8 *bytes = memory;
    MAREA_IntegerSize count = MAREA_INTEGER_SIZE(0);

    if (!MAREA_G_Decode((text + MAREA_INTEGER_SIZE(1)), (LENGTH - MAREA_INTEGER_SIZE(2)), bytes, &count)) {
        return MAREA_BytecodeGeneratorFail(generator, node, MAREA_BYTECODE_DIAGNOSTIC_CODE_UNSUPPORTED_CONSTRUCT, "A string literal has an escape that is not known.");
    }

    MAREA_Uinteger32 pool = MAREA_UINTEGER_32(0);

    MAREA_BYTECODE_TRY(MAREA_BytecodeModuleAddString(generator->module, bytes, count, &pool));

    return MAREA_BytecodeGeneratorEmit(generator, MAREA_BYTECODE_OPCODE_LOAD_STRING, destinationAddress, pool, MAREA_UINTEGER_32(0), MAREA_NULLPTR);
}
