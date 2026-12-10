// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "marea/internal/sema/MAREASemaInternal.h"

#include <string.h>

MAREA_SemaExcept MAREA_CALL MAREA_SemaContextCreate(MAREA_Arena *arena, MAREA_DiagnosticSink *sink, MAREA_SemaImportResolver *resolver, MAREA_SemaContext **outContext)
{
    if (arena == MAREA_NULLPTR) {
        return MAREA_SEMA_EXCEPT_ERROR_NULL_POINTER;
    }

    if (sink == MAREA_NULLPTR) {
        return MAREA_SEMA_EXCEPT_ERROR_NULL_POINTER;
    }

    if (resolver == MAREA_NULLPTR) {
        return MAREA_SEMA_EXCEPT_ERROR_NULL_POINTER;
    }

    if (outContext == MAREA_NULLPTR) {
        return MAREA_SEMA_EXCEPT_ERROR_NULL_POINTER;
    }

    MAREA_Null memory = MAREA_NULLPTR;

    if (MAREA_ArenaAllocate(arena, sizeof(MAREA_SemaContext), MAREA_ALIGNOF(MAREA_SemaContext), &memory) != MAREA_ARENA_EXCEPT_SUCCESS) {
        return MAREA_SEMA_EXCEPT_ERROR_OUT_OF_MEMORY;
    }

    MAREA_SemaContext *context = memory;

    context->arena = arena;
    context->sink = sink;
    context->resolver = resolver;
    context->requireResolver = MAREA_NULLPTR;
    context->typeRegistry = MAREA_NULLPTR;
    context->target = MAREA_NULLPTR;
    context->settings = MAREA_NULLPTR;
    context->includeResolver = MAREA_NULLPTR;
    context->shippedLibrarySource = MAREA_BOOLEAN_FALSE;
    context->reportResult = MAREA_SEMA_EXCEPT_SUCCESS;
    context->covers = (MAREA_SemaCoverTable){ 0 };
    context->names = (MAREA_SemaNameTable){ 0 };
    context->generics = (MAREA_SemaNameTable){ 0 };
    context->locals = (MAREA_SemaNameTable){ 0 };
    context->references = (MAREA_SemaNameTable){ 0 };
    context->readOnly = (MAREA_SemaNameTable){ 0 };
    context->captures = (MAREA_SemaCaptureTable){ 0 };
    context->forkBody = MAREA_NULLPTR;
    context->captureLocalBase = 0;
    context->localStart = 0;
    context->localStartBinders = 0;
    context->functionLocalStart = 0;
    context->root = MAREA_NULLPTR;
    context->function = MAREA_NULLPTR;
    context->implementation = MAREA_NULLPTR;
    context->parent = MAREA_NULLPTR;
    context->parentIndex = 0;
    context->selfDepth = 0;
    context->instantiationDepth = 0;
    context->forkDepth = 0;
    context->partitionDepth = 0;
    context->loopDepth = 0;
    context->unsafeDepth = 0;

    *outContext = context;

    return MAREA_SEMA_EXCEPT_SUCCESS;
}

MAREA_Arena *MAREA_CALL MAREA_SemaContextGetArena(const MAREA_SemaContext *context)
{
    if (context == MAREA_NULLPTR) {
        return MAREA_NULLPTR;
    }

    return context->arena;
}

MAREA_DiagnosticSink *MAREA_CALL MAREA_SemaContextGetDiagnostics(const MAREA_SemaContext *context)
{
    if (context == MAREA_NULLPTR) {
        return MAREA_NULLPTR;
    }

    return context->sink;
}

MAREA_SemaImportResolver *MAREA_CALL MAREA_SemaContextGetImportResolver(const MAREA_SemaContext *context)
{
    if (context == MAREA_NULLPTR) {
        return MAREA_NULLPTR;
    }

    return context->resolver;
}

