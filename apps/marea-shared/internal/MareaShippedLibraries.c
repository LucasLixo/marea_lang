// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "MareaShippedLibraries.h"

#include <string.h>

#include "marea/base/MAREAArrayLibrary.h"
#include "marea/base/MAREACMemoryLibrary.h"
#include "marea/base/MAREACThreadsLibrary.h"
#include "marea/base/MAREAMemoryLibrary.h"
#include "marea/base/MAREATasksLibrary.h"
#include "marea/base/MAREATupleLibrary.h"
#include "marea/base/MAREAVectorLibrary.h"

#if defined(MAREA_APPS_HAS_MATH_LIBRARY)
    #include "marea/math/MAREAMathLibrary.h"
#endif

typedef MAREA_TypeRegistryExcept(MAREA_CALL *MareaShippedLibraryRegisterFunction)(MAREA_TypeRegistry *registry);

typedef struct MareaShippedLibrary
{
    const char *namespaceText;
    MAREA_LibraryFlag flag;
    MareaShippedLibraryRegisterFunction registerFunction;
} MareaShippedLibrary;

// INFO: one entry per shipped library that has a register function. c.character and c.string have none.
static const MareaShippedLibrary MAREA_SHIPPED_LIBRARIES[] = {
    { "marea.array", MAREA_LIBRARY_FLAG_MAREA_ARRAY, MAREA_ArrayLibraryRegister },
    { "marea.vector", MAREA_LIBRARY_FLAG_MAREA_VECTOR, MAREA_VectorLibraryRegister },
    { "marea.tuple", MAREA_LIBRARY_FLAG_MAREA_TUPLE, MAREA_TupleLibraryRegister },
    { "c.memory", MAREA_LIBRARY_FLAG_C_MEMORY, MAREA_CMemoryLibraryRegister },
    { "c.threads", MAREA_LIBRARY_FLAG_C_THREADS, MAREA_CThreadsLibraryRegister },
    { "marea.memory", MAREA_LIBRARY_FLAG_MAREA_MEMORY, MAREA_MemoryLibraryRegister },
    { "marea.tasks", MAREA_LIBRARY_FLAG_MAREA_TASKS, MAREA_TasksLibraryRegister },
#if defined(MAREA_APPS_HAS_MATH_LIBRARY)
    { "marea.math", MAREA_LIBRARY_FLAG_MAREA_MATH, MAREA_MathLibraryRegister },
#endif
};

MAREA_Boolean MareaShippedLibrariesRegister(MAREA_TypeRegistry *registry, FILE *errorStream)
{
    MAREA_IntegerSize index;

    for (index = 0; index < MAREA_ARRAY_SIZE(MAREA_SHIPPED_LIBRARIES); index = index + 1) {
        if (MAREA_SHIPPED_LIBRARIES[index].registerFunction(registry) != MAREA_TYPE_REGISTRY_EXCEPT_SUCCESS) {
            fprintf(errorStream, "error: cannot register the library '%s' (is a library it needs off in --libraries?)\n", MAREA_SHIPPED_LIBRARIES[index].namespaceText);
            return MAREA_BOOLEAN_FALSE;
        }
    }

    return MAREA_BOOLEAN_TRUE;
}

void MAREA_CALL MareaShippedLibrariesResolve(MAREA_Null userData, const MAREA_Character8 *namespaceText, MAREA_IntegerSize namespaceLength, MAREA_SemaImportResult *outResult, const MAREA_AstNode **outRoot)
{
    MAREA_LibraryMask enabledMask;
    MAREA_IntegerSize index;

    if (outRoot != NULL) {
        *outRoot = NULL;
    }

    if (outResult == NULL) {
        return;
    }

    *outResult = MAREA_SEMA_IMPORT_RESULT_NOT_FOUND;
    enabledMask = MAREA_TypeRegistryGetEnabledMask((const MAREA_TypeRegistry *)userData);

    if (namespaceText == NULL) {
        return;
    }

    for (index = 0; index < MAREA_ARRAY_SIZE(MAREA_SHIPPED_LIBRARIES); index = index + 1) {
        const MareaShippedLibrary *library = &MAREA_SHIPPED_LIBRARIES[index];
        const MAREA_IntegerSize libraryLength = (MAREA_IntegerSize)strlen(library->namespaceText);

        // INFO: the namespace itself, or a path below it cut at a dot, never a longer last segment.
        if (((enabledMask & library->flag) != MAREA_LIBRARY_FLAG_NONE) && (namespaceLength >= libraryLength) && (memcmp(namespaceText, library->namespaceText, libraryLength) == 0) && ((namespaceLength == libraryLength) || (namespaceText[libraryLength] == '.'))) {
            *outResult = MAREA_SEMA_IMPORT_RESULT_EXTERNAL;
            return;
        }
    }
}
