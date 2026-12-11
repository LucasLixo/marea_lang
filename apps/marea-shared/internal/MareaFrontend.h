// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#if !defined(MAREA_APPS_SHARED_MAREAFRONTEND_H)
    #define MAREA_APPS_SHARED_MAREAFRONTEND_H

    #include <stdio.h>

    #include "marea/base/MAREACTypes.h"
    #include "marea/base/MAREAArena.h"
    #include "marea/base/MAREADiagnostic.h"
    #include "marea/base/MAREATypeRegistry.h"
    #include "marea/lex/MAREALexer.h"
    #include "marea/sema/MAREASema.h"
    #include "marea/ir/MAREAIr.h"

MAREA_BEGIN_EXTERN_C

    /**
     * @brief Returns the directory part of path (all before the last '/'), or "." when path has no '/'.
     * @param path NUL-terminated file path. Must not be null.
     * @return A heap-allocated copy that the caller frees, or null when the allocation fails.
     */
    char *MareaFrontendDirectoryOf(const char *path);

    /**
     * @brief Lexes source with inputPath as the file name of every position, not the "<source>" default.
     * @param arena Arena that owns the tokens. Must not be null.
     * @param sink Diagnostic sink of the lexer. Must not be null.
     * @param inputPath Path the source was read from. It must live as long as the positions do.
     * @param source Source text. Must not be null.
     * @param sourceLength Byte count of source.
     * @param outTokens Receives the token list. Must not be null.
     * @return The result of the lexer.
     */
    MAREA_LexExcept MareaFrontendLexFile(MAREA_Arena * arena, MAREA_DiagnosticSink * sink, const char *inputPath, const MAREA_Character8 *source, MAREA_IntegerSize sourceLength, MAREA_TokenList **outTokens);

    /**
     * @brief Runs lex, parse, sema and ir on inputPath. It stops at the first stage with an error and
     * prints the diagnostics of the sink to errorStream.
     * @param inputPath Path of the ".marea" source file. Must not be null.
     * @param libraryMask Library mask given to MAREA_TypeRegistryCreate. Every shipped library whose bit is on
     * is registered, and a require of its namespace is external.
     * @param settings Build settings given to MAREA_SemaContextSetSettings.
     * @param target Target description given to MAREA_SemaContextSetTarget. Must not be null.
     * @param includeDirectories Import search directories, in order. May be null when
     * includeDirectoryCount is 0.
     * @param includeDirectoryCount Number of entries in includeDirectories.
     * @param arena Arena that owns the result. Must not be null.
     * @param sink Diagnostic sink of every stage. Must not be null.
     * @param errorStream Stream every diagnostic is printed to. Must not be null.
     * @param outIrModule Receives the IR module on success. Must not be null.
     * @param outRegistry Receives the registry of the shipped libraries on success, which the backends need.
     * It lives in arena. May be null.
     * @return MAREA_BOOLEAN_TRUE on success, MAREA_BOOLEAN_FALSE otherwise.
     */
    MAREA_Boolean MareaFrontendLowerToIr(const char *inputPath, MAREA_LibraryMask libraryMask, MAREA_SemaSettings settings, const MAREA_SemaTarget *target, const MAREA_Character8 *const *includeDirectories, MAREA_IntegerSize includeDirectoryCount, MAREA_Arena *arena, MAREA_DiagnosticSink *sink, FILE *errorStream, const MAREA_IrNode **outIrModule, const MAREA_TypeRegistry **outRegistry);

    /**
     * @brief Tells whether a lowered unit has the entry point, the top-level function main. Sema already checked its
     * signature: no parameter, and a result of sinteger32 or nothing. A method named main is not the entry point.
     * @param irModule Module that MareaFrontendLowerToIr gave. Must not be null.
     * @param outHasResult Receives MAREA_BOOLEAN_TRUE when main returns a value. Must not be null.
     * @return MAREA_BOOLEAN_TRUE when the unit has a main.
     */
    MAREA_Boolean MareaFrontendFindEntryPoint(const MAREA_IrNode *irModule, MAREA_Boolean *outHasResult);

MAREA_END_EXTERN_C

#endif /* MAREA_APPS_SHARED_MAREAFRONTEND_H */
