// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "MareaBcDriver.h"

#include <stdlib.h>
#include <string.h>

#include "marea/base/MAREAArena.h"
#include "marea/base/MAREADiagnostic.h"
#include "marea/lex/MAREALexer.h"
#include "marea/lex/MAREAToken.h"
#include "marea/lex/MAREATokenKind.h"
#include "marea/parse/MAREAParser.h"
#include "marea/parse/MAREAAst.h"
#include "marea/ir/MAREAIr.h"
#include "marea/bytecode/MAREABytecode.h"
#include "marea/bytecode/MAREABytecodeFormat.h"
#include "marea/bytecode/MAREABytecodeGenerate.h"
#include "marea/vm/MAREAVm.h"

#include "MareaDiagnosticPrinter.h"
#include "MareaFileIo.h"
#include "MareaFrontend.h"

// INFO: the listing can stay in the buffer, so only the flush tells whether it reached the stream.
static MAREA_Boolean MareaBcDriverFinishListing(FILE *outStream, FILE *errorStream)
{
    if (fflush(outStream) != 0 || ferror(outStream) != 0) {
        fprintf(errorStream, "error: cannot write the listing\n");
        return MAREA_BOOLEAN_FALSE;
    }

    return MAREA_BOOLEAN_TRUE;
}

MAREA_Boolean MareaBcDriverCompile(const char *inputPath, const char *outputPath, MAREA_LibraryMask libraryMask, MAREA_SemaSettings settings, const MAREA_SemaTarget *target, const MAREA_Character8 *const *includeDirectories, MAREA_IntegerSize includeDirectoryCount, FILE *errorStream)
{
    MAREA_Arena *arena;
    MAREA_DiagnosticSink *sink;
    const MAREA_IrNode *irModule;
    const MAREA_TypeRegistry *registry;
    MAREA_BytecodeContext *bytecodeContext;
    MAREA_BytecodeModule *bytecodeModule;
    const MAREA_Byte *bytes;
    MAREA_IntegerSize byteSize;
    MAREA_Boolean succeeded;

    if (MAREA_ArenaCreate(0, &arena) != MAREA_ARENA_EXCEPT_SUCCESS) {
        fprintf(errorStream, "error: cannot create the arena\n");
        return MAREA_BOOLEAN_FALSE;
    }

    if (MAREA_DiagnosticSinkCreate(arena, &sink) != MAREA_DIAGNOSTIC_EXCEPT_SUCCESS) {
        MAREA_ArenaDestroy(arena);
        fprintf(errorStream, "error: cannot create the diagnostic sink\n");
        return MAREA_BOOLEAN_FALSE;
    }

    succeeded = MareaFrontendLowerToIr(inputPath, libraryMask, settings, target, includeDirectories, includeDirectoryCount, arena, sink, errorStream, &irModule, &registry);

    if (!succeeded) {
        MAREA_ArenaDestroy(arena);
        return MAREA_BOOLEAN_FALSE;
    }

    if (MAREA_BytecodeContextCreate(arena, sink, &bytecodeContext) != MAREA_BYTECODE_EXCEPT_SUCCESS || MAREA_BytecodeContextSetTypeRegistry(bytecodeContext, registry) != MAREA_BYTECODE_EXCEPT_SUCCESS || MAREA_BytecodeGenerate(bytecodeContext, irModule, &bytecodeModule) != MAREA_BYTECODE_EXCEPT_SUCCESS || MAREA_DiagnosticSinkGetErrorCount(sink) != 0) {
        MareaDiagnosticPrinterPrint(sink, errorStream);
        MAREA_ArenaDestroy(arena);
        return MAREA_BOOLEAN_FALSE;
    }

    if (MAREA_BytecodeSerialize(bytecodeModule, &bytes, &byteSize) != MAREA_BYTECODE_EXCEPT_SUCCESS) {
        fprintf(errorStream, "error: cannot serialize the bytecode module\n");
        MAREA_ArenaDestroy(arena);
        return MAREA_BOOLEAN_FALSE;
    }

    if (!MareaFileIoWriteAll(outputPath, bytes, byteSize)) {
        fprintf(errorStream, "error: cannot write '%s'\n", outputPath);
        MAREA_ArenaDestroy(arena);
        return MAREA_BOOLEAN_FALSE;
    }

    MAREA_ArenaDestroy(arena);
    return MAREA_BOOLEAN_TRUE;
}

