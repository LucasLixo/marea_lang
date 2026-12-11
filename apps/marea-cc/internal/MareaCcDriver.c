// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

// INFO: access and stat are POSIX, which strict C11 hides without this request.
#if !defined(_WIN32)
    #define _POSIX_C_SOURCE 200809L
#endif

#include "MareaCcDriver.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#if !defined(_WIN32)
    #include <sys/stat.h>
    #include <sys/wait.h>
    #include <unistd.h>
#endif

#include "marea/base/MAREAArena.h"
#include "marea/base/MAREADiagnostic.h"
#include "marea/ir/MAREAIr.h"
#include "marea/cgen/MAREACgen.h"

#include "MareaDiagnosticPrinter.h"
#include "MareaFileIo.h"
#include "MareaFrontend.h"

// INFO: Appended to the generated C text of an executable, because cgen writes the function main of the unit as f_main and never a C main. The stub is for a unit with no main, so that the executable still links. A trap leaves the result with no meaning, so it prints and exits 1.
static const char MAREA_CC_STUB_MAIN[] = "\nint main(void)\n{\n    return 0;\n}\n";
static const char MAREA_CC_RESULT_MAIN[] = "\n#include <stdio.h>\n\nint main(void)\n{\n    marea_rt_trap marea_trap = MAREA_RT_TRAP_NONE;\n    int32_t marea_result = f_main(&marea_trap);\n\n    if (marea_trap != MAREA_RT_TRAP_NONE) {\n        fprintf(stderr, \"error: trap %d\\n\", (int)marea_trap);\n        return 1;\n    }\n\n    return (int)marea_result;\n}\n";
static const char MAREA_CC_PLAIN_MAIN[] = "\n#include <stdio.h>\n\nint main(void)\n{\n    marea_rt_trap marea_trap = MAREA_RT_TRAP_NONE;\n\n    f_main(&marea_trap);\n\n    if (marea_trap != MAREA_RT_TRAP_NONE) {\n        fprintf(stderr, \"error: trap %d\\n\", (int)marea_trap);\n        return 1;\n    }\n\n    return 0;\n}\n";

// INFO: Lowers inputPath to IR then runs cgen, leaving the generated text in outText/outLength (owned by arena). Shared by MareaCcDriverGenerateC and MareaCcDriverCompile.
static MAREA_Boolean MareaCcDriverGenerateText(const char *inputPath, MAREA_LibraryMask libraryMask, MAREA_SemaSettings settings, const MAREA_SemaTarget *target, const MAREA_Character8 *const *includeDirectories, MAREA_IntegerSize includeDirectoryCount, MAREA_Arena *arena, MAREA_DiagnosticSink *sink, FILE *errorStream, const MAREA_Character8 **outText, MAREA_IntegerSize *outLength, const char **outMain)
{
    const MAREA_IrNode *irModule;
    MAREA_Boolean hasResult;
    const MAREA_TypeRegistry *registry;
    MAREA_CgenContext *cgenContext;

    if (!MareaFrontendLowerToIr(inputPath, libraryMask, settings, target, includeDirectories, includeDirectoryCount, arena, sink, errorStream, &irModule, &registry)) {
        return MAREA_BOOLEAN_FALSE;
    }

    if (MAREA_CgenContextCreate(arena, sink, &cgenContext) != MAREA_CGEN_EXCEPT_SUCCESS || MAREA_CgenContextSetTypeRegistry(cgenContext, registry) != MAREA_CGEN_EXCEPT_SUCCESS) {
        fprintf(errorStream, "error: cannot create the cgen context\n");
        return MAREA_BOOLEAN_FALSE;
    }

    if (MAREA_CgenGenerateModule(cgenContext, irModule, outText, outLength) != MAREA_CGEN_EXCEPT_SUCCESS || MAREA_DiagnosticSinkGetErrorCount(sink) != 0) {
        MareaDiagnosticPrinterPrint(sink, errorStream);
        return MAREA_BOOLEAN_FALSE;
    }

    if (!MareaFrontendFindEntryPoint(irModule, &hasResult)) {
        *outMain = MAREA_CC_STUB_MAIN;
    } else {
        *outMain = hasResult ? MAREA_CC_RESULT_MAIN : MAREA_CC_PLAIN_MAIN;
    }

    return MAREA_BOOLEAN_TRUE;
}

