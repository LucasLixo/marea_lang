// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#if !defined(MAREA_APPS_SHARED_MAREACOMMANDLINE_H)
    #define MAREA_APPS_SHARED_MAREACOMMANDLINE_H

    #include <stdio.h>

    #include "marea/base/MAREACTypes.h"

MAREA_BEGIN_EXTERN_C

    /**
     * @brief Adds value to the end of a repeatable flag's list (--include, --target-feature) that has a fixed
     * capacity.
     * @param entries List of capacity entries. Must not be null.
     * @param capacity Number of entries the list can hold.
     * @param count Number of entries in use. Must not be null. It goes up by one on success.
     * @param value Value to add.
     * @param flag Name of the flag, for the message. Must not be null.
     * @param errorStream Stream that receives the message when the list is full. Must not be null.
     * @return MAREA_BOOLEAN_TRUE when value was added, MAREA_BOOLEAN_FALSE when the list is full.
     */
    MAREA_Boolean MareaCommandLineAppend(const char **entries, MAREA_IntegerSize capacity, MAREA_IntegerSize *count, const char *value, const char *flag, FILE *errorStream);

    /**
     * @brief Tells if an argument that no flag took can be the input path. An argument that starts with '-'
     * is an unknown flag, and an empty argument is no path.
     * @param argument The argument. Must not be null.
     * @return MAREA_BOOLEAN_TRUE when argument can be the input path.
     */
    MAREA_Boolean MareaCommandLineIsInputPath(const char *argument);

MAREA_END_EXTERN_C

#endif /* MAREA_APPS_SHARED_MAREACOMMANDLINE_H */