// INFO: the vm finds a function by its full name, the namespace of the module and the name, so the name of main is built in the arena.
static MAREA_Boolean MareaBcDriverCallMain(MAREA_Arena *arena, MAREA_DiagnosticSink *sink, const MAREA_IrNode *irModule, const MAREA_TypeRegistry *registry, const MAREA_BytecodeModule *module, MAREA_VmResult *outResult)
{
    MAREA_VmContext *vmContext;
    char *name;
    size_t nameSize;
    void *memory;

    nameSize = (size_t)MAREA_IrNodeGetTextLength(irModule) + sizeof(".main");

    if (MAREA_ArenaAllocate(arena, (MAREA_IntegerSize)nameSize, 1, &memory) != MAREA_ARENA_EXCEPT_SUCCESS) {
        return MAREA_BOOLEAN_FALSE;
    }

    name = (char *)memory;
    snprintf(name, nameSize, "%.*s.main", (int)MAREA_IrNodeGetTextLength(irModule), MAREA_IrNodeGetText(irModule));

    if (MAREA_VmContextCreate(arena, sink, &vmContext) != MAREA_VM_EXCEPT_SUCCESS || MAREA_VmContextSetTypeRegistry(vmContext, registry) != MAREA_VM_EXCEPT_SUCCESS) {
        return MAREA_BOOLEAN_FALSE;
    }

    return MAREA_VmCallByName(vmContext, module, (const MAREA_Character8 *)name, (MAREA_IntegerSize)(nameSize - 1), NULL, 0, outResult) == MAREA_VM_EXCEPT_SUCCESS ? MAREA_BOOLEAN_TRUE : MAREA_BOOLEAN_FALSE;
}

MAREA_Boolean MareaBcDriverRun(const char *inputPath, MAREA_LibraryMask libraryMask, MAREA_SemaSettings settings, const MAREA_SemaTarget *target, const MAREA_Character8 *const *includeDirectories, MAREA_IntegerSize includeDirectoryCount, FILE *errorStream, int *outExitCode)
{
    MAREA_Arena *arena;
    MAREA_DiagnosticSink *sink;
    const MAREA_IrNode *irModule;
    const MAREA_TypeRegistry *registry;
    MAREA_BytecodeContext *bytecodeContext;
    MAREA_BytecodeModule *module;
    MAREA_VmResult result;
    MAREA_Boolean hasResult;
    MAREA_Boolean succeeded;

    if (MAREA_ArenaCreate(0, &arena) != MAREA_ARENA_EXCEPT_SUCCESS) {
        fprintf(errorStream, "error: cannot create the arena\n");
        return MAREA_BOOLEAN_FALSE;
    }

    if (MAREA_DiagnosticSinkCreate(arena, &sink) != MAREA_DIAGNOSTIC_EXCEPT_SUCCESS) {
        MAREA_ArenaDestroy(arena);
        fprintf(errorStream, "error: cannot create the diagnostic sink\n");
        return MAREA_BOOLEAN_FALSE;
    }

    succeeded = MAREA_BOOLEAN_FALSE;

    if (!MareaFrontendLowerToIr(inputPath, libraryMask, settings, target, includeDirectories, includeDirectoryCount, arena, sink, errorStream, &irModule, &registry)) {
        MAREA_ArenaDestroy(arena);
        return MAREA_BOOLEAN_FALSE;
    }

    if (!MareaFrontendFindEntryPoint(irModule, &hasResult)) {
        fprintf(errorStream, "error: '%s' has no function 'main' to run\n", inputPath);
    } else if (MAREA_BytecodeContextCreate(arena, sink, &bytecodeContext) != MAREA_BYTECODE_EXCEPT_SUCCESS || MAREA_BytecodeContextSetTypeRegistry(bytecodeContext, registry) != MAREA_BYTECODE_EXCEPT_SUCCESS || MAREA_BytecodeGenerate(bytecodeContext, irModule, &module) != MAREA_BYTECODE_EXCEPT_SUCCESS || MAREA_DiagnosticSinkGetErrorCount(sink) != 0) {
        MareaDiagnosticPrinterPrint(sink, errorStream);
    } else if (!MareaBcDriverCallMain(arena, sink, irModule, registry, module, &result)) {
        fprintf(errorStream, "error: the vm cannot run 'main'\n");
    } else if (result.trapped) {
        fprintf(errorStream, "error: trap %d\n", (int)result.trap);
    } else {
        *outExitCode = hasResult ? (int)(MAREA_Sinteger32)result.value : 0;
        succeeded = MAREA_BOOLEAN_TRUE;
    }

    MAREA_ArenaDestroy(arena);
    return succeeded;
}