MAREA_SemaExcept MAREA_CALL MAREA_SemaContextSetRequireResolver(MAREA_SemaContext *context, MAREA_SemaImportResolver *registry)
{
    if (context == MAREA_NULLPTR) {
        return MAREA_SEMA_EXCEPT_ERROR_NULL_POINTER;
    }

    context->requireResolver = registry;

    return MAREA_SEMA_EXCEPT_SUCCESS;
}

MAREA_SemaImportResolver *MAREA_CALL MAREA_SemaContextGetRequireResolver(const MAREA_SemaContext *context)
{
    if (context == MAREA_NULLPTR) {
        return MAREA_NULLPTR;
    }

    return context->requireResolver;
}

MAREA_SemaExcept MAREA_CALL MAREA_SemaContextSetTypeRegistry(MAREA_SemaContext *context, const MAREA_TypeRegistry *registry)
{
    if (context == MAREA_NULLPTR) {
        return MAREA_SEMA_EXCEPT_ERROR_NULL_POINTER;
    }

    context->typeRegistry = registry;

    return MAREA_SEMA_EXCEPT_SUCCESS;
}

const MAREA_TypeRegistry *MAREA_CALL MAREA_SemaContextGetTypeRegistry(const MAREA_SemaContext *context)
{
    if (context == MAREA_NULLPTR) {
        return MAREA_NULLPTR;
    }

    return context->typeRegistry;
}

MAREA_SemaExcept MAREA_CALL MAREA_SemaContextSetTarget(MAREA_SemaContext *context, const MAREA_SemaTarget *target)
{
    if (context == MAREA_NULLPTR) {
        return MAREA_SEMA_EXCEPT_ERROR_NULL_POINTER;
    }

    context->target = target;

    return MAREA_SEMA_EXCEPT_SUCCESS;
}

const MAREA_SemaTarget *MAREA_CALL MAREA_SemaContextGetTarget(const MAREA_SemaContext *context)
{
    return (context == MAREA_NULLPTR) ? MAREA_NULLPTR : context->target;
}

MAREA_SemaExcept MAREA_CALL MAREA_SemaContextSetShippedLibrarySource(MAREA_SemaContext *context, MAREA_Boolean value)
{
    if (context == MAREA_NULLPTR) {
        return MAREA_SEMA_EXCEPT_ERROR_NULL_POINTER;
    }

    context->shippedLibrarySource = value;

    return MAREA_SEMA_EXCEPT_SUCCESS;
}

MAREA_SemaExcept MAREA_CALL MAREA_SemaContextSetSettings(MAREA_SemaContext *context, const MAREA_SemaSettings *settings)
{
    if (context == MAREA_NULLPTR) {
        return MAREA_SEMA_EXCEPT_ERROR_NULL_POINTER;
    }

    context->settings = settings;

    return MAREA_SEMA_EXCEPT_SUCCESS;
}

const MAREA_SemaSettings *MAREA_CALL MAREA_SemaContextGetSettings(const MAREA_SemaContext *context)
{
    return (context == MAREA_NULLPTR) ? MAREA_NULLPTR : context->settings;
}

MAREA_SemaExcept MAREA_CALL MAREA_SemaContextSetIncludeResolver(MAREA_SemaContext *context, const MAREA_SemaIncludeResolver *resolver)
{
    if (context == MAREA_NULLPTR) {
        return MAREA_SEMA_EXCEPT_ERROR_NULL_POINTER;
    }

    context->includeResolver = resolver;

    return MAREA_SEMA_EXCEPT_SUCCESS;
}

const MAREA_SemaIncludeResolver *MAREA_CALL MAREA_SemaContextGetIncludeResolver(const MAREA_SemaContext *context)
{
    return (context == MAREA_NULLPTR) ? MAREA_NULLPTR : context->includeResolver;
}