// INFO: writes the generated text, and the C main of an executable, to the file that the C compiler reads.
static MAREA_Boolean MareaCcDriverWriteTemporary(const char *path, const MAREA_Character8 *text, MAREA_IntegerSize length, const char *mainText, MareaCcEmitMode emit)
{
    FILE *file;
    MAREA_Boolean isWritten;

    file = fopen(path, "wb");

    if (file == NULL) {
        return MAREA_BOOLEAN_FALSE;
    }

    isWritten = fwrite(text, 1, (size_t)length, file) == (size_t)length ? MAREA_BOOLEAN_TRUE : MAREA_BOOLEAN_FALSE;

    if (emit == MAREA_CC_EMIT_EXECUTABLE && fputs(mainText, file) == EOF) {
        isWritten = MAREA_BOOLEAN_FALSE;
    }

    if (fclose(file) != 0) {
        isWritten = MAREA_BOOLEAN_FALSE;
    }

    return isWritten;
}

// INFO: formats into a heap string of the exact size, so no path or flag list is ever cut. The caller frees it.
static char *MareaCcDriverFormat(const char *format, ...)
{
    va_list arguments;
    int length;
    char *text;

    va_start(arguments, format);
    length = vsnprintf(NULL, 0, format, arguments);
    va_end(arguments);

    if (length < 0) {
        return NULL;
    }

    text = (char *)malloc((size_t)length + 1);

    if (text != NULL) {
        va_start(arguments, format);
        vsnprintf(text, (size_t)length + 1, format, arguments);
        va_end(arguments);
    }

    return text;
}

// INFO: returns text as one shell word on the heap. The POSIX shell expands nothing between single quotes; cmd.exe knows double quotes only.
static char *MareaCcDriverQuote(const char *text)
{
#if defined(_WIN32)
    return MareaCcDriverFormat("\"%s\"", text);
#else
    char *quoted;
    char *cursor;

    // INFO: the worst case is a text of quotes only, each one written as the four bytes '\''.
    quoted = (char *)malloc(strlen(text) * 4 + 3);

    if (quoted == NULL) {
        return NULL;
    }

    cursor = quoted;
    *cursor++ = '\'';

    for (; *text != '\0'; text = text + 1) {
        if (*text == '\'') {
            memcpy(cursor, "'\\''", 4);
            cursor = cursor + 4;
        } else {
            *cursor++ = *text;
        }
    }

    *cursor++ = '\'';
    *cursor = '\0';

    return quoted;
#endif
}

// INFO: builds the whole compiler command, or returns null when the memory ends. The flags stay unquoted, since the shell splits them.
static char *MareaCcDriverBuildCommand(const char *compilerPath, const char *cflags, const char *sourcePath, const char *outputPath, MareaCcEmitMode emit)
{
    char *quotedCompiler;
    char *quotedSource;
    char *quotedOutput;
    char *command;

    quotedCompiler = MareaCcDriverQuote(compilerPath);
    quotedSource = MareaCcDriverQuote(sourcePath);
    quotedOutput = MareaCcDriverQuote(outputPath);
    command = NULL;

    // INFO: a function that uses "**" or "%" on a float calls pow or fmod, so a linked executable needs libm; an object does not link.
    if (quotedCompiler != NULL && quotedSource != NULL && quotedOutput != NULL) {
        command = MareaCcDriverFormat("%s -std=c11 %s %s %s -o %s %s", quotedCompiler, emit == MAREA_CC_EMIT_OBJECT ? "-c" : "", cflags != NULL ? cflags : "", quotedSource, quotedOutput, emit == MAREA_CC_EMIT_OBJECT ? "" : "-lm");
    }

    free(quotedCompiler);
    free(quotedSource);
    free(quotedOutput);

    return command;
}

// INFO: system gives a wait status on POSIX and the exit code on Windows. A process that did not exit keeps the raw status.
static int MareaCcDriverExitCode(int status)
{
#if defined(_WIN32)
    return status;
#else
    return WIFEXITED(status) ? WEXITSTATUS(status) : status;
#endif
}

