// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "MareaCommandLine.h"

MAREA_Boolean MareaCommandLineAppend(const char **entries, MAREA_IntegerSize capacity, MAREA_IntegerSize *count, const char *value, const char *flag, FILE *errorStream)
{
    if (*count >= capacity) {
        fprintf(errorStream, "error: too many %s entries (at most %" MAREA_PRINT_UNSIGNED_INTEGER_SIZE ")\n", flag, capacity);
        return MAREA_BOOLEAN_FALSE;
    }

    entries[*count] = value;
    *count = *count + 1;

    return MAREA_BOOLEAN_TRUE;
}

MAREA_Boolean MareaCommandLineIsInputPath(const char *argument)
{
    return (argument[0] != '\0' && argument[0] != '-') ? MAREA_BOOLEAN_TRUE : MAREA_BOOLEAN_FALSE;
}
