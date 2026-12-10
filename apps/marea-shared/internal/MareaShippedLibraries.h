// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#if !defined(MAREA_APPS_SHARED_MAREASHIPPEDLIBRARIES_H)
    #define MAREA_APPS_SHARED_MAREASHIPPEDLIBRARIES_H

    #include <stdio.h>

    #include "marea/base/MAREACTypes.h"
    #include "marea/base/MAREATypeRegistry.h"
    #include "marea/parse/MAREAAst.h"
    #include "marea/sema/MAREASemaImportResolver.h"

MAREA_BEGIN_EXTERN_C

    /**
     * @brief Calls the register function of every library the language ships. A library whose bit is off in
     * the enabled mask of registry registers nothing. marea.math registers only when the tools link marea::math.
     * @param registry Registry to fill. Must not be null.
     * @param errorStream Stream that receives one message when a library cannot register. Must not be null.
     * @return MAREA_BOOLEAN_TRUE when every library registered, MAREA_BOOLEAN_FALSE at the first failure, for
     * example a library whose dependency is off in the mask.
     */
    MAREA_Boolean MareaShippedLibrariesRegister(MAREA_TypeRegistry * registry, FILE * errorStream);

    /**
     * @brief The require resolver of the tools: answers MAREA_SEMA_IMPORT_RESULT_EXTERNAL for the namespace of
     * a shipped library whose bit is on in the enabled mask of the registry, and for every path below it, and
     * MAREA_SEMA_IMPORT_RESULT_NOT_FOUND for every other namespace. It gives no tree.
     * @param userData The MAREA_TypeRegistry whose enabled mask is read. Null knows no library.
     * @param namespaceText Dotted namespace, not NUL terminated.
     * @param namespaceLength Byte count of namespaceText.
     * @param outResult Receives the answer. Null makes the call do nothing.
     * @param outRoot Receives null when it is not null.
     */
    void MAREA_CALL MareaShippedLibrariesResolve(MAREA_Null userData, const MAREA_Character8 *namespaceText, MAREA_IntegerSize namespaceLength, MAREA_SemaImportResult *outResult, const MAREA_AstNode **outRoot);

MAREA_END_EXTERN_C

#endif /* MAREA_APPS_SHARED_MAREASHIPPEDLIBRARIES_H */