MAREA_Boolean MareaCcDriverGenerateC(const char *inputPath, const char *outputPath, MAREA_LibraryMask libraryMask, MAREA_SemaSettings settings, const MAREA_SemaTarget *target, const MAREA_Character8 *const *includeDirectories, MAREA_IntegerSize includeDirectoryCount, FILE *errorStream)
{
    MAREA_Arena *arena;
    MAREA_DiagnosticSink *sink;
    const MAREA_Character8 *text;
    MAREA_IntegerSize textLength;
    const char *mainText;
    MAREA_Boolean result;

    if (MAREA_ArenaCreate(0, &arena) != MAREA_ARENA_EXCEPT_SUCCESS) {
        fprintf(errorStream, "error: cannot create the arena\n");
        return MAREA_BOOLEAN_FALSE;
    }

    if (MAREA_DiagnosticSinkCreate(arena, &sink) != MAREA_DIAGNOSTIC_EXCEPT_SUCCESS) {
        MAREA_ArenaDestroy(arena);
        fprintf(errorStream, "error: cannot create the diagnostic sink\n");
        return MAREA_BOOLEAN_FALSE;
    }

    result = MAREA_BOOLEAN_FALSE;

    if (MareaCcDriverGenerateText(inputPath, libraryMask, settings, target, includeDirectories, includeDirectoryCount, arena, sink, errorStream, &text, &textLength, &mainText)) {
        if (!MareaFileIoWriteAll(outputPath, text, textLength)) {
            fprintf(errorStream, "error: cannot write '%s'\n", outputPath);
        } else {
            result = MAREA_BOOLEAN_TRUE;
        }
    }

    MAREA_ArenaDestroy(arena);
    return result;
}

// INFO: a compiler is a regular file that this process can run. Windows has no execute bit, so a file that opens is enough there.
static MAREA_Boolean MareaCcDriverCanRun(const char *path)
{
#if defined(_WIN32)
    FILE *probe = fopen(path, "rb");

    if (probe == NULL) {
        return MAREA_BOOLEAN_FALSE;
    }

    fclose(probe);
    return MAREA_BOOLEAN_TRUE;
#else
    struct stat information;

    return (stat(path, &information) == 0 && S_ISREG(information.st_mode) && access(path, X_OK) == 0) ? MAREA_BOOLEAN_TRUE : MAREA_BOOLEAN_FALSE;
#endif
}

MAREA_Boolean MareaCcDriverDetectCompiler(char **outPath)
{
    static const char *const CANDIDATES[] = { "clang", "gcc" };
    const char *pathEnvironment;
    MAREA_IntegerSize candidateIndex;

    pathEnvironment = getenv("PATH");

    if (pathEnvironment == NULL) {
        return MAREA_BOOLEAN_FALSE;
    }

    for (candidateIndex = 0; candidateIndex < (MAREA_IntegerSize)MAREA_ARRAY_SIZE(CANDIDATES); candidateIndex = candidateIndex + 1) {
        char *pathCopy;
        char *directory;

        pathCopy = (char *)malloc(strlen(pathEnvironment) + 1);

        if (pathCopy == NULL) {
            return MAREA_BOOLEAN_FALSE;
        }

        memcpy(pathCopy, pathEnvironment, strlen(pathEnvironment) + 1);
        directory = strtok(pathCopy, ":");

        while (directory != NULL) {
            char candidatePath[4096];

            if (((size_t)snprintf(candidatePath, sizeof(candidatePath), "%s/%s", directory, CANDIDATES[candidateIndex])) < sizeof(candidatePath)) {
                if (MareaCcDriverCanRun(candidatePath)) {
                    free(pathCopy);
                    *outPath = (char *)malloc(strlen(candidatePath) + 1);

                    if (*outPath == NULL) {
                        return MAREA_BOOLEAN_FALSE;
                    }

                    memcpy(*outPath, candidatePath, strlen(candidatePath) + 1);
                    return MAREA_BOOLEAN_TRUE;
                }
            }

            directory = strtok(NULL, ":");
        }

        free(pathCopy);
    }

    return MAREA_BOOLEAN_FALSE;
}

