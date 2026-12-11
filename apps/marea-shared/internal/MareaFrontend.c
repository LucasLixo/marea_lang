// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "MareaFrontend.h"

#include <stdlib.h>
#include <string.h>

#include "marea/parse/MAREAParser.h"
#include "marea/sema/MAREASemaImportResolver.h"
#include "marea/sema/MAREASemaTypedAst.h"

#include "MareaDiagnosticPrinter.h"
#include "MareaFileIo.h"
#include "MareaImportResolver.h"
#include "MareaShippedLibraries.h"

char *MareaFrontendDirectoryOf(const char *path)
{
    const char *lastSlash;
    MAREA_IntegerSize length;
    char *directory;

    lastSlash = strrchr(path, '/');

    if (lastSlash == NULL) {
        directory = (char *)malloc(2);

        if (directory != NULL) {
            directory[0] = '.';
            directory[1] = '\0';
        }

        return directory;
    }

    // INFO: the slash of a file at the root is the directory itself.
    length = lastSlash == path ? 1 : (MAREA_IntegerSize)(lastSlash - path);
    directory = (char *)malloc(length + 1);

    if (directory != NULL) {
        memcpy(directory, path, length);
        directory[length] = '\0';
    }

    return directory;
}

MAREA_LexExcept MareaFrontendLexFile(MAREA_Arena *arena, MAREA_DiagnosticSink *sink, const char *inputPath, const MAREA_Character8 *source, MAREA_IntegerSize sourceLength, MAREA_TokenList **outTokens)
{
    MAREA_LexContext *lexContext;

    if (MAREA_LexContextCreate(arena, sink, &lexContext) != MAREA_LEX_EXCEPT_SUCCESS) {
        return MAREA_LEX_EXCEPT_ERROR_NULL_POINTER;
    }

    if (MAREA_LexContextSetFileName(lexContext, (const MAREA_Character8 *)inputPath) != MAREA_LEX_EXCEPT_SUCCESS) {
        return MAREA_LEX_EXCEPT_ERROR_NULL_POINTER;
    }

    return MAREA_LexTokenize(lexContext, source, sourceLength, outTokens);
}

