// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#if !defined(MAREA_INTERNAL_IR_MAREAIRINTERNAL_H)
    #define MAREA_INTERNAL_IR_MAREAIRINTERNAL_H

    #include "marea/base/MAREACTypes.h"
    #include "marea/base/MAREAMacros.h"
    #include "marea/base/MAREAArena.h"
    #include "marea/base/MAREADiagnostic.h"
    #include "marea/base/MAREASourcePosition.h"
    #include "marea/ir/MAREAIr.h"
    #include "marea/ir/MAREAIrKind.h"
    #include "marea/ir/MAREAIrLayout.h"
    #include "marea/ir/MAREAIrNode.h"
    #include "marea/lex/MAREATokenKind.h"
    #include "marea/parse/MAREAAst.h"
    #include "marea/parse/MAREAAstKind.h"
    #include "marea/sema/MAREASemaTypedAst.h"

MAREA_BEGIN_EXTERN_C

    /**
     * @brief One alias of the unit: a local name and the original text it stands for. The texts point into the
     * source, or into the arena for a joined path. A function type alias has no original text. hasArguments is set
     * when the written right side carries type arguments, which the lowered name does not keep.
     */
    typedef struct MAREA_IrAlias
    {
        const MAREA_Character8 *local;
        const MAREA_Character8 *original;
        MAREA_IntegerSize localLength;
        MAREA_IntegerSize originalLength;
        MAREA_Boolean isImport;
        MAREA_Boolean isFunction;
        MAREA_Boolean hasArguments;
    } MAREA_IrAlias;

    /**
     * @brief One local that is in scope: the name as written and the name that the IR gives it. The two differ only
     * for a declaration that hides another one of the same name. An entry with a null name is no local: it only
     * keeps a declaration from taking the name as written, and a read passes it by.
     */
    typedef struct MAREA_IrLocalName
    {
        const MAREA_Character8 *source;
        const MAREA_Character8 *name;
        MAREA_IntegerSize sourceLength;
        MAREA_IntegerSize nameLength;
    } MAREA_IrLocalName;

    /**
     * @brief Body of the opaque ir context: the arena and the sink it was created with, and the typed root
     * of the unit that is being lowered, which tells whether the unit binds a name of its own. The root is null
     * when no unit is being lowered. The alias table is built once per unit; function is the typed function that
     * is being lowered, or null at module level. loopCount is the number of for-range loops that the function
     * being lowered has started so far; it names their hidden bounds apart and restarts at zero for each function. switchCount and
     * returnCount do the same for the hidden locals of a switch and of a hoisted return value. locals is the stack of
     * the locals that are in scope, innermost last, and shadowCount numbers the renamed ones of the function. selfName is
     * the type that Self stands for while a default is filled at a call, and null at any other time.
     */
    struct MAREA_IrContext
    {
        MAREA_Arena *arena;
        MAREA_DiagnosticSink *sink;
        const MAREA_SemaTypedNode *unit;
        const MAREA_SemaTypedNode *function;
        MAREA_IrAlias *aliases;
        MAREA_IntegerSize aliasCount;
        MAREA_IntegerSize loopCount;
        MAREA_IntegerSize switchCount;
        MAREA_IntegerSize returnCount;
        MAREA_IrLocalName *locals;
        MAREA_IntegerSize localCount;
        MAREA_IntegerSize localCapacity;
        MAREA_IntegerSize shadowCount;
        const MAREA_Character8 *selfName;
        MAREA_IntegerSize selfLength;
    };

    /**
     * @brief Body of the opaque layout entry. The numbers are copies of the values of sema. offsets holds one slot for
     * each member, then, for an enum, the offsets of the fields of the variants, one run for each variant in order,
     * the same order sema uses. variantFieldCounts holds one count for each variant, and is null for a structure. An
     * undecided entry has no offsets and no counts.
     */
    struct MAREA_IrLayout
    {
        MAREA_Uinteger64 size;
        MAREA_Uinteger64 alignment;
        MAREA_Uinteger64 tagSize;
        const MAREA_Character8 *name;
        MAREA_Uinteger64 *offsets;
        MAREA_IntegerSize *variantFieldCounts;
        MAREA_IntegerSize nameLength;
        MAREA_IntegerSize memberCount;
        MAREA_IrLayoutKind kind;
        MAREA_SemaMeasureVerdict verdict;
        MAREA_SemaMeasureReason reason;
    };

    /**
     * @brief The layout table of one module: its entries, in the declaration order.
     */
    typedef struct MAREA_IrLayoutTable
    {
        MAREA_IrLayout *entries;
        MAREA_IntegerSize count;
    } MAREA_IrLayoutTable;

    /**
     * @brief One structure or enum declaration that lowering made a node of: the typed declaration that carries the
     * layout of sema, and the IR node it lowered to.
     */
    typedef struct MAREA_IrLayoutSource
    {
        const MAREA_SemaTypedNode *typed;
        const MAREA_IrNode *node;
    } MAREA_IrLayoutSource;

    /**
     * @brief Body of the opaque IR node. Position, text, operator and flags are copied from the AST node
     * at creation so that a desugared node can override them. layouts is the layout table, set only on a MODULE.
     */
    struct MAREA_IrNode
    {
        MAREA_SourcePosition position;
        const MAREA_Character8 *text;
        const MAREA_Character8 *typeName;
        const MAREA_Character8 *resolvedType;
        MAREA_IrNode **children;
        const MAREA_IrLayoutTable *layouts;
        MAREA_IntegerSize typeNameLength;
        MAREA_IntegerSize resolvedTypeLength;
        MAREA_IntegerSize childCount;
        MAREA_IntegerSize childCapacity;
        MAREA_Uinteger32 textLength;
        MAREA_Uinteger32 flags;
        MAREA_TokenKind operatorKind;
        MAREA_IrKind kind;
        MAREA_Boolean externalCall;
        MAREA_Boolean destroyOperator;
    };

    /**
     * @brief Creates a node of a kind, copying position, text, operator and flags from an AST node.
     * @param context Context that owns the arena. Must not be null.
     * @param kind Kind of the new node.
     * @param astNode AST node to copy from. Must not be null.
     * @param outNode Receives the new node. Must not be null.
     * @return MAREA_IR_EXCEPT_SUCCESS, ERROR_NULL_POINTER when an argument is null, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_IrExcept MAREA_CALL MAREA_IrNodeCreate(MAREA_IrContext * context, MAREA_IrKind kind, const MAREA_AstNode *astNode, MAREA_IrNode **outNode);

    /**
     * @brief Appends a child to a node, growing its child array in the arena.
     * @param context Context that owns the arena. Must not be null.
     * @param parent Node that receives the child. Must not be null.
     * @param child Child to append. Must not be null.
     * @return MAREA_IR_EXCEPT_SUCCESS, ERROR_NULL_POINTER when an argument is null, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_IrExcept MAREA_CALL MAREA_IrNodeAppendChild(MAREA_IrContext * context, MAREA_IrNode * parent, MAREA_IrNode * child);

    /**
     * @brief Sets the type name of a node, read off a typed node, with every alias lowered to its original. A
     * null node does nothing.
     * @param context Context that owns the arena and the alias table. Must not be null.
     * @param node Node to change.
     * @param typedNode Typed node whose type name is copied. Null leaves the node without a type name.
     * @return MAREA_IR_EXCEPT_SUCCESS, ERROR_NULL_POINTER when context is null, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_IrExcept MAREA_CALL MAREA_IrNodeSetTypeNameFromTyped(MAREA_IrContext * context, MAREA_IrNode * node, const MAREA_SemaTypedNode *typedNode);

    /**
     * @brief Sets the resolved type of a node, a copy in the arena of the text that
     * MAREA_SemaTypedNodeGetResolvedType gives for a typed node. A null node does nothing.
     * @param context Context that owns the arena. Must not be null.
     * @param node Node to change.
     * @param typedNode Typed node whose resolved type is copied.
     * @param outTyped Receives true when sema gave a type and the node carries it, otherwise false. May be null.
     * @return MAREA_IR_EXCEPT_SUCCESS, ERROR_NULL_POINTER when context is null, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_IrExcept MAREA_CALL MAREA_IrNodeSetResolvedTypeFromTyped(MAREA_IrContext * context, MAREA_IrNode * node, const MAREA_SemaTypedNode *typedNode, MAREA_Boolean *outTyped);

    /**
     * @brief Gives a node the resolved type of another node. The text is shared, not copied: it lives in the arena,
     * and no node ever changes it. A null node, a null source or a source with no resolved type does nothing.
     * @param node Node to change.
     * @param source Node whose resolved type is shared.
     */
    MAREA_EXTERN_DECL void MAREA_CALL MAREA_IrNodeShareResolvedType(MAREA_IrNode * node, const MAREA_IrNode *source);

    /**
     * @brief Sets the type name of a node to the head of its resolved type: the text before the first type
     * argument, a dotted name kept whole (`array<sinteger32,4>` gives `array`). The name points into the resolved
     * type, so it lives as long as that text does. A node with no resolved type, or a function type, which has
     * no head name, is left without a type name. A null node does nothing.
     * @param node Node to change.
     */
    MAREA_EXTERN_DECL void MAREA_CALL MAREA_IrNodeSetTypeNameFromResolved(MAREA_IrNode * node);

    /**
     * @brief Sets the resolved type of a node to a text that outlives the arena, such as a string literal. A null
     * node does nothing.
     * @param node Node to change.
     * @param text Static text of the type. Must not be null.
     */
    MAREA_EXTERN_DECL void MAREA_CALL MAREA_IrNodeSetResolvedTypeStatic(MAREA_IrNode * node, const MAREA_Character8 *text);

    /**
     * @brief Reads the type name of an AST type node: the text span of the qualified name of a
     * NAMED_TYPE, a pointer into the source with no type arguments.
     * @param type AST type node. Null or a FUNCTION_TYPE gives false.
     * @param outText Receives the name text. Must not be null.
     * @param outLength Receives the byte length of outText. Must not be null.
     * @return MAREA_BOOLEAN_TRUE when a name was found, otherwise MAREA_BOOLEAN_FALSE.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_IrAstTypeName(const MAREA_AstNode *type, const MAREA_Character8 **outText, MAREA_IntegerSize *outLength);

    /**
     * @brief Reads the text span of a QUALIFIED_NAME: from its first segment to its last, a pointer into the
     * source, so a dotted name stays whole.
     * @param name AST QUALIFIED_NAME node. Null or another kind gives false.
     * @param outText Receives the name text. Must not be null.
     * @param outLength Receives the byte length of outText. Must not be null.
     * @return MAREA_BOOLEAN_TRUE when a name was found, otherwise MAREA_BOOLEAN_FALSE.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_IrAstQualifiedNameSpan(const MAREA_AstNode *name, const MAREA_Character8 **outText, MAREA_IntegerSize *outLength);

    /**
     * @brief Sets the type name of a node from an AST type node. A NAMED_TYPE gives the text of its
     * qualified name, a pointer into the source with no type arguments. Any other node leaves the
     * node without a type name. Every alias is lowered to its original.
     * @param context Context that owns the arena and the alias table. Must not be null.
     * @param node Node to change.
     * @param type AST type node. Null leaves the node without a type name.
     * @return MAREA_IR_EXCEPT_SUCCESS, ERROR_NULL_POINTER when context is null, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_IrExcept MAREA_CALL MAREA_IrNodeSetTypeNameFromAst(MAREA_IrContext * context, MAREA_IrNode * node, const MAREA_AstNode *type);

    /**
     * @brief Sets the text of a node to a name, qualified as qualifier.name when a qualifier is given.
     * The qualified text is a copy in the arena; an unqualified text points into the source.
     * @param context Context that owns the arena. Must not be null.
     * @param node Node to change. Must not be null.
     * @param qualifier Qualifier text, or null for none.
     * @param qualifierLength Byte length of qualifier.
     * @param name Name text. Must not be null.
     * @param nameLength Byte length of name.
     * @return MAREA_IR_EXCEPT_SUCCESS, ERROR_NULL_POINTER when an argument is null, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_IrExcept MAREA_CALL MAREA_IrNodeSetQualifiedText(MAREA_IrContext * context, MAREA_IrNode * node, const MAREA_Character8 *qualifier, MAREA_IntegerSize qualifierLength, const MAREA_Character8 *name, MAREA_IntegerSize nameLength);

    /**
     * @brief Returns one typed child of a typed node, or null when the index is out of range.
     * @param typed Typed node to query. Null returns null.
     * @param index Zero-based child index.
     * @return The typed child, or null.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL const MAREA_SemaTypedNode *MAREA_CALL MAREA_IrTypedChildAt(const MAREA_SemaTypedNode *typed, MAREA_IntegerSize index);

    /**
     * @brief Returns the first typed child whose AST kind is kind, or null when there is none.
     * @param typed Typed node to query. Null returns null.
     * @param kind AST kind to look for.
     * @return The typed child, or null.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL const MAREA_SemaTypedNode *MAREA_CALL MAREA_IrTypedFindChild(const MAREA_SemaTypedNode *typed, MAREA_AstKind kind);

    /**
     * @brief Returns the AST kind a typed node shadows.
     * @param typed Typed node to query. Null returns MAREA_AST_KIND_ERROR_NODE.
     * @return The AST kind.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_AstKind MAREA_CALL MAREA_IrTypedKind(const MAREA_SemaTypedNode *typed);

    /**
     * @brief Builds the layout table of a module, once its declarations are final, and stores it in the module. An
     * entry is made for each source whose node is still a child of the module; the sources and the children are in
     * the same order. A layout that sema measured is copied as it is; an opaque structure is undecided with the
     * opaque reason; a declaration whose layout sema did not record is undecided with the unresolved reason.
     * @param context Context that owns the arena. Must not be null.
     * @param module Module that receives the table. Must not be null.
     * @param sources Declarations that were lowered, in order. May be null when count is 0.
     * @param count Number of sources.
     * @return MAREA_IR_EXCEPT_SUCCESS, ERROR_NULL_POINTER when context or module is null, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_IrExcept MAREA_CALL MAREA_IrLayoutTableBuild(MAREA_IrContext * context, MAREA_IrNode * module, const MAREA_IrLayoutSource *sources, MAREA_IntegerSize count);

    /**
     * @brief Lowers one top-level item or implementation member and appends the result to a module or a
     * parent. A construct that produces no node (contract, import, namespace) appends nothing.
     * @param context Context that owns the arena and sink. Must not be null.
     * @param typed Typed item to lower. Must not be null.
     * @param qualifier Qualifier text for the name, or null for none.
     * @param qualifierLength Byte length of qualifier.
     * @param parent Node that receives the lowered nodes. Must not be null.
     * @return MAREA_IR_EXCEPT_SUCCESS, ERROR_NULL_POINTER when an argument is null, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_IrExcept MAREA_CALL MAREA_IrLowerDeclaration(MAREA_IrContext * context, const MAREA_SemaTypedNode *typed, const MAREA_Character8 *qualifier, MAREA_IntegerSize qualifierLength, MAREA_IrNode *parent);

    /**
     * @brief Lowers one typed expression and its subtree. A parenthesized expression lowers to its
     * inner expression. An unsupported construct, or an operand that lowers to nothing, gives no node.
     * @param context Context that owns the arena and sink. Must not be null.
     * @param typed Typed expression to lower. Must not be null.
     * @param outNode Receives the lowered node, or null when nothing is produced. Must not be null.
     * @return MAREA_IR_EXCEPT_SUCCESS, ERROR_NULL_POINTER when an argument is null, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_IrExcept MAREA_CALL MAREA_IrLowerExpression(MAREA_IrContext * context, const MAREA_SemaTypedNode *typed, MAREA_IrNode **outNode);

    /**
     * @brief Creates a node of a kind and names it after the IDENTIFIER child of a typed node, qualified
     * as qualifier.name when a qualifier is given. The type name is read off the first type child, and
     * only the MUTABLE flag survives.
     * @param context Context that owns the arena. Must not be null.
     * @param kind Kind of the new node.
     * @param typed Typed node to read the name and type from. Must not be null.
     * @param qualifier Qualifier text, or null for none.
     * @param qualifierLength Byte length of qualifier.
     * @param outNode Receives the new node. Must not be null.
     * @return MAREA_IR_EXCEPT_SUCCESS, ERROR_NULL_POINTER when an argument is null, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_IrExcept MAREA_CALL MAREA_IrCreateNamed(MAREA_IrContext * context, MAREA_IrKind kind, const MAREA_SemaTypedNode *typed, const MAREA_Character8 *qualifier, MAREA_IntegerSize qualifierLength, MAREA_IrNode **outNode);

    /**
     * @brief Lowers the expression right after the type child of a typed node, when there is one, and
     * appends it to node. When there is none, appends nothing: a PARAMETER with no default, a
     * CONSTANT_DECLARATION and a VARIANT_FIELD keep the no-child shape, and so does a LOCAL_DECLARATION,
     * which sema rejects when it has no written initializer.
     * @param context Context that owns the arena. Must not be null.
     * @param typed Typed node that holds the type and the initializer. Must not be null.
     * @param node Node that receives the lowered initializer. Must not be null.
     * @param outComplete Receives false when the initializer lowered to nothing. Must not be null.
     * @return MAREA_IR_EXCEPT_SUCCESS, ERROR_NULL_POINTER when an argument is null, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_IrExcept MAREA_CALL MAREA_IrAppendInitializer(MAREA_IrContext * context, const MAREA_SemaTypedNode *typed, MAREA_IrNode *node, MAREA_Boolean *outComplete);

    /**
     * @brief Returns the typed expression right after a typed node's first type child (NAMED_TYPE or
     * FUNCTION_TYPE): the written default of a parameter, or the written initializer of a field or a
     * constant. The same shape also reads a function's own parameter default when filling an omitted
     * call argument.
     * @param typed Typed node to search. Null returns null.
     * @return The typed default expression, or null when the node has no type child or nothing follows it.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL const MAREA_SemaTypedNode *MAREA_CALL MAREA_IrTypedFindDefault(const MAREA_SemaTypedNode *typed);

    /**
     * @brief Tells whether a typed FUNCTION_DECLARATION carries #[operator = "destroy"].
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_IrIsDestroyFunction(const MAREA_SemaTypedNode *function);

    /**
     * @brief Finds the construct or destroy operator of a type: the FUNCTION_DECLARATION, inside an
     * implementation of the unit whose written type name is typeName, that carries
     * #[operator = "construct"] (wantConstruct true) or #[operator = "destroy"] (wantConstruct false).
     * Only the first ATTRIBUTE group of a candidate function is read.
     * @param context Context that holds the unit. Must not be null.
     * @param typeName Written name of the structure or enum. Null returns null.
     * @param typeNameLength Byte length of typeName.
     * @param wantConstruct True for construct, false for destroy.
     * @return The typed FUNCTION_DECLARATION that carries the operator, or null when the type declares none.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL const MAREA_SemaTypedNode *MAREA_CALL MAREA_IrFindLifecycleFunction(const MAREA_IrContext *context, const MAREA_Character8 *typeName, MAREA_IntegerSize typeNameLength, MAREA_Boolean wantConstruct);

    /**
     * @brief Lowers one typed BLOCK and its statements. A statement that cannot be lowered makes the
     * whole block lower to nothing, so no partial body appears.
     * @param context Context that owns the arena and sink. Must not be null.
     * @param typed Typed BLOCK node. Must not be null.
     * @param outNode Receives the BLOCK node, or null when nothing is produced. Must not be null.
     * @return MAREA_IR_EXCEPT_SUCCESS, ERROR_NULL_POINTER when an argument is null, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_IrExcept MAREA_CALL MAREA_IrLowerBlock(MAREA_IrContext * context, const MAREA_SemaTypedNode *typed, MAREA_IrNode **outNode);

    /**
     * @brief Tells whether a name is a local type alias of the unit (type Alias = Name;), not an alias of an import
     * and not an alias of a function type.
     * @param context Context of the run, with the alias table built. Must not be null.
     * @param text Name to look up.
     * @param length Byte length of text.
     * @return MAREA_BOOLEAN_TRUE for a local type alias, otherwise MAREA_BOOLEAN_FALSE.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_IrAliasIsLocalType(const MAREA_IrContext *context, const MAREA_Character8 *text, MAREA_IntegerSize length);

    /**
     * @brief Lowers a MACRO_CALL typed node that the IR keeps for a later stage: build_value! (a bare name) and the macro
     * of a shipped library (a qualified name, with the alias of a namespace replaced by the namespace). The result is a
     * MACRO_CALL node with the name as its text, one ARGUMENT_LIST child of the lowered arguments, and the resolved type of
     * the call. Any other macro is not handled and nothing is raised, so the caller raises its own diagnostic.
     * @param context Context of the run. Must not be null.
     * @param typed MACRO_CALL typed node. Must not be null.
     * @param outHandled Receives true when the macro is one the IR keeps, also when a gap in an argument left no node. Must not be null.
     * @param outNode Receives the lowered node, or null. Must not be null.
     * @return MAREA_IR_EXCEPT_SUCCESS, ERROR_NULL_POINTER when an argument is null, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_IrExcept MAREA_CALL MAREA_IrLowerMacroCall(MAREA_IrContext * context, const MAREA_SemaTypedNode *typed, MAREA_Boolean *outHandled, MAREA_IrNode **outNode);

    /**
     * @brief Lowers a call that carries an explicit type operand: a built-in call (size_of, align_of or
     * convert with type arguments) or a static call on a written type (array<sinteger32>.filled(8, 0)). Any
     * other call is not handled and is left to the generic path of MAREA_IrLowerExpression.
     * @param context Context that owns the arena and sink. Must not be null.
     * @param typed Typed CALL_EXPRESSION to lower. Must not be null.
     * @param outHandled Receives true when the call is one of the two forms, also when a gap inside it raised a
     * diagnostic, and false when the caller must lower the call itself. Must not be null.
     * @param outNode Receives the lowered call, or null when nothing is produced. Must not be null.
     * @return MAREA_IR_EXCEPT_SUCCESS, ERROR_NULL_POINTER when an argument is null, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_IrExcept MAREA_CALL MAREA_IrLowerTypeOperandCall(MAREA_IrContext * context, const MAREA_SemaTypedNode *typed, MAREA_Boolean *outHandled, MAREA_IrNode **outNode);

    /**
     * @brief Raises one ir error diagnostic, positioned at an AST node. The message is the text followed
     * by the name in single quotes when a name is given. A long message is cut to fit.
     * @param context Context that owns the sink. Must not be null.
     * @param code Diagnostic code, in the 4000-4999 range.
     * @param at AST node that gives the position. Null gives a zeroed position.
     * @param message Short English text that names the construct. Must not be null.
     * @param name Name text to append, or null for none.
     * @param nameLength Byte length of name.
     * @return MAREA_IR_EXCEPT_SUCCESS, ERROR_NULL_POINTER when context or message is null, or
     * ERROR_OUT_OF_MEMORY when the sink cannot grow.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_IrExcept MAREA_CALL MAREA_IrRaise(MAREA_IrContext * context, MAREA_IrDiagnosticCode code, const MAREA_AstNode *at, const MAREA_Character8 *message, const MAREA_Character8 *name, MAREA_IntegerSize nameLength);

    /**
     * @brief Builds the alias table of a unit: every whole-path alias, every member alias and every plain
     * `type Name = Other;` alias that the unit declares. Generic type aliases are left out.
     * @param context Context that owns the arena. Must not be null.
     * @param unit Typed COMPILATION_UNIT. Must not be null.
     * @return MAREA_IR_EXCEPT_SUCCESS, ERROR_NULL_POINTER when an argument is null, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_IrExcept MAREA_CALL MAREA_IrAliasBuild(MAREA_IrContext * context, const MAREA_SemaTypedNode *unit);

    /**
     * @brief Tells whether a typed function declares a name as a parameter or a local of any block, at or
     * before a source offset: the shadow check an identifier reference, or a callee matched against a
     * module-level declaration, must pass before it is treated as that outer name.
     * @param typed Typed node to search, normally a typed FUNCTION_DECLARATION. Null returns false.
     * @param text Identifier text to look for.
     * @param length Byte length of text.
     * @param offset Source offset the declaration must be at or before.
     * @return MAREA_BOOLEAN_TRUE when a parameter or a local declares the name at or before offset.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_IrFunctionDeclares(const MAREA_SemaTypedNode *typed, const MAREA_Character8 *text, MAREA_IntegerSize length, MAREA_Uinteger32 offset);

    /**
     * @brief Puts a local of the source in scope and gives the name that the IR uses for it: the name as written, or
     * "$shadowN_name" when a local of the same name is already in scope, so that no two live locals share a name. The
     * caller ends a scope by restoring the localCount that it read before the scope.
     * @param context Context of the run. Must not be null.
     * @param text Name as written.
     * @param length Byte length of text.
     * @param outName Receives the IR name. Must not be null.
     * @param outLength Receives the byte length of outName. Must not be null.
     * @return MAREA_IR_EXCEPT_SUCCESS or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_IrExcept MAREA_CALL MAREA_IrLocalDeclare(MAREA_IrContext * context, const MAREA_Character8 *text, MAREA_IntegerSize length, const MAREA_Character8 **outName, MAREA_IntegerSize *outLength);

    /**
     * @brief Looks up the innermost local in scope that was written as a name.
     * @param context Context of the run. Must not be null.
     * @param text Name as written.
     * @param length Byte length of text.
     * @return The entry, which may be a reservation, or null when no entry of that name is in scope.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL const MAREA_IrLocalName *MAREA_CALL MAREA_IrLocalFind(const MAREA_IrContext *context, const MAREA_Character8 *text, MAREA_IntegerSize length);

    /**
     * @brief Reserves a name that is read and that no local in scope has, so that the next declaration of it in the
     * scope is renamed. A name that is already in scope is left as it is.
     * @param context Context of the run. Must not be null.
     * @param text Name as written.
     * @param length Byte length of text.
     * @return MAREA_IR_EXCEPT_SUCCESS or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_IrExcept MAREA_CALL MAREA_IrLocalReserve(MAREA_IrContext * context, const MAREA_Character8 *text, MAREA_IntegerSize length);

    /**
     * @brief Builds a hidden name in the arena: the prefix, the number of the counter, which then goes up by one,
     * and, when a suffix is given, an underscore and the suffix. A terminator follows the name.
     * @param context Context that owns the arena. Must not be null.
     * @param prefix Start of the name, which begins with a dollar sign.
     * @param counter Counter of the function. Must not be null.
     * @param suffix Text that ends the name. May be null when suffixLength is 0.
     * @param suffixLength Byte length of suffix.
     * @param outName Receives the name. Must not be null.
     * @return MAREA_IR_EXCEPT_SUCCESS or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_IrExcept MAREA_CALL MAREA_IrCreateNumberedName(MAREA_IrContext * context, const MAREA_Character8 *prefix, MAREA_IntegerSize * counter, const MAREA_Character8 *suffix, MAREA_IntegerSize suffixLength, const MAREA_Character8 **outName);

    /**
     * @brief Replaces Self by the type it stands for while a default is filled at a call. Any other name, and any name
     * at another time, is left as it is.
     * @param context Context of the run. Must not be null.
     * @param ioText Name to replace. Must not be null.
     * @param ioLength Byte length of the name. Must not be null.
     */
    MAREA_EXTERN_DECL void MAREA_CALL MAREA_IrReplaceSelf(const MAREA_IrContext *context, const MAREA_Character8 **ioText, MAREA_IntegerSize *ioLength);

    /**
     * @brief Looks up an identifier used as a value (a function, a constant, a variant or the head of a member
     * chain). An import alias gives its original text, unless a parameter or a local of the enclosing function
     * has the same name and is declared at or before the reference.
     * @param context Context that holds the alias table. Must not be null.
     * @param text Identifier text.
     * @param length Byte length of text.
     * @param offset Source offset of the reference.
     * @param outText Receives the original text. Must not be null.
     * @param outLength Receives the byte length of outText. Must not be null.
     * @return MAREA_BOOLEAN_TRUE when the identifier is an alias that applies, otherwise MAREA_BOOLEAN_FALSE.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_IrAliasValue(const MAREA_IrContext *context, const MAREA_Character8 *text, MAREA_IntegerSize length, MAREA_Uinteger32 offset, const MAREA_Character8 **outText, MAREA_IntegerSize *outLength);

    /**
     * @brief Lowers a written type name to its original: a chain of type aliases is followed up to 8 steps and
     * ends at an import alias, and the head of a dotted name that is a namespace alias is replaced. A name that
     * is no alias is returned unchanged. An alias of a function type lowers to a null text of length 0, as the
     * written function type has no type name.
     * @param context Context that owns the arena and holds the alias table. Must not be null.
     * @param text Type name text.
     * @param length Byte length of text.
     * @param outText Receives the lowered text. Must not be null.
     * @param outLength Receives the byte length of outText. Must not be null.
     * @return MAREA_IR_EXCEPT_SUCCESS or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_IrExcept MAREA_CALL MAREA_IrAliasType(MAREA_IrContext * context, const MAREA_Character8 *text, MAREA_IntegerSize length, const MAREA_Character8 **outText, MAREA_IntegerSize *outLength);

    /**
     * @brief Tells whether lowering a type name through the alias table loses something: a step of the chain
     * carries type arguments, or the chain ends at a function type.
     * @param context Context that holds the alias table. Must not be null.
     * @param text Type name text.
     * @param length Byte length of text.
     * @return MAREA_BOOLEAN_TRUE when the lowered name is not the whole type, otherwise MAREA_BOOLEAN_FALSE.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_IrAliasTypeIsLossy(MAREA_IrContext * context, const MAREA_Character8 *text, MAREA_IntegerSize length);

MAREA_END_EXTERN_C

#endif /* MAREA_INTERNAL_IR_MAREAIRINTERNAL_H */