MAREA_Boolean MareaBcDriverAssemble(const char *inputPath, const char *outputPath, FILE *errorStream)
{
    MAREA_Arena *arena;
    MAREA_DiagnosticSink *sink;
    const MAREA_Character8 *text;
    MAREA_IntegerSize textLength;
    MAREA_BytecodeContext *bytecodeContext;
    MAREA_BytecodeModule *module;
    const MAREA_Byte *bytes;
    MAREA_IntegerSize byteSize;
    MAREA_Boolean result;

    if (MAREA_ArenaCreate(0, &arena) != MAREA_ARENA_EXCEPT_SUCCESS) {
        fprintf(errorStream, "error: cannot create the arena\n");
        return MAREA_BOOLEAN_FALSE;
    }

    if (MAREA_DiagnosticSinkCreate(arena, &sink) != MAREA_DIAGNOSTIC_EXCEPT_SUCCESS) {
        MAREA_ArenaDestroy(arena);
        return MAREA_BOOLEAN_FALSE;
    }

    if (!MareaFileIoReadAll(arena, inputPath, &text, &textLength)) {
        fprintf(errorStream, "error: cannot read '%s'\n", inputPath);
        MAREA_ArenaDestroy(arena);
        return MAREA_BOOLEAN_FALSE;
    }

    result = MAREA_BOOLEAN_TRUE;

    if (MAREA_BytecodeContextCreate(arena, sink, &bytecodeContext) != MAREA_BYTECODE_EXCEPT_SUCCESS || MAREA_BytecodeAssemble(bytecodeContext, text, textLength, &module) != MAREA_BYTECODE_EXCEPT_SUCCESS || MAREA_DiagnosticSinkGetErrorCount(sink) != 0) {
        MareaDiagnosticPrinterPrint(sink, errorStream);
        result = MAREA_BOOLEAN_FALSE;
    } else if (MAREA_BytecodeSerialize(module, &bytes, &byteSize) != MAREA_BYTECODE_EXCEPT_SUCCESS || !MareaFileIoWriteAll(outputPath, bytes, byteSize)) {
        fprintf(errorStream, "error: cannot write '%s'\n", outputPath);
        result = MAREA_BOOLEAN_FALSE;
    }

    MAREA_ArenaDestroy(arena);
    return result;
}