// INFO: a null command is a command that could not be built, and system gives -1 when it cannot start the shell.
MAREA_Boolean MareaCcDriverRunCommand(const char *command, FILE *errorStream)
{
    int compilerResult;

    if (command == NULL) {
        fprintf(errorStream, "error: out of memory\n");
        return MAREA_BOOLEAN_FALSE;
    }

    compilerResult = system(command);

    if (compilerResult == -1) {
        fprintf(errorStream, "error: cannot start the C compiler\n");
        return MAREA_BOOLEAN_FALSE;
    }

    if (compilerResult != 0) {
        fprintf(errorStream, "error: the C compiler failed (exit %d)\n", MareaCcDriverExitCode(compilerResult));
        return MAREA_BOOLEAN_FALSE;
    }

    return MAREA_BOOLEAN_TRUE;
}

MAREA_Boolean MareaCcDriverCompile(const char *inputPath, const char *outputPath, MareaCcEmitMode emit, const char *ccOverride, const char *cflags, MAREA_LibraryMask libraryMask, MAREA_SemaSettings settings, const MAREA_SemaTarget *target, const MAREA_Character8 *const *includeDirectories, MAREA_IntegerSize includeDirectoryCount, FILE *errorStream)
{
    MAREA_Arena *arena;
    MAREA_DiagnosticSink *sink;
    const MAREA_Character8 *text;
    MAREA_IntegerSize textLength;
    const char *mainText;
    char *temporaryPath;
    char *detectedCompiler;
    const char *compilerPath;
    char *command;
    MAREA_Boolean succeeded;

    if (emit == MAREA_CC_EMIT_C) {
        return MareaCcDriverGenerateC(inputPath, outputPath, libraryMask, settings, target, includeDirectories, includeDirectoryCount, errorStream);
    }

    if (MAREA_ArenaCreate(0, &arena) != MAREA_ARENA_EXCEPT_SUCCESS) {
        fprintf(errorStream, "error: cannot create the arena\n");
        return MAREA_BOOLEAN_FALSE;
    }

    if (MAREA_DiagnosticSinkCreate(arena, &sink) != MAREA_DIAGNOSTIC_EXCEPT_SUCCESS) {
        MAREA_ArenaDestroy(arena);
        fprintf(errorStream, "error: cannot create the diagnostic sink\n");
        return MAREA_BOOLEAN_FALSE;
    }

    if (!MareaCcDriverGenerateText(inputPath, libraryMask, settings, target, includeDirectories, includeDirectoryCount, arena, sink, errorStream, &text, &textLength, &mainText)) {
        MAREA_ArenaDestroy(arena);
        return MAREA_BOOLEAN_FALSE;
    }

    temporaryPath = MareaCcDriverFormat("%s.marea-cc-tmp.c", outputPath);

    if (temporaryPath == NULL) {
        fprintf(errorStream, "error: out of memory\n");
        MAREA_ArenaDestroy(arena);
        return MAREA_BOOLEAN_FALSE;
    }

    if (!MareaCcDriverWriteTemporary(temporaryPath, text, textLength, mainText, emit)) {
        fprintf(errorStream, "error: cannot write '%s'\n", temporaryPath);
        remove(temporaryPath);
        free(temporaryPath);
        MAREA_ArenaDestroy(arena);
        return MAREA_BOOLEAN_FALSE;
    }

    MAREA_ArenaDestroy(arena);

    detectedCompiler = NULL;

    if (ccOverride != NULL) {
        compilerPath = ccOverride;
    } else if (MareaCcDriverDetectCompiler(&detectedCompiler)) {
        compilerPath = detectedCompiler;
    } else {
        fprintf(errorStream, "error: no C compiler found on PATH (tried clang, gcc); use --cc to override\n");
        remove(temporaryPath);
        free(temporaryPath);
        return MAREA_BOOLEAN_FALSE;
    }

    command = MareaCcDriverBuildCommand(compilerPath, cflags, temporaryPath, outputPath, emit);

    succeeded = MareaCcDriverRunCommand(command, errorStream);

    free(command);
    free(detectedCompiler);
    remove(temporaryPath);
    free(temporaryPath);

    return succeeded;
}