void MAREA_CALL MAREA_SemaReport(MAREA_SemaContext *context, MAREA_SemaDiagnosticCode code, MAREA_SourcePosition position, const MAREA_Character8 *message)
{
    const MAREA_DiagnosticExcept RESULT = MAREA_DiagnosticSinkAdd(context->sink, (MAREA_Uinteger32)code, MAREA_DIAGNOSTIC_SEVERITY_ERROR, position, message);

    if ((RESULT == MAREA_DIAGNOSTIC_EXCEPT_SUCCESS) || (context->reportResult != MAREA_SEMA_EXCEPT_SUCCESS)) {
        return;
    }

    context->reportResult = (RESULT == MAREA_DIAGNOSTIC_EXCEPT_ERROR_NULL_POINTER) ? MAREA_SEMA_EXCEPT_ERROR_NULL_POINTER : MAREA_SEMA_EXCEPT_ERROR_OUT_OF_MEMORY;
}

MAREA_SemaExcept MAREA_CALL MAREA_SemaReportNamed(MAREA_SemaContext *context, MAREA_SemaDiagnosticCode code, MAREA_SourcePosition position, const MAREA_Character8 *prefix, const MAREA_Character8 *name, MAREA_IntegerSize nameLength)
{
    const MAREA_IntegerSize PREFIX_LENGTH = strlen(prefix);

    // ERROR: a total that does not fit in MAREA_IntegerSize would allocate a small block and then copy past it.
    if (nameLength > ((MAREA_INTEGER_SIZE_MAXIMUM - PREFIX_LENGTH) - MAREA_INTEGER_SIZE(4))) {
        return MAREA_SEMA_EXCEPT_ERROR_OUT_OF_MEMORY;
    }

    MAREA_Null memory = MAREA_NULLPTR;

    if (MAREA_ArenaAllocate(context->arena, ((PREFIX_LENGTH + nameLength) + MAREA_INTEGER_SIZE(4)), MAREA_ALIGNOF(MAREA_Character8), &memory) != MAREA_ARENA_EXCEPT_SUCCESS) {
        return MAREA_SEMA_EXCEPT_ERROR_OUT_OF_MEMORY;
    }

    MAREA_Character8 *message = memory;

    memcpy(message, prefix, PREFIX_LENGTH);
    message[PREFIX_LENGTH] = ' ';
    message[(PREFIX_LENGTH + MAREA_INTEGER_SIZE(1))] = '\'';
    memcpy(((message + PREFIX_LENGTH) + MAREA_INTEGER_SIZE(2)), name, nameLength);
    message[((PREFIX_LENGTH + nameLength) + MAREA_INTEGER_SIZE(2))] = '\'';
    message[((PREFIX_LENGTH + nameLength) + MAREA_INTEGER_SIZE(3))] = '\0';

    MAREA_SemaReport(context, code, position, message);

    return context->reportResult;
}

// INFO: the message is the parts written one after the other, built in the arena of the context.
MAREA_SemaExcept MAREA_CALL MAREA_SemaReportParts(MAREA_SemaContext *context, MAREA_SemaDiagnosticCode code, MAREA_SourcePosition position, const MAREA_Character8 *const *parts, const MAREA_IntegerSize *lengths, MAREA_IntegerSize count)
{
    MAREA_IntegerSize total = 1;

    for (MAREA_IntegerSize index = 0; index < count; ++index) {
        // ERROR: a total that does not fit in MAREA_IntegerSize would allocate a small block and then copy past it.
        if (lengths[index] > (MAREA_INTEGER_SIZE_MAXIMUM - total)) {
            return MAREA_SEMA_EXCEPT_ERROR_OUT_OF_MEMORY;
        }

        total += lengths[index];
    }

    MAREA_Null memory = MAREA_NULLPTR;

    if (MAREA_ArenaAllocate(context->arena, total, MAREA_ALIGNOF(MAREA_Character8), &memory) != MAREA_ARENA_EXCEPT_SUCCESS) {
        return MAREA_SEMA_EXCEPT_ERROR_OUT_OF_MEMORY;
    }

    MAREA_Character8 *message = memory;

    MAREA_IntegerSize used = 0;

    for (MAREA_IntegerSize index = 0; index < count; ++index) {
        memcpy((message + used), parts[index], lengths[index]);

        used += lengths[index];
    }

    message[used] = '\0';

    MAREA_SemaReport(context, code, position, message);

    return context->reportResult;
}