MAREA_Boolean MareaFrontendLowerToIr(const char *inputPath, MAREA_LibraryMask libraryMask, MAREA_SemaSettings settings, const MAREA_SemaTarget *target, const MAREA_Character8 *const *includeDirectories, MAREA_IntegerSize includeDirectoryCount, MAREA_Arena *arena, MAREA_DiagnosticSink *sink, FILE *errorStream, const MAREA_IrNode **outIrModule, const MAREA_TypeRegistry **outRegistry)
{
    const MAREA_Character8 *source;
    MAREA_IntegerSize sourceLength;
    MAREA_TokenList *tokens;
    MAREA_ParseContext *parseContext;
    const MAREA_AstNode *root;
    MAREA_TypeRegistry *registry;
    MareaImportResolverState resolverState;
    MAREA_SemaImportResolver *resolver;
    MAREA_SemaImportResolver *requireResolver;
    MAREA_SemaContext *semaContext;
    const MAREA_SemaTypedNode *typedRoot;
    MAREA_IrContext *irContext;
    char *primaryDirectory;

    if (!MareaFileIoReadAll(arena, inputPath, &source, &sourceLength)) {
        fprintf(errorStream, "error: cannot read '%s'\n", inputPath);
        return MAREA_BOOLEAN_FALSE;
    }

    if (MareaFrontendLexFile(arena, sink, inputPath, source, sourceLength, &tokens) != MAREA_LEX_EXCEPT_SUCCESS || MAREA_DiagnosticSinkGetErrorCount(sink) != 0) {
        MareaDiagnosticPrinterPrint(sink, errorStream);
        return MAREA_BOOLEAN_FALSE;
    }

    if (MAREA_ParseContextCreate(arena, sink, &parseContext) != MAREA_PARSE_EXCEPT_SUCCESS || MAREA_ParseCompilationUnit(parseContext, tokens, &root) != MAREA_PARSE_EXCEPT_SUCCESS || MAREA_DiagnosticSinkGetErrorCount(sink) != 0) {
        MareaDiagnosticPrinterPrint(sink, errorStream);
        return MAREA_BOOLEAN_FALSE;
    }

    if (MAREA_TypeRegistryCreate(arena, libraryMask, &registry) != MAREA_TYPE_REGISTRY_EXCEPT_SUCCESS) {
        fprintf(errorStream, "error: cannot create the type registry\n");
        return MAREA_BOOLEAN_FALSE;
    }

    if (!MareaShippedLibrariesRegister(registry, errorStream)) {
        return MAREA_BOOLEAN_FALSE;
    }

    // INFO: a require asks the registry of the shipped libraries; an import asks the files of the project.
    if (MAREA_SemaImportResolverCreate(arena, MareaShippedLibrariesResolve, registry, &requireResolver) != MAREA_SEMA_IMPORT_RESOLVER_EXCEPT_SUCCESS) {
        fprintf(errorStream, "error: cannot create the require resolver\n");
        return MAREA_BOOLEAN_FALSE;
    }

    primaryDirectory = MareaFrontendDirectoryOf(inputPath);
    MareaImportResolverInit(&resolverState, arena, sink, includeDirectories, includeDirectoryCount, (const MAREA_Character8 *)primaryDirectory);

    if (MAREA_SemaImportResolverCreate(arena, MareaImportResolverResolve, &resolverState, &resolver) != MAREA_SEMA_IMPORT_RESOLVER_EXCEPT_SUCCESS) {
        free(primaryDirectory);
        fprintf(errorStream, "error: cannot create the import resolver\n");
        return MAREA_BOOLEAN_FALSE;
    }

    if (MAREA_SemaContextCreate(arena, sink, resolver, &semaContext) != MAREA_SEMA_EXCEPT_SUCCESS) {
        free(primaryDirectory);
        fprintf(errorStream, "error: cannot create the sema context\n");
        return MAREA_BOOLEAN_FALSE;
    }

    if (MAREA_SemaContextSetTypeRegistry(semaContext, registry) != MAREA_SEMA_EXCEPT_SUCCESS || MAREA_SemaContextSetRequireResolver(semaContext, requireResolver) != MAREA_SEMA_EXCEPT_SUCCESS || MAREA_SemaContextSetTarget(semaContext, target) != MAREA_SEMA_EXCEPT_SUCCESS || MAREA_SemaContextSetSettings(semaContext, &settings) != MAREA_SEMA_EXCEPT_SUCCESS) {
        free(primaryDirectory);
        fprintf(errorStream, "error: cannot configure the sema context\n");
        return MAREA_BOOLEAN_FALSE;
    }

    if (MAREA_SemaCheckCompilationUnit(semaContext, root) != MAREA_SEMA_EXCEPT_SUCCESS || MAREA_DiagnosticSinkGetErrorCount(sink) != 0) {
        free(primaryDirectory);
        MareaDiagnosticPrinterPrint(sink, errorStream);
        return MAREA_BOOLEAN_FALSE;
    }

    if (MAREA_SemaBuildTypedAst(semaContext, root, &typedRoot) != MAREA_SEMA_TYPED_AST_EXCEPT_SUCCESS || MAREA_DiagnosticSinkGetErrorCount(sink) != 0) {
        free(primaryDirectory);
        MareaDiagnosticPrinterPrint(sink, errorStream);
        return MAREA_BOOLEAN_FALSE;
    }

    free(primaryDirectory);

    if (MAREA_IrContextCreate(arena, sink, &irContext) != MAREA_IR_EXCEPT_SUCCESS || MAREA_IrLowerCompilationUnit(irContext, typedRoot, outIrModule) != MAREA_IR_EXCEPT_SUCCESS || MAREA_DiagnosticSinkGetErrorCount(sink) != 0) {
        MareaDiagnosticPrinterPrint(sink, errorStream);
        return MAREA_BOOLEAN_FALSE;
    }

    if (outRegistry != NULL) {
        *outRegistry = registry;
    }

    return MAREA_BOOLEAN_TRUE;
}

MAREA_Boolean MareaFrontendFindEntryPoint(const MAREA_IrNode *irModule, MAREA_Boolean *outHasResult)
{
    MAREA_IntegerSize index;

    *outHasResult = MAREA_BOOLEAN_FALSE;

    for (index = 0; index < MAREA_IrNodeGetChildCount(irModule); index = index + 1) {
        const MAREA_IrNode *child;

        if (MAREA_IrNodeGetChildAt(irModule, index, &child) == MAREA_IR_NODE_EXCEPT_SUCCESS && MAREA_IrNodeGetKind(child) == MAREA_IR_KIND_FUNCTION_DECLARATION && MAREA_IrNodeGetTextLength(child) == 4 && memcmp(MAREA_IrNodeGetText(child), "main", 4) == 0) {
            *outHasResult = MAREA_IrNodeGetResolvedType(child) != NULL ? MAREA_BOOLEAN_TRUE : MAREA_BOOLEAN_FALSE;
            return MAREA_BOOLEAN_TRUE;
        }
    }

    return MAREA_BOOLEAN_FALSE;
}