MAREA_Boolean MareaBcDriverDisassemble(const char *inputPath, const char *outputPath, FILE *errorStream)
{
    MAREA_Arena *arena;
    MAREA_DiagnosticSink *sink;
    const MAREA_Character8 *bytes;
    MAREA_IntegerSize byteSize;
    MAREA_BytecodeContext *bytecodeContext;
    MAREA_BytecodeModule *module;
    const MAREA_Character8 *text;
    MAREA_IntegerSize textLength;
    MAREA_Boolean result;

    if (MAREA_ArenaCreate(0, &arena) != MAREA_ARENA_EXCEPT_SUCCESS) {
        fprintf(errorStream, "error: cannot create the arena\n");
        return MAREA_BOOLEAN_FALSE;
    }

    if (MAREA_DiagnosticSinkCreate(arena, &sink) != MAREA_DIAGNOSTIC_EXCEPT_SUCCESS) {
        MAREA_ArenaDestroy(arena);
        return MAREA_BOOLEAN_FALSE;
    }

    if (!MareaFileIoReadAll(arena, inputPath, &bytes, &byteSize)) {
        fprintf(errorStream, "error: cannot read '%s'\n", inputPath);
        MAREA_ArenaDestroy(arena);
        return MAREA_BOOLEAN_FALSE;
    }

    result = MAREA_BOOLEAN_TRUE;

    if (MAREA_BytecodeContextCreate(arena, sink, &bytecodeContext) != MAREA_BYTECODE_EXCEPT_SUCCESS || MAREA_BytecodeDeserialize(bytecodeContext, (const MAREA_Byte *)bytes, byteSize, &module) != MAREA_BYTECODE_EXCEPT_SUCCESS || MAREA_DiagnosticSinkGetErrorCount(sink) != 0) {
        MareaDiagnosticPrinterPrint(sink, errorStream);
        result = MAREA_BOOLEAN_FALSE;
    } else if (MAREA_BytecodeDisassemble(module, &text, &textLength) != MAREA_BYTECODE_EXCEPT_SUCCESS || !MareaFileIoWriteAll(outputPath, text, textLength)) {
        fprintf(errorStream, "error: cannot write '%s'\n", outputPath);
        result = MAREA_BOOLEAN_FALSE;
    }

    MAREA_ArenaDestroy(arena);
    return result;
}

MAREA_Boolean MareaBcDriverDumpTokens(const char *inputPath, FILE *outStream, FILE *errorStream)
{
    MAREA_Arena *arena;
    MAREA_DiagnosticSink *sink;
    const MAREA_Character8 *source;
    MAREA_IntegerSize sourceLength;
    MAREA_TokenList *tokens;
    MAREA_IntegerSize count;
    MAREA_IntegerSize index;
    MAREA_Boolean result;

    if (MAREA_ArenaCreate(0, &arena) != MAREA_ARENA_EXCEPT_SUCCESS) {
        fprintf(errorStream, "error: cannot create the arena\n");
        return MAREA_BOOLEAN_FALSE;
    }

    if (MAREA_DiagnosticSinkCreate(arena, &sink) != MAREA_DIAGNOSTIC_EXCEPT_SUCCESS) {
        MAREA_ArenaDestroy(arena);
        return MAREA_BOOLEAN_FALSE;
    }

    if (!MareaFileIoReadAll(arena, inputPath, &source, &sourceLength)) {
        fprintf(errorStream, "error: cannot read '%s'\n", inputPath);
        MAREA_ArenaDestroy(arena);
        return MAREA_BOOLEAN_FALSE;
    }

    if (MareaFrontendLexFile(arena, sink, inputPath, source, sourceLength, &tokens) != MAREA_LEX_EXCEPT_SUCCESS || MAREA_DiagnosticSinkGetErrorCount(sink) != 0) {
        MareaDiagnosticPrinterPrint(sink, errorStream);
        MAREA_ArenaDestroy(arena);
        return MAREA_BOOLEAN_FALSE;
    }

    result = MAREA_BOOLEAN_TRUE;
    count = MAREA_TokenListGetCount(tokens);

    for (index = 0; index < count; index = index + 1) {
        const MAREA_Token *token;
        MAREA_SourcePosition position;

        if (MAREA_TokenListGetAt(tokens, index, &token) != MAREA_LEX_EXCEPT_SUCCESS) {
            result = MAREA_BOOLEAN_FALSE;
            break;
        }

        position = MAREA_TokenGetPosition(token);

        fprintf(
            outStream,
            "%zu: kind=%d %u:%u text=\"%.*s\"\n",
            (size_t)index,
            (int)MAREA_TokenGetKind(token),
            (unsigned int)position.line,
            (unsigned int)position.column,
            (int)MAREA_TokenGetLength(token),
            MAREA_TokenGetText(token));
    }

    if (result) {
        result = MareaBcDriverFinishListing(outStream, errorStream);
    }

    MAREA_ArenaDestroy(arena);
    return result;
}