MAREA_SemaExcept MAREA_CALL MAREA_SemaVisit(MAREA_SemaContext *context, const MAREA_AstNode *node)
{
    if (node == MAREA_NULLPTR) {
        return MAREA_SEMA_EXCEPT_SUCCESS;
    }

    // INFO: a node the parser could not build is skipped whole, so no check reads a broken shape.
    if (MAREA_AstNodeGetKind(node) == MAREA_AST_KIND_ERROR_NODE) {
        return MAREA_SEMA_EXCEPT_SUCCESS;
    }

    const MAREA_SemaExcept attributesResult = MAREA_SemaCheckAttributes(context, node);

    if (attributesResult != MAREA_SEMA_EXCEPT_SUCCESS) {
        return attributesResult;
    }

    const MAREA_AstNode *parent = context->parent;

    const MAREA_IntegerSize parentIndex = context->parentIndex;

    // INFO: the move frame opens before the scope, so a name that a for or a partition binds is not a local of the frame.
    MAREA_SemaMoveFrame moveFrame = { 0 };

    const MAREA_SemaExcept moveResult = MAREA_SemaMoveEnter(context, node, &moveFrame);

    if (moveResult != MAREA_SEMA_EXCEPT_SUCCESS) {
        return moveResult;
    }

    MAREA_SemaScopeMark mark = { 0 };

    const MAREA_SemaExcept scopeResult = MAREA_SemaScopeEnter(context, node, &mark);

    if (scopeResult != MAREA_SEMA_EXCEPT_SUCCESS) {
        return scopeResult;
    }

    MAREA_SemaExcept result = MAREA_SEMA_EXCEPT_SUCCESS;

    const MAREA_AstKind kind = MAREA_AstNodeGetKind(node);

    // INFO: a fork_join block is a jump barrier too, the same as a partition body, so a loop outside it is not a target of a break or continue that stands directly in the block, and MAREA_SemaScopeLeave restores the saved mark once this block ends.
    if (kind == MAREA_AST_KIND_FORK_JOIN_BLOCK) {
        context->loopDepth = 0;
    }

    MAREA_Boolean entered = MAREA_BOOLEAN_FALSE;

    if (result == MAREA_SEMA_EXCEPT_SUCCESS) {
        result = MAREA_SemaCheckDuplicateNames(context, node);
    }

    if (result == MAREA_SEMA_EXCEPT_SUCCESS) {
        result = MAREA_SemaCheckBinderNames(context, node);
    }

    if (result == MAREA_SEMA_EXCEPT_SUCCESS) {
        result = MAREA_SemaCheckOwnership(context, node);
    }

    if (result == MAREA_SEMA_EXCEPT_SUCCESS) {
        result = MAREA_SemaCheckLifecycle(context, node);
    }

    if (result == MAREA_SEMA_EXCEPT_SUCCESS) {
        result = MAREA_SemaCheckControlFlow(context, node);
    }

    if (result == MAREA_SEMA_EXCEPT_SUCCESS) {
        MAREA_IntegerSize binderFirst = 0;

        MAREA_IntegerSize binderEnd = 0;

        // INFO: the expressions of a statement that declares a name are its header, which does not see that name.
        if (MAREA_SemaBinderRange(node, &binderFirst, &binderEnd) == MAREA_BOOLEAN_TRUE) {
            const MAREA_SemaBinderWindow WINDOW = MAREA_SemaHideBinders(context, mark);

            result = MAREA_SemaCheckExpressions(context, node);

            MAREA_SemaShowBinders(context, WINDOW);
        } else {
            result = MAREA_SemaCheckExpressions(context, node);
        }
    }

    if (result == MAREA_SEMA_EXCEPT_SUCCESS) {
        result = MAREA_SemaMoveCheckUse(context, node, parent, parentIndex);
    }

    if (result == MAREA_SEMA_EXCEPT_SUCCESS) {
        result = MAREA_SemaCaptureBody(context, node, parent);
    }

    if (result == MAREA_SEMA_EXCEPT_SUCCESS) {
        result = MAREA_SemaCheckBorrowedSource(context, node);
    }

    if (result != MAREA_SEMA_EXCEPT_SUCCESS) {
        // INFO: an out-of-memory result from the ownership check ends the visit of this node.
    } else if (kind == MAREA_AST_KIND_NAMED_TYPE) {
        result = MAREA_SemaCheckNamedType(context, node);

        if (result == MAREA_SEMA_EXCEPT_SUCCESS) {
            result = MAREA_SemaCheckVisibility(context, node);
        }

        if (result == MAREA_SEMA_EXCEPT_SUCCESS) {
            result = MAREA_SemaInstantiationEnter(context, node, &entered);
        }
    } else if (kind == MAREA_AST_KIND_MEMBER_ACCESS) {
        result = MAREA_SemaCheckVisibility(context, node);
    } else if (kind == MAREA_AST_KIND_LITERAL_VALUE) {
        result = MAREA_SemaCheckVisibility(context, node);

        if (result == MAREA_SEMA_EXCEPT_SUCCESS) {
            result = MAREA_SemaCheckInlineRunLiteral(context, node);
        }

        if (result == MAREA_SEMA_EXCEPT_SUCCESS) {
            result = MAREA_SemaCheckTupleLiteral(context, node);
        }
    } else if (kind == MAREA_AST_KIND_INDEX_ACCESS) {
        result = MAREA_SemaCheckInlineRunIndex(context, node);

        if (result == MAREA_SEMA_EXCEPT_SUCCESS) {
            result = MAREA_SemaCheckTupleIndex(context, node);
        }

        if (result == MAREA_SEMA_EXCEPT_SUCCESS) {
            result = MAREA_SemaCheckIndexOperator(context, node);
        }
    } else if (kind == MAREA_AST_KIND_FIELD_DECLARATION) {
        result = MAREA_SemaCheckOpaqueField(context, node);
    } else if (kind == MAREA_AST_KIND_WHERE_CLAUSE) {
        result = MAREA_SemaCheckWhereClause(context, node);
    } else if (kind == MAREA_AST_KIND_CALL_EXPRESSION) {
        result = MAREA_SemaCheckLifecycleCall(context, node);

        if (result == MAREA_SEMA_EXCEPT_SUCCESS) {
            result = MAREA_SemaCheckCall(context, node);
        }
    } else if (kind == MAREA_AST_KIND_MACRO_CALL) {
        result = MAREA_SemaCheckMacro(context, node);

        if (result == MAREA_SEMA_EXCEPT_SUCCESS) {
            result = MAREA_SemaCheckMacroEvaluation(context, node);
        }
    } else if ((kind == MAREA_AST_KIND_UNARY_EXPRESSION) && (MAREA_AstNodeGetOperator(node) == MAREA_TOKEN_KIND_KEYWORD_SPAWN)) {
        result = MAREA_SemaCheckSpawn(context, node);
    } else if (kind == MAREA_AST_KIND_PARTITION_STATEMENT) {
        result = MAREA_SemaCheckPartition(context, node);
    } else if ((kind == MAREA_AST_KIND_BREAK_STATEMENT) || (kind == MAREA_AST_KIND_CONTINUE_STATEMENT) || (kind == MAREA_AST_KIND_RETURN_STATEMENT)) {
        result = MAREA_SemaCheckJump(context, node);
    }

    const MAREA_IntegerSize count = MAREA_AstNodeGetChildCount(node);

    for (MAREA_IntegerSize index = 0; ((index < count) && (result == MAREA_SEMA_EXCEPT_SUCCESS)); ++index) {
        const MAREA_AstNode *child = MAREA_NULLPTR;

        if (MAREA_AstNodeGetChildAt(node, index, &child) != MAREA_AST_EXCEPT_SUCCESS) {
            continue;
        }

        MAREA_SemaMoveChildEnter(context, node, child, &moveFrame);

        context->parent = node;
        context->parentIndex = index;

        if (MAREA_SemaIsBinderHeader(node, index) == MAREA_BOOLEAN_TRUE) {
            const MAREA_SemaBinderWindow WINDOW = MAREA_SemaHideBinders(context, mark);

            result = MAREA_SemaVisit(context, child);

            MAREA_SemaShowBinders(context, WINDOW);
        } else {
            result = MAREA_SemaVisit(context, child);
        }

        if (result == MAREA_SEMA_EXCEPT_SUCCESS) {
            result = MAREA_SemaMoveChildLeave(context, node, child, &moveFrame);
        }
    }

    context->parent = parent;
    context->parentIndex = parentIndex;

    if (result == MAREA_SEMA_EXCEPT_SUCCESS) {
        MAREA_SemaMoveRecord(context, node);
    }

    MAREA_SemaMoveLeave(context, node, &moveFrame);

    MAREA_SemaInstantiationLeave(context, entered);

    MAREA_SemaScopeLeave(context, mark);

    // INFO: a local lives in the block that holds it, so it is recorded after the scope of its own node ends.
    if ((result == MAREA_SEMA_EXCEPT_SUCCESS) && (kind == MAREA_AST_KIND_LOCAL_DECLARATION)) {
        result = MAREA_SemaDeclareLocal(context, node);
    }

    return result;
}

MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckCompilationUnit(MAREA_SemaContext *context, const MAREA_AstNode *root)
{
    if (context == MAREA_NULLPTR) {
        return MAREA_SEMA_EXCEPT_ERROR_NULL_POINTER;
    }

    if (root == MAREA_NULLPTR) {
        return MAREA_SEMA_EXCEPT_ERROR_NULL_POINTER;
    }

    context->covers = (MAREA_SemaCoverTable){ 0 };
    context->names = (MAREA_SemaNameTable){ 0 };
    context->generics = (MAREA_SemaNameTable){ 0 };
    context->locals = (MAREA_SemaNameTable){ 0 };
    context->references = (MAREA_SemaNameTable){ 0 };
    context->readOnly = (MAREA_SemaNameTable){ 0 };
    context->captures = (MAREA_SemaCaptureTable){ 0 };
    context->forkBody = MAREA_NULLPTR;
    context->captureLocalBase = 0;
    context->root = root;
    context->function = MAREA_NULLPTR;
    context->implementation = MAREA_NULLPTR;
    context->parent = MAREA_NULLPTR;
    context->parentIndex = 0;
    context->selfDepth = 0;
    context->instantiationDepth = 0;
    context->forkDepth = 0;
    context->partitionDepth = 0;
    context->loopDepth = 0;
    context->unsafeDepth = 0;

    const MAREA_SemaExcept namesResult = MAREA_SemaCheckNamespaceAndNames(context, root);

    if (namesResult != MAREA_SEMA_EXCEPT_SUCCESS) {
        return namesResult;
    }

    const MAREA_SemaExcept declarationsResult = MAREA_SemaCheckDeclarations(context, root);

    if (declarationsResult != MAREA_SEMA_EXCEPT_SUCCESS) {
        return declarationsResult;
    }

    const MAREA_SemaExcept cyclesResult = MAREA_SemaCheckConstantCycles(context, root);

    if (cyclesResult != MAREA_SEMA_EXCEPT_SUCCESS) {
        return cyclesResult;
    }

    const MAREA_SemaExcept VISIT_RESULT = MAREA_SemaVisit(context, root);

    return (VISIT_RESULT != MAREA_SEMA_EXCEPT_SUCCESS) ? VISIT_RESULT : context->reportResult;
}