MAREA_Boolean MareaBcDriverDumpAst(const char *inputPath, FILE *outStream, FILE *errorStream)
{
    MAREA_Arena *arena;
    MAREA_DiagnosticSink *sink;
    const MAREA_Character8 *source;
    MAREA_IntegerSize sourceLength;
    MAREA_TokenList *tokens;
    MAREA_ParseContext *parseContext;
    const MAREA_AstNode *root;
    const MAREA_Character8 *text;
    MAREA_IntegerSize textLength;
    MAREA_Boolean result;

    if (MAREA_ArenaCreate(0, &arena) != MAREA_ARENA_EXCEPT_SUCCESS) {
        fprintf(errorStream, "error: cannot create the arena\n");
        return MAREA_BOOLEAN_FALSE;
    }

    if (MAREA_DiagnosticSinkCreate(arena, &sink) != MAREA_DIAGNOSTIC_EXCEPT_SUCCESS) {
        MAREA_ArenaDestroy(arena);
        return MAREA_BOOLEAN_FALSE;
    }

    if (!MareaFileIoReadAll(arena, inputPath, &source, &sourceLength)) {
        fprintf(errorStream, "error: cannot read '%s'\n", inputPath);
        MAREA_ArenaDestroy(arena);
        return MAREA_BOOLEAN_FALSE;
    }

    result = MAREA_BOOLEAN_TRUE;

    if (MareaFrontendLexFile(arena, sink, inputPath, source, sourceLength, &tokens) != MAREA_LEX_EXCEPT_SUCCESS || MAREA_DiagnosticSinkGetErrorCount(sink) != 0) {
        MareaDiagnosticPrinterPrint(sink, errorStream);
        result = MAREA_BOOLEAN_FALSE;
    } else if (MAREA_ParseContextCreate(arena, sink, &parseContext) != MAREA_PARSE_EXCEPT_SUCCESS || MAREA_ParseCompilationUnit(parseContext, tokens, &root) != MAREA_PARSE_EXCEPT_SUCCESS || MAREA_DiagnosticSinkGetErrorCount(sink) != 0) {
        MareaDiagnosticPrinterPrint(sink, errorStream);
        result = MAREA_BOOLEAN_FALSE;
    } else if (MAREA_AstDump(arena, root, &text, &textLength) != MAREA_AST_EXCEPT_SUCCESS) {
        fprintf(errorStream, "error: cannot dump the AST\n");
        result = MAREA_BOOLEAN_FALSE;
    } else {
        fwrite(text, 1, (size_t)textLength, outStream);
        result = MareaBcDriverFinishListing(outStream, errorStream);
    }

    MAREA_ArenaDestroy(arena);
    return result;
}

MAREA_Boolean MareaBcDriverDumpIr(const char *inputPath, MAREA_LibraryMask libraryMask, MAREA_SemaSettings settings, const MAREA_SemaTarget *target, const MAREA_Character8 *const *includeDirectories, MAREA_IntegerSize includeDirectoryCount, FILE *outStream, FILE *errorStream)
{
    MAREA_Arena *arena;
    MAREA_DiagnosticSink *sink;
    const MAREA_IrNode *irModule;
    const MAREA_Character8 *text;
    MAREA_IntegerSize textLength;
    MAREA_Boolean result;

    if (MAREA_ArenaCreate(0, &arena) != MAREA_ARENA_EXCEPT_SUCCESS) {
        fprintf(errorStream, "error: cannot create the arena\n");
        return MAREA_BOOLEAN_FALSE;
    }

    if (MAREA_DiagnosticSinkCreate(arena, &sink) != MAREA_DIAGNOSTIC_EXCEPT_SUCCESS) {
        MAREA_ArenaDestroy(arena);
        return MAREA_BOOLEAN_FALSE;
    }

    result = MareaFrontendLowerToIr(inputPath, libraryMask, settings, target, includeDirectories, includeDirectoryCount, arena, sink, errorStream, &irModule, NULL);

    if (result) {
        if (MAREA_IrModuleDump(arena, irModule, &text, &textLength) != MAREA_IR_EXCEPT_SUCCESS) {
            fprintf(errorStream, "error: cannot dump the IR module\n");
            result = MAREA_BOOLEAN_FALSE;
        } else {
            fwrite(text, 1, (size_t)textLength, outStream);
            result = MareaBcDriverFinishListing(outStream, errorStream);
        }
    }

    MAREA_ArenaDestroy(arena);
    return result;
}
