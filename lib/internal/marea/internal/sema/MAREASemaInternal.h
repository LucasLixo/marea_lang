// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#if !defined(MAREA_INTERNAL_SEMA_MAREASEMAINTERNAL_H)
    #define MAREA_INTERNAL_SEMA_MAREASEMAINTERNAL_H

    #include "marea/base/MAREACTypes.h"
    #include "marea/base/MAREAMacros.h"
    #include "marea/base/MAREAArena.h"
    #include "marea/base/MAREADiagnostic.h"
    #include "marea/base/MAREASourcePosition.h"
    #include "marea/parse/MAREAAst.h"
    #include "marea/parse/MAREAAstKind.h"
    #include "marea/sema/MAREASema.h"
    #include "marea/sema/MAREASemaImportResolver.h"
    #include "marea/sema/MAREASemaLayout.h"
    #include "marea/sema/MAREASemaTypedAst.h"

MAREA_BEGIN_EXTERN_C

    /**
     * @brief Body of the opaque import resolver: the resolve function and the user data it gets.
     */
    struct MAREA_SemaImportResolver
    {
        MAREA_SemaImportResolveFunction resolve;
        MAREA_SemaImportSignatureFunction signature;
        MAREA_Null userData;
    };

    /**
     * @brief What a local name of a file stands for.
     */
    typedef enum MAREA_SemaNameKind
    {
        MAREA_SEMA_NAME_KIND_NAMESPACE = MAREA_UINTEGER_8(0),
        MAREA_SEMA_NAME_KIND_IMPORTED_SYMBOL = MAREA_UINTEGER_8(1),
        MAREA_SEMA_NAME_KIND_DECLARATION = MAREA_UINTEGER_8(2),
    } MAREA_SemaNameKind;

    /**
     * @brief One local name of a file. The text points into the source, it is not copied.
     *
     * An import name also remembers its original: the text the same import binds without "as" (the last segment
     * of a whole path, the member path as written for a member). The original is empty (null, length zero) for a
     * name that has none, so the name stands for itself. The IR lowers an alias to this text.
     *
     * An import name also remembers its qualifier: the namespace it was imported from (null, length zero for a
     * name with none). Two names with one original but two qualifiers are two types.
     *
     * The name of a for, for each, partition or with statement also remembers the type its statement gives it,
     * once the typed tree builder has read the header of the statement (null before that, and for every other name).
     * The entry lives as long as the scope of the name, so the type ends with it.
     *
     * An entry of the locals table is also the move state of its local: moved is true from a move of the whole
     * local until a plain assignment to it, and movedAt is the move expression that set it. The state pushes and
     * pops with the entry, so no second table is kept in step with the scopes. partAt is the field or element
     * chain (a MEMBER_ACCESS or INDEX_ACCESS node) of the first part moved out of the local, or null: only one
     * moved part is kept per local, and a plain assignment to the part or to the whole local clears it.
     */
    typedef struct MAREA_SemaName
    {
        const MAREA_Character8 *text;
        const MAREA_AstNode *declaration;
        MAREA_IntegerSize length;
        MAREA_SemaNameKind kind;
        const MAREA_Character8 *original;
        MAREA_IntegerSize originalLength;
        const MAREA_Character8 *qualifier;
        MAREA_IntegerSize qualifierLength;
        const struct MAREA_SemaExprType *statementType;
        const MAREA_AstNode *movedAt;
        const MAREA_AstNode *partAt;
        MAREA_Boolean moved;
    } MAREA_SemaName;

    /**
     * @brief Flat table of the local names of one file: its own declarations and the local name of every
     * import. The entries live in the arena of the context.
     */
    typedef struct MAREA_SemaNameTable
    {
        MAREA_SemaName *entries;
        MAREA_IntegerSize count;
        MAREA_IntegerSize capacity;
    } MAREA_SemaNameTable;

    /**
     * @brief One value that a worker of a fork_join block, or a partition of it, has taken: the place it was
     * taken from (a name or a chain of field accesses), whether it is a write, and identity, the declaration
     * that tells two values of the same name apart (a null identity stands for a local with no declaration node).
     */
    typedef struct MAREA_SemaCapture
    {
        const MAREA_AstNode *identity;
        const MAREA_AstNode *place;
        MAREA_Boolean write;
    } MAREA_SemaCapture;

    /**
     * @brief The values taken so far by the workers of the fork_join blocks in progress. It grows with each
     * spawn or partition and shrinks back when its fork_join block ends. The entries live in the arena of the context.
     */
    typedef struct MAREA_SemaCaptureTable
    {
        MAREA_SemaCapture *entries;
        MAREA_IntegerSize count;
        MAREA_IntegerSize capacity;
    } MAREA_SemaCaptureTable;

    /**
     * @brief Which keyword brought a namespace cover.
     */
    typedef enum MAREA_SemaCoverKind
    {
        MAREA_SEMA_COVER_KIND_IMPORT = MAREA_UINTEGER_8(0),
        MAREA_SEMA_COVER_KIND_REQUIRE = MAREA_UINTEGER_8(1),
    } MAREA_SemaCoverKind;

    /**
     * @brief One full path that an import or a require makes legal in the file: the path itself and every
     * path below it. A cover binds no name. The text is in the arena of the context.
     */
    typedef struct MAREA_SemaCover
    {
        const MAREA_Character8 *text;
        MAREA_IntegerSize length;
        MAREA_SemaCoverKind kind;
    } MAREA_SemaCover;

    /**
     * @brief Flat table of the covers of one file. The entries live in the arena of the context.
     */
    typedef struct MAREA_SemaCoverTable
    {
        MAREA_SemaCover *entries;
        MAREA_IntegerSize count;
        MAREA_IntegerSize capacity;
    } MAREA_SemaCoverTable;

    /**
     * @brief Body of the opaque sema context: the caller services, the name tables and the scope state of
     * the visit in progress.
     */
    struct MAREA_SemaContext
    {
        MAREA_Arena *arena;
        MAREA_DiagnosticSink *sink;
        MAREA_SemaImportResolver *resolver;
        MAREA_SemaImportResolver *requireResolver;
        const MAREA_TypeRegistry *typeRegistry;
        const MAREA_SemaTarget *target;
        const MAREA_SemaSettings *settings;
        const MAREA_SemaIncludeResolver *includeResolver;
        MAREA_SemaCoverTable covers;
        MAREA_SemaNameTable names;
        MAREA_SemaNameTable generics;
        MAREA_SemaNameTable locals;
        MAREA_SemaNameTable references;
        MAREA_SemaNameTable readOnly;
        MAREA_SemaCaptureTable captures;
        const MAREA_AstNode *forkBody;
        MAREA_IntegerSize captureLocalBase;
        MAREA_IntegerSize localStart;
        MAREA_IntegerSize localStartBinders;
        MAREA_IntegerSize functionLocalStart;
        const MAREA_AstNode *root;
        const MAREA_AstNode *function;
        const MAREA_AstNode *implementation;
        const MAREA_AstNode *parent;
        MAREA_IntegerSize parentIndex;
        MAREA_Uinteger32 selfDepth;
        MAREA_Uinteger32 instantiationDepth;
        MAREA_Uinteger32 forkDepth;
        MAREA_Uinteger32 partitionDepth;
        MAREA_Uinteger32 loopDepth;
        MAREA_Uinteger32 unsafeDepth;
        MAREA_Boolean shippedLibrarySource;
        // INFO: the first failure of the sink in MAREA_SemaReport, kept for the life of the context, so a lost diagnostic fails the check.
        MAREA_SemaExcept reportResult;
    };

    /**
     * @brief Saved size of the scope stacks of a context, so a scope can be left.
     */
    typedef struct MAREA_SemaScopeMark
    {
        const MAREA_AstNode *function;
        const MAREA_AstNode *implementation;
        MAREA_IntegerSize genericCount;
        MAREA_IntegerSize localCount;
        MAREA_IntegerSize referenceCount;
        MAREA_IntegerSize readOnlyCount;
        MAREA_IntegerSize captureCount;
        MAREA_IntegerSize captureLocalBase;
        const MAREA_AstNode *forkBody;
        MAREA_Boolean captureScope;
        MAREA_IntegerSize localStart;
        MAREA_IntegerSize localStartBinders;
        MAREA_IntegerSize functionLocalStart;
        MAREA_Uinteger32 selfDepth;
        MAREA_Uinteger32 forkDepth;
        MAREA_Uinteger32 partitionDepth;
        MAREA_Uinteger32 loopDepth;
        MAREA_Uinteger32 unsafeDepth;
    } MAREA_SemaScopeMark;

    /**
     * @brief The scope a type is read in when it was written for another declaration: the generic parameters of
     * a structure, a function or an implementation block, the type arguments that fill them, and the type that
     * Self stands for. A name that is one of the parameters is replaced by the argument at the same place.
     * Frames are chained, innermost first, and live in the arena of the context.
     *
     * A frame can also mark a type written in another file (a function of a FOUND namespace): foreignRoot is the tree of
     * that file and foreignName is the last segment of its namespace, a pointer that lives as long as the arena. A name
     * written under such a frame is read in that tree, never in the file being built.
     */
    typedef struct MAREA_SemaTypeFrame MAREA_SemaTypeFrame;

    struct MAREA_SemaTypeFrame
    {
        const MAREA_AstNode *parameters;
        const MAREA_AstNode *arguments;
        const MAREA_AstNode *selfDeclaration;
        const MAREA_AstNode *selfArguments;
        const MAREA_SemaTypeFrame *argumentFrame;
        const MAREA_SemaTypeFrame *next;
        const MAREA_AstNode *foreignRoot;
        const MAREA_Character8 *foreignName;
        MAREA_IntegerSize foreignNameLength;
    };

    /**
     * @brief What sema knows of the type of one expression, kept until the text is written. It is one of:
     * a type node read in a frame (a NAMED_TYPE, a FUNCTION_TYPE, or a FUNCTION_DECLARATION that stands for its
     * function type), a structure or enum declaration with the type arguments that fill it, or a fixed text.
     * An empty value means the type is not known.
     */
    typedef struct MAREA_SemaExprType
    {
        const MAREA_AstNode *node;
        const MAREA_AstNode *declaration;
        const MAREA_AstNode *arguments;
        const MAREA_SemaTypeFrame *frame;
        const MAREA_Character8 *fixed;
        MAREA_IntegerSize fixedLength;
    } MAREA_SemaExprType;

    /**
     * @brief Body of the opaque layout of a structure or an enum. The offsets of the members come first, then the
     * offsets of the fields of every variant, one run after the other.
     */
    struct MAREA_SemaTypeLayout
    {
        MAREA_Uinteger64 *offsets;
        MAREA_IntegerSize *variantFieldCounts;
        MAREA_Uinteger64 size;
        MAREA_Uinteger64 alignment;
        MAREA_Uinteger64 tagSize;
        MAREA_IntegerSize memberCount;
        MAREA_SemaMeasureReason reason;
    };

    /**
     * @brief Body of the opaque typed shadow node. Opened internally, not publicly, so the
     * builder (MAREASemaTypedAst.c) and the ownership classifier (MAREASemaTypedAstOwnership.c)
     * can both read and fill it; the public header keeps the type fully opaque.
     */
    struct MAREA_SemaTypedNode
    {
        const MAREA_AstNode *astNode;
        const MAREA_AstNode *typeDeclaration;
        const MAREA_SemaTypeLayout *layout;
        const MAREA_Character8 *typeName;
        const MAREA_Character8 *resolvedType;
        const MAREA_Character8 *backend;
        MAREA_SemaExprType exprType;
        MAREA_SemaTypedNode **children;
        const MAREA_SemaIncludedFile *includedFile;
        MAREA_IntegerSize typeNameLength;
        MAREA_IntegerSize resolvedTypeLength;
        MAREA_IntegerSize backendLength;
        MAREA_IntegerSize childCount;
        MAREA_SemaTypeClass typeClass;
        MAREA_SemaOwnershipMode ownershipMode;
        MAREA_Boolean isQualifier;
        MAREA_Boolean isExternalCall;
    };

    /**
     * @brief Computes the ownership mode of a typed node already carrying its resolved type class
     * and declaration: by value, by a read-only or a write borrow, or by a move or a copy keyword.
     * @param context Context the node was built with. Must not be null.
     * @param built Typed node already filled with its type class and declaration. Must not be null.
     * @return The ownership mode. Never fails: a node this cannot classify defaults to VALUE.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaOwnershipMode MAREA_CALL MAREA_SemaTypedAstClassifyOwnership(MAREA_SemaContext * context, const MAREA_SemaTypedNode *built);

    /**
     * @brief Gives the type that a for, for each, partition or with statement gives to its name, once the typed
     * children that decide it are built: the counter of a range has the type of the bounds, the value of a for each
     * the element type of an array, a vector or a slice and its key uinteger64, the part of a partition a slice of the
     * element type of the value, and the name of a with the type of its expression. The type is kept on the entry of
     * the name in the locals of the context, so it ends with the scope. For a for and a for each the declared name
     * of the typed statement also carries the type, so the accessor of the resolved type answers on it. Any other node, a
     * child that is not the last one that decides, and a type sema does not know are left as they are and are not an
     * error.
     * @param context Context the node is being built with. Must not be null.
     * @param built Typed node of the statement, with the children up to index built. Must not be null.
     * @param index Position of the child that was built last.
     * @return MAREA_SEMA_TYPED_AST_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaTypedAstExcept MAREA_CALL MAREA_SemaTypedAstTypeScopeNames(MAREA_SemaContext * context, const MAREA_SemaTypedNode *built, MAREA_IntegerSize index);

    /**
     * @brief Reads what sema knows of the type of a typed child: the type the child stored, or the text of a literal.
     * @param built Typed node. Must not be null.
     * @param index Position of the child. A missing child gives an empty type.
     * @return The type, empty when it is not known.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExprType MAREA_CALL MAREA_SemaTypedAstTypeOfChild(const MAREA_SemaTypedNode *built, MAREA_IntegerSize index);

    /**
     * @brief The type of an operation on its first two children: the first child that is not a number literal and has a
     * type gives it, and two literals give the type of the first.
     * @param built Typed node with two typed children. Must not be null.
     * @return The type, empty when it is not known.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExprType MAREA_CALL MAREA_SemaTypedAstTypeOfOperands(const MAREA_SemaTypedNode *built);

    /**
     * @brief Reads the element type of a collection: the first type argument of a registered type with the
     * index protocol, and of one with the raw pointer role when it is asked for, also through a type with the owner role.
     * @param context Context the node is being built with. Must not be null.
     * @param collection Type of the collection. Must not be null.
     * @param withPointer True when a raw pointer type is a collection too, as it is for an index access.
     * @param outElement Receives the element type. Must not be null.
     * @return True when the collection is one of them and the element was read, else false and outElement is empty.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaTypedAstElementOf(const MAREA_SemaContext *context, const MAREA_SemaExprType *collection, MAREA_Boolean withPointer, MAREA_SemaExprType *outElement);

    /**
     * @brief Fills the resolved type text of a typed node that declares a type: a PARAMETER, LOCAL_DECLARATION,
     * FIELD_DECLARATION, VARIANT_FIELD, CONSTANT_DECLARATION or FUNCTION_DECLARATION (its result). The text is built
     * in the arena of the context in the scope the node was entered with. Any other node, a function with no result
     * and a written type sema cannot spell keep no text and are not an error.
     * @param context Context the node is being built with. Must not be null.
     * @param built Typed node whose astNode is set. Must not be null.
     * @return MAREA_SEMA_TYPED_AST_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaTypedAstExcept MAREA_CALL MAREA_SemaTypedAstResolveDeclaredType(MAREA_SemaContext * context, MAREA_SemaTypedNode * built);

    /**
     * @brief Finds the position of a name among the generic parameters of a declaration.
     * @param parameters GENERIC_PARAMETERS node. May be null, which means no parameter.
     * @param name Text of the name, not NUL terminated.
     * @param nameLength Length of name in bytes.
     * @return The position of the parameter, or the count of parameters when the name is none of them.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_IntegerSize MAREA_CALL MAREA_SemaGenericParameterIndex(const MAREA_AstNode *parameters, const MAREA_Character8 *name, MAREA_IntegerSize nameLength);

    /**
     * @brief Writes the canonical text of the type of an expression, in the arena of the context, in the scope
     * that is open now. The spelling is the one of MAREA_SemaTypedAstResolveDeclaredType; a name that a frame fills
     * is replaced by its argument, and Self by the type the frame gives.
     * @param context Context the node is being built with. Must not be null.
     * @param type What sema knows of the type. Must not be null.
     * @param outText Receives the text, or null when the type has no spelling (a parameter that no argument fills, a
     * type sema cannot spell). Must not be null.
     * @param outLength Receives the length of the text, 0 when there is none. Must not be null.
     * @return MAREA_SEMA_TYPED_AST_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaTypedAstExcept MAREA_CALL MAREA_SemaTypedAstRenderExprType(MAREA_SemaContext * context, const MAREA_SemaExprType *type, const MAREA_Character8 **outText, MAREA_IntegerSize *outLength);

    /**
     * @brief Infers the result of a call of a generic function with no written type arguments: for each parameter
     * whose written type is a bare generic parameter or a compound of one (array<Item,N>, vector<Item>), matches it
     * against the resolved type text of the typed argument at the same place. The first binding of a name wins; a
     * second one that disagrees makes the whole call keep no inferred type, the way a parameter sema cannot read
     * already does. When the result type is itself a bound bare generic parameter, the binding's text is returned as
     * a fixed type; any other shape (an unbound parameter, a compound result, an already-explicit call) gives an
     * empty type, unchanged from before this inference existed.
     * @param context Context the node is being built with. Must not be null.
     * @param function FUNCTION_DECLARATION of the callee, read with its own generic parameters. Must not be null.
     * @param resultType Written result type of function, as MAREA_SemaReturnType gives it. Must not be null.
     * @param call Typed node of the call expression, with its children (the argument list included) already built.
     * Must not be null.
     * @return The inferred type as a fixed text, or an empty type when nothing could be inferred.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExprType MAREA_CALL MAREA_SemaTypedAstInferCallResult(MAREA_SemaContext * context, const MAREA_AstNode *function, const MAREA_AstNode *resultType, const MAREA_SemaTypedNode *call);

    /**
     * @brief Finds the contract function named member that a where clause of scope lists for the generic parameter
     * parameterName, searched through every contract the clause names for it, the first one wins. Used to type a
     * method call on a receiver whose type is a generic parameter, since such a value has no structure or enum to
     * read a member on: only the contracts its own where clause promises.
     * @param context Context the node is being built with. Must not be null.
     * @param scope A FUNCTION_DECLARATION or an IMPLEMENTATION_DECLARATION that may carry a WHERE_CLAUSE. May be
     * null, which gives null.
     * @param parameterName Text of the generic parameter name. Must not be null when parameterNameLength is not 0.
     * @param parameterNameLength Length of parameterName in bytes.
     * @param memberName Text of the member name being called.
     * @param memberNameLength Length of memberName in bytes.
     * @return The CONTRACT_FUNCTION declaration, or null when no contract of scope's where clause declares it.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL const MAREA_AstNode *MAREA_CALL MAREA_SemaFindContractMember(const MAREA_SemaContext *context, const MAREA_AstNode *scope, const MAREA_Character8 *parameterName, MAREA_IntegerSize parameterNameLength, const MAREA_Character8 *memberName, MAREA_IntegerSize memberNameLength);

    /**
     * @brief Fills the resolved type of a typed node that is an expression: an operation, a literal value, or an
     * identifier read as a value. It reads the types of the typed children, so every child must be built first.
     * Any other node, and an expression sema cannot type, keep no text and are not an error.
     * @param context Context the node is being built with. Must not be null.
     * @param built Typed node whose astNode and children are set. Must not be null.
     * @param parent AST node that holds the node, or null for the root. Tells an identifier that is a value from
     * a declared name.
     * @param index Position of the node among the children of parent.
     * @return MAREA_SEMA_TYPED_AST_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaTypedAstExcept MAREA_CALL MAREA_SemaTypedAstResolveExpressionType(MAREA_SemaContext * context, MAREA_SemaTypedNode * built, const MAREA_AstNode *parent, MAREA_IntegerSize index);

    /**
     * @brief Finds the frame that marks a type written in another file, the innermost one of the chain.
     * @param frame First frame of a chain. May be null.
     * @return The frame whose foreignRoot is set, or null when the type is written in the file being built.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL const MAREA_SemaTypeFrame *MAREA_CALL MAREA_SemaTypeFrameFindForeign(const MAREA_SemaTypeFrame *frame);

    /**
     * @brief Tells whether an identifier only qualifies a member and is not a value. It is called for an identifier that
     * has no type, and it is true when the identifier is the base of a member access and names, with no local or generic
     * parameter hiding it, a structure or an enum, a namespace or an import alias, an imported type of a FOUND namespace,
     * or nothing at all (sema takes a name with no declaration for a namespace).
     * @param context Context the node is being built with. Must not be null.
     * @param node AST node to test. May be null, which gives false.
     * @param parent AST node that holds node. May be null, which gives false.
     * @param index Position of node among the children of parent.
     * @return True when node is such a qualifier, false otherwise.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaTypedAstIsQualifier(MAREA_SemaContext * context, const MAREA_AstNode *node, const MAREA_AstNode *parent, MAREA_IntegerSize index);

    /**
     * @brief Types the member of a member access whose base names a namespace that the resolver answers FOUND: a public
     * function (its function type, read in the tree of that namespace) or a public constant (its declared type). A symbol
     * that is not public, a type, and a base that a local hides or that is not a namespace leave outType empty.
     * @param context Context the node is being built with. Must not be null.
     * @param base AST node on the left of the member access. May be null, which leaves outType empty.
     * @param member IDENTIFIER on the right of the member access. May be null, which leaves outType empty.
     * @param callTypeArguments TYPE_ARGUMENTS written on the call of the member, or null.
     * @param outType Receives what sema knows of the type, empty when it knows none. Must not be null.
     * @return MAREA_SEMA_TYPED_AST_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null context or outType, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaTypedAstExcept MAREA_CALL MAREA_SemaTypedAstFoundMemberType(MAREA_SemaContext * context, const MAREA_AstNode *base, const MAREA_AstNode *member, const MAREA_AstNode *callTypeArguments, MAREA_SemaExprType *outType);

    /**
     * @brief Types a bare name that an import bound to one public symbol of a FOUND namespace (import a.b.c as d;
     * import a.b { c };), the same way MAREA_SemaTypedAstFoundMemberType types a member.
     * @param context Context the node is being built with. Must not be null.
     * @param identifier IDENTIFIER read as a value. May be null, which leaves outType empty.
     * @param callTypeArguments TYPE_ARGUMENTS written on the call of the name, or null.
     * @param outType Receives what sema knows of the type, empty when it knows none. Must not be null.
     * @return MAREA_SEMA_TYPED_AST_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null context or outType, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaTypedAstExcept MAREA_CALL MAREA_SemaTypedAstFoundNameType(MAREA_SemaContext * context, const MAREA_AstNode *identifier, const MAREA_AstNode *callTypeArguments, MAREA_SemaExprType *outType);

    /**
     * @brief Tells whether the callee of a call names a member of a namespace that a resolver answers EXTERNAL, in
     * the scope of the call: a full path that a cover reaches, or a path or a name that an import or a require alias
     * stands for. A parenthesized callee is read through. A local, a generic parameter, Self, a name that the file
     * declares and a path of no known namespace are not external.
     * @param context Context the node is being built with. Must not be null.
     * @param callee Callee of the call. May be null, which gives false.
     * @param outExternal Receives the answer. Must not be null.
     * @return MAREA_SEMA_TYPED_AST_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null context or outExternal, or
     * ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaTypedAstExcept MAREA_CALL MAREA_SemaTypedAstIsExternalCallee(MAREA_SemaContext * context, const MAREA_AstNode *callee, MAREA_Boolean *outExternal);

    /**
     * @brief Gives the signature of a call whose callee is a member access on a namespace the resolver
     * answers EXTERNAL for, or on a namespace under c or marea that has a tree (the namespace of the file too)
     * that does not declare the member, when the resolver also carries a signature function and that function
     * knows the member. Any other base or member leaves outSignature null: the call stays as opaque as with
     * no signature function at all.
     * @param context Context the node is being built with. Must not be null.
     * @param base AST node on the left of the member access. May be null, which leaves outSignature null.
     * @param member IDENTIFIER on the right of the member access. May be null, which leaves outSignature null.
     * @param outSignature Receives the signature, or null when none applies. Must not be null.
     * @return MAREA_SEMA_TYPED_AST_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null context or outSignature.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaTypedAstExcept MAREA_CALL MAREA_SemaTypedAstExternalMemberSignature(MAREA_SemaContext * context, const MAREA_AstNode *base, const MAREA_AstNode *member, const MAREA_SemaSignature **outSignature);

    /**
     * @brief Gives the signature of a call whose callee is a bare name an import bound to one member of a
     * namespace the resolver answers EXTERNAL for (import c.math.pow as power;), the same way
     * MAREA_SemaTypedAstExternalMemberSignature gives it for a member access.
     * @param context Context the node is being built with. Must not be null.
     * @param identifier IDENTIFIER read as the callee. May be null, which leaves outSignature null.
     * @param outSignature Receives the signature, or null when none applies. Must not be null.
     * @return MAREA_SEMA_TYPED_AST_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null context or outSignature.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaTypedAstExcept MAREA_CALL MAREA_SemaTypedAstExternalNameSignature(MAREA_SemaContext * context, const MAREA_AstNode *identifier, const MAREA_SemaSignature **outSignature);

    /**
     * @brief Peels an expression type down to a plain NAMED_TYPE, the same way MAREA_SemaTypedAstElementOf reads a
     * collection before it looks at the type arguments: a generic parameter a frame fills, Self, a local alias with
     * no generic parameters and a type with the owner role are all followed. A structure, an enum, a type sema cannot peel or a step
     * limit reached gives false, and outPeeled is left as a copy of type.
     * @param context Context the node is being built with. Must not be null.
     * @param type Type to peel. Must not be null.
     * @param outPeeled Receives the peeled type. Must not be null.
     * @return MAREA_BOOLEAN_TRUE when the result is a plain NAMED_TYPE, else MAREA_BOOLEAN_FALSE.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaTypedAstPeelToNamedType(const MAREA_SemaContext *context, const MAREA_SemaExprType *type, MAREA_SemaExprType *outPeeled);

    /**
     * @brief Types a call whose callee is a member of a library type the host gave a signature for: a static call
     * on a registered type itself (Type<T, N>.filled(0.0)), or an instance call on a value
     * whose type is a registered type (tasks.append(x), item.result()).
     * The signature is asked of the resolver the same way the signature of an EXTERNAL member is, keyed by the
     * full written path of the registered type and the member name. A result spelled "Self" gives the receiver's
     * own type; a result that names one of the positional generic parameters of the descriptor (Item, then Count)
     * gives the receiver's type argument at that place, read in the receiver's own frame; any other spelling is
     * the literal result, exactly as an EXTERNAL call's signature is read. A resolver with no signature function, a
     * receiver that is not one of these library types, or a member the signature function does not know, leaves this
     * empty: the call stays exactly as opaque as before this rule existed.
     * @param context Context the node is being built with. Must not be null.
     * @param built Typed node of the call, with its callee child already built. Must not be null.
     * @return The type, or an empty value when no library signature applies.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExprType MAREA_CALL MAREA_SemaTypedAstLibraryCallType(MAREA_SemaContext * context, const MAREA_SemaTypedNode *built);

    /**
     * @brief Reads the value type of a table on an index access: the second type argument of table<K, V>, bare or
     * under the reserved namespace c. Purely structural, the way MAREA_SemaTypedAstElementOf reads an array's
     * element, so it asks no signature of the resolver. Any other collection, or a table with fewer than two type
     * arguments, gives false.
     * @param context Context the node is being built with. Must not be null.
     * @param collection Type of the collection. Must not be null.
     * @param outValue Receives the value type. Must not be null.
     * @return MAREA_BOOLEAN_TRUE when the collection is a table and the value was read, else MAREA_BOOLEAN_FALSE.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaTypedAstTableValueOf(const MAREA_SemaContext *context, const MAREA_SemaExprType *collection, MAREA_SemaExprType *outValue);

    /**
     * @brief The type of a call that returns nothing: the fixed text "void". It is only the spelling of a resolved
     * type, never a type that a declaration can write.
     * @return The type, with the fixed text set.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExprType MAREA_CALL MAREA_SemaTypedAstVoidType(void);

    /**
     * @brief Tells whether a type is the one MAREA_SemaTypedAstVoidType gives.
     * @param type Type to read. May be null, which is not void.
     * @return MAREA_BOOLEAN_TRUE for void, else MAREA_BOOLEAN_FALSE.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaTypedAstTypeIsVoid(const MAREA_SemaExprType *type);

    /**
     * @brief Gives the type of a call of the built-in size_of<T>() or align_of<T>(): uinteger64. The call must have
     * one type argument, no argument, and no name of the same text bound in the unit.
     * @param context Context the node is being built with. Must not be null.
     * @param call CALL_EXPRESSION node. Must not be null.
     * @return The type, or an empty value (no known type) when the call is not one of the two built-ins.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExprType MAREA_CALL MAREA_SemaTypedAstBuiltinCallType(const MAREA_SemaContext *context, const MAREA_AstNode *call);

    /**
     * @brief Gives the type of a bare built-in macro call that has a value of a known type: uinteger32 for line!(),
     * and namespace.Name<element,count> for include_bytes! (the result of the macro of marea.array, spelled as the
     * typed tree spells a type). A call of a qualified name keeps no type here.
     * @param context Context the node is being built with. Must not be null.
     * @param call MACRO_CALL node. Must not be null.
     * @param outOfMemory Set to MAREA_BOOLEAN_TRUE when the arena has no room. Must not be null.
     * @return The type, or an empty value (no known type).
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExprType MAREA_CALL MAREA_SemaTypedAstMacroCallType(const MAREA_SemaContext *context, const MAREA_AstNode *call, MAREA_Boolean *outOfMemory);

    /**
     * @brief Re-types the operations below a typed node after the number literals below it changed type. A binary,
     * a unary and a parenthesized expression take their type from their children, so they are made again, deepest
     * first, from the types the children have now. Any other node is left as it is.
     * @param context Context the node is being built with. Must not be null.
     * @param built Typed node with its children built. Must not be null.
     * @return MAREA_SEMA_TYPED_AST_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaTypedAstExcept MAREA_CALL MAREA_SemaTypedAstRetypeOperations(MAREA_SemaContext * context, MAREA_SemaTypedNode * built);

    /**
     * @brief Gives a literal node the type it has when no context fixes it: sinteger32 for an integer literal and
     * float64 for a float literal (an assumption of the plan, the repository names no default), string for a string,
     * character for a character and boolean for a boolean. Any other node is left as it is. The text is static.
     * @param built Typed node whose astNode is set. May be null.
     */
    MAREA_EXTERN_DECL void MAREA_CALL MAREA_SemaTypedAstResolveLiteralDefault(MAREA_SemaTypedNode * built);

    /**
     * @brief Replaces the default type of the number literals below a typed node by the type that the node gives them
     * as their context. The contexts are the declared type of a local, a constant or a variant field, the type of a
     * parameter for an argument (also of a member with a host signature) or a default value, the result type of a
     * return, the target of an assignment, the
     * other operand of an arithmetic, bitwise or compare expression, of a range and of a switch case, the field or
     * element type of a literal value, and the target of a convert. A context fixes a literal only when it is a
     * primitive that the literal fits, and a literal that a nearer context already fixed keeps its type. It is called
     * once the children of the node are built, in the scope the node was entered with, and it adds no diagnostic.
     * @param context Context the node is being built with. May be null.
     * @param built Typed node with its children built. May be null.
     */
    MAREA_EXTERN_DECL void MAREA_CALL MAREA_SemaTypedAstResolveLiteralContext(MAREA_SemaContext * context, const MAREA_SemaTypedNode *built);

    /**
     * @brief Adds a diagnostic with the severity ERROR to the sink of the context.
     * @param context Context of the run. Must not be null.
     * @param code Diagnostic code.
     * @param position Position of the offending node.
     * @param message Message text. Must not be null.
     * @note A failure of the sink is kept in the context: MAREA_SemaReportNamed, MAREA_SemaReportParts and
     * MAREA_SemaCheckCompilationUnit return it.
     */
    MAREA_EXTERN_DECL void MAREA_CALL MAREA_SemaReport(MAREA_SemaContext * context, MAREA_SemaDiagnosticCode code, MAREA_SourcePosition position, const MAREA_Character8 *message);

    /**
     * @brief Adds a diagnostic whose message is the prefix, then the name between single quotes.
     * @param context Context of the run. Must not be null.
     * @param code Diagnostic code.
     * @param position Position of the offending node.
     * @param prefix Text that starts the message. Must not be null.
     * @param name Text of the name, not NUL terminated.
     * @param nameLength Length of name in bytes.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, or MAREA_SEMA_EXCEPT_ERROR_OUT_OF_MEMORY when the arena cannot grow.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaReportNamed(MAREA_SemaContext * context, MAREA_SemaDiagnosticCode code, MAREA_SourcePosition position, const MAREA_Character8 *prefix, const MAREA_Character8 *name, MAREA_IntegerSize nameLength);

    /**
     * @brief Adds a diagnostic whose message is the parts written one after the other.
     * @param context Context of the run. Must not be null.
     * @param code Diagnostic code.
     * @param position Position of the offending node.
     * @param parts Texts of the parts, not NUL terminated. Must not be null.
     * @param lengths Length of each part in bytes. Must not be null.
     * @param count Number of parts.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, or MAREA_SEMA_EXCEPT_ERROR_OUT_OF_MEMORY when the arena cannot grow.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaReportParts(MAREA_SemaContext * context, MAREA_SemaDiagnosticCode code, MAREA_SourcePosition position, const MAREA_Character8 *const *parts, const MAREA_IntegerSize *lengths, MAREA_IntegerSize count);

    /**
     * @brief Reads one child of a node without an out parameter.
     * @param node Node to read. Null returns null.
     * @param index Index of the child.
     * @return The child, or null when node is null or index is out of range.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL const MAREA_AstNode *MAREA_CALL MAREA_SemaChildAt(const MAREA_AstNode *node, MAREA_IntegerSize index);

    /**
     * @brief Looks through the parentheses around an expression, which name the same place or value as the inside.
     * @param node Expression to read. Null returns null.
     * @return The first node that is not a PARENTHESIZED_EXPRESSION.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL const MAREA_AstNode *MAREA_CALL MAREA_SemaUnparenthesize(const MAREA_AstNode *node);

    /**
     * @brief Compares two texts that are not NUL terminated.
     * @param left Text on the left. Must not be null when leftLength is not 0.
     * @param leftLength Length of left in bytes.
     * @param right Text on the right. Must not be null when rightLength is not 0.
     * @param rightLength Length of right in bytes.
     * @return True when both texts have the same length and the same bytes.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaTextEquals(const MAREA_Character8 *left, MAREA_IntegerSize leftLength, const MAREA_Character8 *right, MAREA_IntegerSize rightLength);

    /**
     * @brief Tells whether an enum declares a variant with a name.
     * @param enumeration ENUM_DECLARATION node. Must not be null.
     * @param name Text of the name, not NUL terminated.
     * @param nameLength Length of name in bytes.
     * @return True when a VARIANT_DECLARATION of the enum has the name.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaEnumHasVariant(const MAREA_AstNode *enumeration, const MAREA_Character8 *name, MAREA_IntegerSize nameLength);

    /**
     * @brief Looks a name up in the name table of the context.
     * @param context Context of the run. Must not be null.
     * @param text Text of the name, not NUL terminated.
     * @param length Length of text in bytes.
     * @return The entry, or null when the name is not in the table.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL const MAREA_SemaName *MAREA_CALL MAREA_SemaNameTableFind(const MAREA_SemaContext *context, const MAREA_Character8 *text, MAREA_IntegerSize length);

    /**
     * @brief Looks a name up in the locals of the scopes that are open, the innermost first. A parameter, a
     * local and the name of a for, for each, partition or with statement are locals.
     * @param context Context of the run. Must not be null.
     * @param text Text of the name, not NUL terminated.
     * @param length Length of text in bytes.
     * @return The entry, or null when no open scope declares the name. The declaration of the entry is the
     * type of the name, or null for the name of a statement.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL const MAREA_SemaName *MAREA_CALL MAREA_SemaLocalFind(const MAREA_SemaContext *context, const MAREA_Character8 *text, MAREA_IntegerSize length);

    /**
     * @brief Appends a name to the name table of the context. It does not test for a clash.
     * @param context Context of the run. Must not be null.
     * @param text Text of the name, not copied.
     * @param length Length of text in bytes.
     * @param kind What the name stands for.
     * @param declaration Declaration node of the name, or null for an import.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, or MAREA_SEMA_EXCEPT_ERROR_OUT_OF_MEMORY when the arena cannot grow.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaNameTableAdd(MAREA_SemaContext * context, const MAREA_Character8 *text, MAREA_IntegerSize length, MAREA_SemaNameKind kind, const MAREA_AstNode *declaration);

    /**
     * @brief Reads the name of a top-level declaration: the first IDENTIFIER child.
     * @param node Declaration node. Null returns false.
     * @param outText Receives the text of the name. Must not be null.
     * @param outLength Receives the length of the name. Must not be null.
     * @return True when the node is a named declaration and the name was read.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaDeclarationName(const MAREA_AstNode *node, const MAREA_Character8 **outText, MAREA_IntegerSize *outLength);

    /**
     * @brief Joins the identifiers of a QUALIFIED_NAME with dots into a NUL terminated string in the arena.
     * @param context Context of the run. Must not be null.
     * @param name QUALIFIED_NAME node. Must not be null.
     * @param outText Receives the joined text. Must not be null.
     * @param outLength Receives the length of the joined text. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaQualifiedNameJoin(MAREA_SemaContext * context, const MAREA_AstNode *name, const MAREA_Character8 **outText, MAREA_IntegerSize *outLength);

    /**
     * @brief Checks the namespace against the file path, resolves every import and fills the name table
     * with the imports and the top-level declarations, reporting a clash.
     * @param context Context of the run. Must not be null.
     * @param root COMPILATION_UNIT node. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, or MAREA_SEMA_EXCEPT_ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckNamespaceAndNames(MAREA_SemaContext * context, const MAREA_AstNode *root);

    /**
     * @brief Visits a node and every node below it, in source order. Returns at once on an ERROR_NODE:
     * no check and no diagnostic runs under it. Every check of the stage is called from here.
     * @param context Context of the run. Must not be null.
     * @param node Node to visit. A null node is ignored.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, or the first exception a check returns.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaVisit(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Validates every attribute of a node: the ATTRIBUTE children of a declaration, field or macro
     * statement, and the FILE_ATTRIBUTE children of a COMPILATION_UNIT. Checks the key, the value shape and
     * the keys that exclude each other.
     * @param context Context of the run. Must not be null.
     * @param node Node that may own attributes. A node without attributes is accepted.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, or MAREA_SEMA_EXCEPT_ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckAttributes(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Enters the scope a node opens: the generic parameters of a structure, type alias, function or
     * implementation, and the Self type of an implementation or a contract.
     * @param context Context of the run. Must not be null.
     * @param node Node about to be visited. Must not be null.
     * @param outMark Receives the mark to hand to MAREA_SemaScopeLeave. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaScopeEnter(MAREA_SemaContext * context, const MAREA_AstNode *node, MAREA_SemaScopeMark *outMark);

    /**
     * @brief Leaves the scope that MAREA_SemaScopeEnter entered.
     * @param context Context of the run. Must not be null.
     * @param mark Mark that MAREA_SemaScopeEnter returned.
     */
    MAREA_EXTERN_DECL void MAREA_CALL MAREA_SemaScopeLeave(MAREA_SemaContext * context, MAREA_SemaScopeMark mark);

    /**
     * @brief The table sizes that MAREA_SemaHideBinders saves.
     */
    typedef struct MAREA_SemaBinderWindow
    {
        MAREA_IntegerSize localCount;
        MAREA_IntegerSize referenceCount;
        MAREA_IntegerSize readOnlyCount;
    } MAREA_SemaBinderWindow;

    /**
     * @brief Tells whether a child is a header expression of a statement that declares a name.
     * @param node Parent node. May be null.
     * @param index Place of the child.
     * @return MAREA_BOOLEAN_TRUE for a child that is no declared name and not the body.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaIsBinderHeader(const MAREA_AstNode *node, MAREA_IntegerSize index);

    /**
     * @brief Takes the names of the scope that mark opened out of the tables, to read a header. Nothing may be
     * declared before MAREA_SemaShowBinders.
     * @param context Context of the run. Must not be null.
     * @param mark Mark of the scope of the statement.
     * @return The sizes to give back to MAREA_SemaShowBinders.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaBinderWindow MAREA_CALL MAREA_SemaHideBinders(MAREA_SemaContext * context, MAREA_SemaScopeMark mark);

    /**
     * @brief Puts back the names that MAREA_SemaHideBinders took out.
     * @param context Context of the run. Must not be null.
     * @param window Result of MAREA_SemaHideBinders.
     */
    MAREA_EXTERN_DECL void MAREA_CALL MAREA_SemaShowBinders(MAREA_SemaContext * context, MAREA_SemaBinderWindow window);

    /**
     * @brief Resolves the name of a NAMED_TYPE node: a built-in type, Self, a generic parameter in scope,
     * a type of the file, an import, or a name the import resolver knows. Reports UNKNOWN_TYPE on the node
     * when none matches. A node whose name holds an ERROR_NODE is skipped.
     * @param context Context of the run. Must not be null.
     * @param node NAMED_TYPE node. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckNamedType(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Reports OPAQUE_FIELD_BY_VALUE on a FIELD_DECLARATION whose written type is the bare name of an
     * opaque structure of the same file. An owner, a pointer or any other generic of it is not reported.
     * @param context Context of the run. Must not be null.
     * @param node FIELD_DECLARATION node. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS or ERROR_NULL_POINTER on a null argument.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckOpaqueField(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Gives the namespace that a name entry stands for, as the resolver knows it: a namespace import is its
     * qualifier then its own name (an alias gives the original), a symbol import is the namespace of its qualifier.
     * Two checks read a namespace this way, the typed tree builder and MAREA_SemaCheckVisibility.
     * @param context Context of the run. Must not be null.
     * @param entry Name entry. Must not be null.
     * @param outText Receives the text of the namespace, in the source or in the arena. Must not be null.
     * @param outLength Receives the length of outText. Must not be null.
     * @return MAREA_SEMA_TYPED_AST_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaTypedAstExcept MAREA_CALL MAREA_SemaNamespaceOf(MAREA_SemaContext * context, const MAREA_SemaName *entry, const MAREA_Character8 **outText, MAREA_IntegerSize *outLength);

    /**
     * @brief Gives the tree of a namespace, only when the resolver answers FOUND for it.
     * @param context Context of the run. May be null, which gives null.
     * @param text Text of the namespace, not NUL terminated. May be null, which gives null.
     * @param length Length of text in bytes.
     * @return The tree, or null when the resolver answers EXTERNAL or NOT_FOUND.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL const MAREA_AstNode *MAREA_CALL MAREA_SemaFoundRoot(const MAREA_SemaContext *context, const MAREA_Character8 *text, MAREA_IntegerSize length);

    /**
     * @brief Checks the use of a symbol, a type or a field of another namespace that a whole-namespace import
     * brings: a member of a FOUND namespace that is explicitly private is PRIVATE_SYMBOL_ACCESS (a MEMBER_ACCESS
     * whose base is the namespace name), and a written type ns.T that is explicitly private is
     * PRIVATE_TYPE_ACCESS (a NAMED_TYPE). An explicitly private field of a non-private structure of a FOUND
     * namespace is PRIVATE_FIELD_ACCESS, read or written through a name written as ns.T (a MEMBER_ACCESS) or set
     * in a struct literal (a LITERAL_VALUE). A namespace that the resolver answers EXTERNAL or NOT_FOUND, a
     * member that the tree does not declare and a value whose type is not a plain ns.T are never checked. Any
     * other node kind raises nothing.
     * @param context Context of the run. Must not be null.
     * @param node Node to check. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckVisibility(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Checks the declarations of a compilation unit that need the whole file: a member name that two
     * implementation blocks of one concrete type both declare is DUPLICATE_MEMBER.
     * @param context Context of the run. Must not be null.
     * @param root COMPILATION_UNIT node. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckDeclarations(MAREA_SemaContext * context, const MAREA_AstNode *root);

    /**
     * @brief Appends a name to any name table of the context, growing it in the arena.
     * @param context Context of the run. Must not be null.
     * @param table Table to append to. Must not be null.
     * @param entry Entry to append.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaTableAppend(MAREA_SemaContext * context, MAREA_SemaNameTable * table, MAREA_SemaName entry);

    /**
     * @brief Tells whether a boolean attribute is on for a declaration. The attributes of the symbol win over
     * the file attributes of the compilation unit that holds it. A missing attribute is off.
     * @param root COMPILATION_UNIT node that holds the declaration. May be null: only the symbol is read.
     * @param declaration Declaration node. Null returns false.
     * @param key Attribute key, for example "value".
     * @return True when the closest attribute with that key is on.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaAttributeIsOn(const MAREA_AstNode *root, const MAREA_AstNode *declaration, const MAREA_Character8 *key);

    /**
     * @brief Resolves the backend of a function: the member of the key backend that decides for it, with the
     * attribute of the function over the attribute of the file and a when item that holds over a plain item,
     * and the member auto replaced by the best backend the target gives (intrinsics, then vector_extension,
     * then scalar). It reads the attributes only and reports nothing: the check judged them already.
     * @param context Context of the run, with the root of the file set. Must not be null.
     * @param function FUNCTION_DECLARATION node of the file. Must not be null.
     * @param outText Receives the member name, a NUL terminated text that stays valid, or null when the file
     * is not in marea.math (the key stands only there). Must not be null.
     * @param outLength Receives the length of the text, 0 when there is none. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, or MAREA_SEMA_EXCEPT_ERROR_NULL_POINTER when an argument is null.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaResolveBackend(MAREA_SemaContext * context, const MAREA_AstNode *function, const MAREA_Character8 **outText, MAREA_IntegerSize *outLength);

    /**
     * @brief Finds the ATTRIBUTE_ITEM of a key for a declaration. The attributes of the symbol win over the
     * file attributes of the compilation unit that holds it.
     * @param root COMPILATION_UNIT node that holds the declaration. May be null: only the symbol is read.
     * @param declaration Declaration or field node. May be null.
     * @param key Attribute key, for example "pack".
     * @return The ATTRIBUTE_ITEM node, or null when no attribute has the key.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL const MAREA_AstNode *MAREA_CALL MAREA_SemaAttributeFind(const MAREA_AstNode *root, const MAREA_AstNode *declaration, const MAREA_Character8 *key);

    /**
     * @brief Tells whether the closest attribute of a key has one given enum member as its value. The attributes
     * of the symbol win over the file attributes of the compilation unit that holds it.
     * @param root COMPILATION_UNIT node that holds the declaration. May be null: only the symbol is read.
     * @param declaration Declaration or field node. May be null.
     * @param key Attribute key, for example "visibility".
     * @param member Enum member, for example "public".
     * @return True when the closest attribute with that key is a single name equal to the member.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaAttributeHasMember(const MAREA_AstNode *root, const MAREA_AstNode *declaration, const MAREA_Character8 *key, const MAREA_Character8 *member);

    /**
     * @brief Tells whether a declaration is explicitly private. The default visibility is public, so a
     * declaration with no visibility attribute is not private.
     * @param root COMPILATION_UNIT node that holds the declaration. May be null: only the declaration is read.
     * @param declaration Declaration or field node. May be null, which gives false.
     * @return True only when the closest visibility attribute is private.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaIsPrivate(const MAREA_AstNode *root, const MAREA_AstNode *declaration);

    /**
     * @brief Reads the integer value of an ATTRIBUTE_ITEM, decimal or hexadecimal.
     * @param item ATTRIBUTE_ITEM node. May be null.
     * @param outValue Receives the value. Must not be null.
     * @return True when the value is an integer literal that fits 64 bits.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaAttributeReadInteger(const MAREA_AstNode *item, MAREA_Uinteger64 *outValue);

    /**
     * @brief What sema can say about the conversion of one structure to another.
     */
    typedef enum MAREA_SemaLayoutVerdict
    {
        MAREA_SEMA_LAYOUT_VERDICT_COMPATIBLE = MAREA_UINTEGER_8(0),
        MAREA_SEMA_LAYOUT_VERDICT_INCOMPATIBLE = MAREA_UINTEGER_8(1),
        MAREA_SEMA_LAYOUT_VERDICT_UNDECIDED = MAREA_UINTEGER_8(2),
    } MAREA_SemaLayoutVerdict;

    /**
     * @brief Compares the layout of two structures of the file, field by field. Two structures are compatible
     * when every field has the same primitive type at the same place, the alignment is equal, and, when both
     * have the C layout, the size is equal. A structure with a generic parameter, a field that is not a
     * primitive with a fixed width (a string, a pointer, a structure), a field with its own align or a value of
     * pack or align that sema cannot read is undecided, and so is a pair whose size depends on the backend (a
     * layout that is not C).
     * @param context Context of the run. Must not be null.
     * @param from STRUCTURE_DECLARATION node of the operand. May be null, which gives UNDECIDED.
     * @param to STRUCTURE_DECLARATION node of the target. May be null, which gives UNDECIDED.
     * @return The verdict. The same declaration on both sides is always compatible.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaLayoutVerdict MAREA_CALL MAREA_SemaCompareStructureLayout(const MAREA_SemaContext *context, const MAREA_AstNode *from, const MAREA_AstNode *to);

    /**
     * @brief Measures a structure or an enum of the file and records the result in the arena: the size, the
     * alignment, the offset of each field and of the payload of each variant. A type that sema cannot measure gets
     * an undecided layout with its reason, not an error. The measure follows the rules in MAREASemaLayout.h.
     * @param context Context of the run, with the tree that holds declaration as its root. Must not be null.
     * @param declaration STRUCTURE_DECLARATION or ENUM_DECLARATION node. Must not be null.
     * @param outLayout Receives the layout, valid for the arena lifetime. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument or on a node of another kind, or
     * ERROR_OUT_OF_MEMORY when the arena cannot grow.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaMeasureDeclaration(MAREA_SemaContext * context, const MAREA_AstNode *declaration, const MAREA_SemaTypeLayout **outLayout);

    /**
     * @brief Gives the size and the alignment of a written type: a primitive with a width, a structure or an enum of
     * the file, or an inline run of a measured primitive. The measure is the one of MAREA_SemaMeasureDeclaration.
     * @param context Context of the run. Must not be null.
     * @param type Written type node. May be null.
     * @param outSize Receives the size in bytes. Must not be null.
     * @param outAlignment Receives the alignment in bytes. Must not be null.
     * @return MAREA_BOOLEAN_FALSE when sema does not measure the type.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaMeasureWrittenType(const MAREA_SemaContext *context, const MAREA_AstNode *type, MAREA_Uinteger64 *outSize, MAREA_Uinteger64 *outAlignment);

    /**
     * @brief Checks a WHERE_CLAUSE: every constraint names a generic parameter in scope and known contracts.
     * @param context Context of the run. Must not be null.
     * @param node WHERE_CLAUSE node. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckWhereClause(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Checks a CALL_EXPRESSION whose callee is a function of the file: the argument count, and the
     * where clause of the callee against the type arguments, written or inferred from the arguments.
     * @param context Context of the run. Must not be null.
     * @param node CALL_EXPRESSION node. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckCall(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Records a LOCAL_DECLARATION in the local scope, so a later call can infer an argument type.
     * @param context Context of the run. Must not be null.
     * @param node LOCAL_DECLARATION node. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaDeclareLocal(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Counts one more level of generic instantiation for a NAMED_TYPE that has type arguments, and
     * reports INSTANTIATION_TOO_DEEP on the first level past 64.
     * @param context Context of the run. Must not be null.
     * @param node NAMED_TYPE node. Must not be null.
     * @param outEntered Receives true when a level was counted, to hand to MAREA_SemaInstantiationLeave.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaInstantiationEnter(MAREA_SemaContext * context, const MAREA_AstNode *node, MAREA_Boolean *outEntered);

    /**
     * @brief Gives back the level that MAREA_SemaInstantiationEnter counted.
     * @param context Context of the run. Must not be null.
     * @param entered Value that MAREA_SemaInstantiationEnter returned.
     */
    MAREA_EXTERN_DECL void MAREA_CALL MAREA_SemaInstantiationLeave(MAREA_SemaContext * context, MAREA_Boolean entered);

    /**
     * @brief Tells whether a name is a generic parameter of a declaration that is being visited.
     * @param context Context of the run. Must not be null.
     * @param text Text of the name, not NUL terminated.
     * @param length Length of text in bytes.
     * @return True when the name is a generic parameter in scope.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaIsGenericInScope(const MAREA_SemaContext *context, const MAREA_Character8 *text, MAREA_IntegerSize length);

    /**
     * @brief Sorts a type node: a primitive, a built-in that is copied or moved, a generic parameter in scope,
     * a user type of the file (aliases are followed), or a type that sema cannot see (a library type).
     * @param context Context of the run. Must not be null.
     * @param type NAMED_TYPE or FUNCTION_TYPE node. May be null, which gives EXTERNAL.
     * @param outDeclaration Receives the declaration of a USER type, or null. Must not be null.
     * @param outName Receives the name of the type when it is a single name. Must not be null.
     * @param outLength Receives the length of the name. Must not be null.
     * @return The class of the type.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaTypeClass MAREA_CALL MAREA_SemaClassifyType(const MAREA_SemaContext *context, const MAREA_AstNode *type, const MAREA_AstNode **outDeclaration, const MAREA_Character8 **outName, MAREA_IntegerSize *outLength);

    /**
     * @brief Finds the type descriptor a library registered for a NAMED_TYPE or a GENERIC_NAME, by its
     * full path (the namespace, then the last segment as the name; a head that is an "as" alias of an import or a require stands for its path): the one place a library's
     * roles and ownership class reach sema, so a type is classified by them, never by its name. A type
     * with one segment, or a context with no registry set, never matches: a registered type always
     * has a namespace.
     * @param context Context of the run. Must not be null.
     * @param type NAMED_TYPE or GENERIC_NAME node to query. May be null, which gives false.
     * @param outDescriptor Receives the descriptor. Must not be null.
     * @return True when a descriptor was found, false otherwise (outDescriptor is null).
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaDescriptorOfType(const MAREA_SemaContext *context, const MAREA_AstNode *type, const MAREA_TypeDescriptor **outDescriptor);

    /**
     * @brief Same lookup as MAREA_SemaDescriptorOfType, and also gives the full path that matched, with any alias replaced.
     * @param context Context of the run. Must not be null.
     * @param type NAMED_TYPE or GENERIC_NAME node to query. May be null, which gives false.
     * @param outDescriptor Receives the descriptor. Must not be null.
     * @param outPath Receives the full path of the type, in the arena. Must not be null.
     * @param outPathLength Receives the length of outPath. Must not be null.
     * @return True when a descriptor was found, false otherwise (the three outputs are null or zero).
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaDescriptorPathOfType(const MAREA_SemaContext *context, const MAREA_AstNode *type, const MAREA_TypeDescriptor **outDescriptor, const MAREA_Character8 **outPath, MAREA_IntegerSize *outPathLength);

    /**
     * @brief What a written type stands for: the type after its aliases, the declaration of that type, and the
     * tree of the namespace that wrote it (null for the file of the run).
     */
    typedef struct MAREA_SemaTypeTarget
    {
        const MAREA_AstNode *type;
        const MAREA_AstNode *declaration;
        const MAREA_AstNode *root;
    } MAREA_SemaTypeTarget;

    /**
     * @brief Follows a written type to its declaration, in the file of the run or in a FOUND namespace: through
     * a namespace alias, a full path, an imported symbol and every type alias.
     * @param context Context of the run. Must not be null.
     * @param type NAMED_TYPE node. May be null, which gives false.
     * @param root Tree that wrote the type, or null for the file of the run.
     * @param outTarget Receives the last type of the walk, its tree and the declaration, which is null when
     * sema does not see it. Must not be null.
     * @return True when the declaration is not null.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaFindTypeTarget(const MAREA_SemaContext *context, const MAREA_AstNode *type, const MAREA_AstNode *root, MAREA_SemaTypeTarget *outTarget);

    /**
     * @brief Follows the type of a value to its declaration, in the file of the run or in a FOUND namespace.
     * @param context Context of the run. Must not be null.
     * @param expression Expression node. May be null.
     * @param outTarget Receives the declaration, or null when sema does not see it, and its tree (null for
     * the file of the run). Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaFindValueTarget(MAREA_SemaContext * context, const MAREA_AstNode *expression, MAREA_SemaTypeTarget *outTarget);

    /**
     * @brief Gives the declaration that an expression names, as Box, ns.Box, the full path of one or an
     * imported symbol. A name that a local hides names nothing, and no type alias is followed.
     * @param context Context of the run. Must not be null.
     * @param expression Expression node. May be null.
     * @param outTarget Receives the declaration, or null, and its tree (null for the file of the run). Must
     * not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaFindNamedTarget(MAREA_SemaContext * context, const MAREA_AstNode *expression, MAREA_SemaTypeTarget *outTarget);

    /**
     * @brief Writes the type that a role names around one argument, as text in the arena of the context:
     * "namespace.Name<argument>", with the full path of the registered type that holds the role. Sema
     * uses it for the handle of a spawn and the part of a partition, so it never writes a type name itself.
     * @param context Context of the run. Must not be null.
     * @param role One role bit.
     * @param argumentText Text of the type argument.
     * @param argumentLength Length of argumentText.
     * @param outText Receives the text. Must not be null.
     * @param outLength Receives the length. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS with outText set, or with outText null when no registered type holds
     * the role (the type stays unknown), or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaWrapInRoleType(MAREA_SemaContext * context, MAREA_TypeRole role, const MAREA_Character8 *argumentText, MAREA_IntegerSize argumentLength, const MAREA_Character8 **outText, MAREA_IntegerSize *outLength);

    #define MAREA_SEMA_BINDING_LIMIT MAREA_INTEGER_SIZE(16)

    /**
     * @brief One generic name and the written type that it stands for, null while nothing bound it.
     */
    typedef struct MAREA_SemaBinding
    {
        const MAREA_Character8 *name;
        const MAREA_AstNode *type;
        MAREA_IntegerSize length;
    } MAREA_SemaBinding;

    /**
     * @brief The generic names that a written type may mention, each with its bound type.
     */
    typedef struct MAREA_SemaBindings
    {
        MAREA_SemaBinding items[MAREA_SEMA_BINDING_LIMIT];
        MAREA_IntegerSize count;
    } MAREA_SemaBindings;

    /**
     * @brief The written type of a value or of a target, with the generic names of the declaration that wrote it. A
     * bound type is a type of the reader, so it mentions none of these names.
     */
    typedef struct MAREA_SemaWrittenType
    {
        const MAREA_AstNode *type;
        MAREA_SemaBindings bindings;
    } MAREA_SemaWrittenType;

    /**
     * @brief Gives the written type of an expression: a local, a constant, a field, an element, the result of a call
     * of a function of the file, of a method or of a function value, and a struct literal.
     * @param context Context of the run. Must not be null.
     * @param expression Expression node. May be null.
     * @param outType Receives the type. Its node is null when sema does not know the type. Must not be null.
     * @return MAREA_BOOLEAN_TRUE when the node of outType is not null.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaWrittenTypeOf(const MAREA_SemaContext *context, const MAREA_AstNode *expression, MAREA_SemaWrittenType *outType);

    /**
     * @brief Replaces a bare generic name by its bound type (null when nothing bound it) and Self by the type of the
     * implementation block being visited.
     * @param context Context of the run. Must not be null.
     * @param type Type to resolve in place. Must not be null.
     */
    MAREA_EXTERN_DECL void MAREA_CALL MAREA_SemaResolveWrittenType(const MAREA_SemaContext *context, MAREA_SemaWrittenType *type);

    /**
     * @brief Finds a constant that a bare name reads: one of the implementation block being visited, else one of the
     * file.
     * @param context Context of the run. Must not be null.
     * @param name IDENTIFIER node. Must not be null.
     * @return The CONSTANT_DECLARATION, or null.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL const MAREA_AstNode *MAREA_CALL MAREA_SemaFindConstant(const MAREA_SemaContext *context, const MAREA_AstNode *name);

    /**
     * @brief Finds the declared type of an expression when it is cheap to know: a local or parameter, a
     * struct literal, a field of a known structure, or an element of an array, slice, vector or pointer.
     * @param context Context of the run. Must not be null.
     * @param expression Expression node. May be null.
     * @return A type node, or null when the type is unknown.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL const MAREA_AstNode *MAREA_CALL MAREA_SemaInferType(const MAREA_SemaContext *context, const MAREA_AstNode *expression);

    /**
     * @brief Tells whether the type arguments of a value differ from the declared generic type. Both types must have
     * type arguments. Two different heads (a registered type, a primitive, a structure or an enum of the file) differ;
     * with one head, two value arguments compare by text and two types by this rule again. A generic parameter in
     * scope, an alias, an import and an unknown type agree.
     * @param context Context of the run. Must not be null.
     * @param target Declared type with the generic names it may mention. May be null.
     * @param expression Value expression. A copy or move is looked through. May be null.
     * @return MAREA_BOOLEAN_TRUE when a pair of type arguments differs, else MAREA_BOOLEAN_FALSE.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaTypeArgumentsDiffer(const MAREA_SemaContext *context, const MAREA_SemaWrittenType *target, const MAREA_AstNode *expression);

    /**
     * @brief Finds the element type of a collection expression: one owned wrapper is peeled, then the first type
     * argument of vector, array or slice.
     * @param context Context of the run. Must not be null.
     * @param collection Collection expression. May be null.
     * @return The element type node, or null when it is unknown.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL const MAREA_AstNode *MAREA_CALL MAREA_SemaElementType(const MAREA_SemaContext *context, const MAREA_AstNode *collection);

    /**
     * @brief Records the references a node binds: the borrow parameters of a function, the variables of a
     * for each statement, the part of a partition and the name of a with statement.
     * @param context Context of the run. Must not be null.
     * @param node Node about to be visited. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaBindReferences(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Records the writability of the names a node binds: a parameter of a function, the variables
     * of a for each statement, the part of a partition and the name of a with statement. An entry with a
     * declaration is a read-only borrow, an entry without one is writable. Reports nothing.
     * @param context Context of the run. Must not be null.
     * @param node Node about to be visited. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaBindReadOnly(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Tells whether an expression is rooted in a read-only borrow. The root is the identifier at the
     * bottom of its member-access and index-access chain; a root that is not recorded is writable.
     * @param context Context of the run. Must not be null.
     * @param expression Expression node. May be null.
     * @return True when the closest binding of the root name is a read-only borrow.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaIsReadOnly(const MAREA_SemaContext *context, const MAREA_AstNode *expression);

    /**
     * @brief Tells whether a name is a reference that cannot leave its scope.
     * @param context Context of the run. Must not be null.
     * @param text Text of the name, not NUL terminated.
     * @param length Length of text in bytes.
     * @return True when the closest binding of the name is a reference.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaIsReference(const MAREA_SemaContext *context, const MAREA_Character8 *text, MAREA_IntegerSize length);

    /**
     * @brief Checks the ownership rules of one node: the "semantics" attribute on a parameter, the copy
     * and move rule of an assignment or local initializer, and a reference that is returned or stored in
     * a field.
     * @param context Context of the run. Must not be null.
     * @param node Node about to be visited. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckOwnership(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Tells whether a value of a type is by value: a primitive, an enum, a copy-contract library type, or
     * (when unknownIsValue is true) a type that sema cannot see. Such a value is copied, never moved out.
     * @param context Context of the run. Must not be null.
     * @param type Type node. May be null, which reads as unknown.
     * @param unknownIsValue True when a type that sema cannot see counts as by value.
     * @return True when the type is by value.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaTypeIsByValue(const MAREA_SemaContext *context, const MAREA_AstNode *type, MAREA_Boolean unknownIsValue);

    /**
     * @brief Tells whether every path of a block ends the function, by the same rule as the missing-return check.
     * @param context Context of the run. Must not be null.
     * @param block Block node. A null block counts as ending.
     * @return True when the block ends the function on every path.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaBlockTerminates(const MAREA_SemaContext *context, const MAREA_AstNode *block);

    /**
     * @brief State saved around one branch statement (if, switch) or loop while its children are visited: the
     * moved bit and the moved part of every local that exists before the statement, as the arms start, and as
     * the arms merge. Zero filled and inert for any other node.
     */
    typedef struct MAREA_SemaMoveFrame
    {
        MAREA_Boolean *base;
        MAREA_Boolean *merged;
        const MAREA_AstNode **partBase;
        const MAREA_AstNode **partMerged;
        MAREA_IntegerSize count;
        MAREA_Boolean armSeen;
        MAREA_Boolean hasFallback;
    } MAREA_SemaMoveFrame;

    /**
     * @brief Reports a read of a local that was moved: VALUE_MOVED_AGAIN when the read is the operand of a
     * move, USE_OF_MOVED_VALUE for any other read. A plain assignment target is not a read. A use of a local
     * through a path that holds, or lies inside, a part that was moved out is USE_OF_PARTIALLY_MOVED_VALUE, and
     * so is the move of a for each element that is not by value.
     * @param context Context of the run. Must not be null.
     * @param node Node about to be visited. Must not be null. Only an identifier is checked.
     * @param parent Parent of the node, or null at the root.
     * @param parentIndex Index of the node among the children of the parent.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaMoveCheckUse(MAREA_SemaContext * context, const MAREA_AstNode *node, const MAREA_AstNode *parent, MAREA_IntegerSize parentIndex);

    /**
     * @brief Records the effect of a node on the move state once its children were visited: a move of a whole
     * local marks it moved, a move of a field or an element of a local marks that part, a plain assignment to a
     * whole local or to the moved part makes it live again.
     * @param context Context of the run. Must not be null.
     * @param node Node whose children were visited. Must not be null.
     */
    MAREA_EXTERN_DECL void MAREA_CALL MAREA_SemaMoveRecord(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Opens a frame for a branch or loop node, before its scope is entered, so the names that the scope
     * binds are not part of the frame.
     * @param context Context of the run. Must not be null.
     * @param node Node about to be visited. Must not be null.
     * @param outFrame Receives the frame. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaMoveEnter(MAREA_SemaContext * context, const MAREA_AstNode *node, MAREA_SemaMoveFrame *outFrame);

    /**
     * @brief Starts one child of a branch or loop: an arm starts from the state the branch started with.
     * @param context Context of the run. Must not be null.
     * @param node Branch or loop node. Must not be null.
     * @param child Child about to be visited. May be null.
     * @param frame Frame of the node. Must not be null.
     */
    MAREA_EXTERN_DECL void MAREA_CALL MAREA_SemaMoveChildEnter(MAREA_SemaContext * context, const MAREA_AstNode *node, const MAREA_AstNode *child, MAREA_SemaMoveFrame *frame);

    /**
     * @brief Ends one child of a branch or loop: a condition joins the base state, an arm that does not end the
     * function joins the merge, and a loop body that moves an outer local without leaving the loop is reported.
     * @param context Context of the run. Must not be null.
     * @param node Branch or loop node. Must not be null.
     * @param child Child just visited. May be null.
     * @param frame Frame of the node. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaMoveChildLeave(MAREA_SemaContext * context, const MAREA_AstNode *node, const MAREA_AstNode *child, MAREA_SemaMoveFrame *frame);

    /**
     * @brief Closes a frame: a local is moved after a branch when any arm that reaches the end (no return, no break among its statements) moved it, or
     * when it was moved before a branch that has no else or default; after a loop no move of the body counts.
     * The moved part still counts only when every such arm moved the same part.
     * @param context Context of the run. Must not be null.
     * @param node Branch or loop node. Must not be null.
     * @param frame Frame of the node. Must not be null.
     */
    MAREA_EXTERN_DECL void MAREA_CALL MAREA_SemaMoveLeave(MAREA_SemaContext * context, const MAREA_AstNode *node, MAREA_SemaMoveFrame *frame);

    /**
     * @brief A parameter's effective passing mode: its own "semantics" attribute, or, when it has none,
     * the default by type class.
     */
    typedef enum MAREA_SemaParameterSemantics
    {
        MAREA_SEMA_PARAMETER_SEMANTICS_VALUE_READ_ONLY = MAREA_UINTEGER_8(0),
        MAREA_SEMA_PARAMETER_SEMANTICS_REFERENCE_READ_ONLY = MAREA_UINTEGER_8(1),
        MAREA_SEMA_PARAMETER_SEMANTICS_REFERENCE_MUTABLE = MAREA_UINTEGER_8(2),
    } MAREA_SemaParameterSemantics;

    /**
     * @brief Reads the effective passing mode of a PARAMETER: its own "semantics" attribute
     * (value_read_only, reference_read_only or reference_mutable), or, when it has none, the default by
     * type class - a primitive or the one documented by-value exception (an enum) is VALUE_READ_ONLY,
     * a move-in type (owned, task, vector) is REFERENCE_MUTABLE (it is never a borrow), anything else is
     * REFERENCE_READ_ONLY. The one place every ownership check reads a parameter's passing mode.
     * @param context Context of the run. Must not be null.
     * @param parameter PARAMETER node. Must not be null.
     * @return The effective semantics.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaParameterSemantics MAREA_CALL MAREA_SemaGetParameterSemantics(const MAREA_SemaContext *context, const MAREA_AstNode *parameter);

    /**
     * @brief Tells whether a PARAMETER carries a default value expression, as opposed to only its name,
     * type and, optionally, a trailing "semantics" attribute.
     * @param parameter PARAMETER node. May be null.
     * @return True when the parameter has a default value.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaParameterHasDefault(const MAREA_AstNode *parameter);

    /**
     * @brief Checks one function that carries the operator construct or destroy: it stands in a concrete
     * implementation of a structure or an enum, and it has the fixed shape (destroy has no parameter and
     * no result, construct has no result and every parameter defaulted). Any other node is ignored.
     * @param context Context of the run. Must not be null.
     * @param node Node about to be visited. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckLifecycle(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Rejects a direct call of a function that carries the operator construct or destroy, by name or
     * by the static form Type.name(...). Any other call is ignored.
     * @param context Context of the run. Must not be null.
     * @param call CALL_EXPRESSION node. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckLifecycleCall(MAREA_SemaContext * context, const MAREA_AstNode *call);

    /**
     * @brief Finds the construct operator of a concrete structure or enum: the member of its
     * implementation whose operator attribute is "construct". Used to resolve a call whose callee
     * names the type, Type(args), against construct's own parameters.
     * @param context Context of the run. Must not be null.
     * @param typeDeclaration STRUCTURE_DECLARATION or ENUM_DECLARATION node. Must not be null.
     * @return The FUNCTION_DECLARATION that carries construct, or null when the type declares none.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL const MAREA_AstNode *MAREA_CALL MAREA_SemaFindConstructOperator(const MAREA_SemaContext *context, const MAREA_AstNode *typeDeclaration);

    /**
     * @brief Finds the functions that the implementations of a structure or an enum of the file mark with
     * #[operator = "token"].
     * @param context Context of the run. Must not be null.
     * @param typeDeclaration STRUCTURE_DECLARATION or ENUM_DECLARATION node. Must not be null.
     * @param token Operator text without quotes. Must not be null.
     * @param tokenLength Length of token.
     * @param outCount Receives the count of such functions. May be null.
     * @return The first FUNCTION_DECLARATION, or null when the type declares none.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL const MAREA_AstNode *MAREA_CALL MAREA_SemaFindOperatorFunction(const MAREA_SemaContext *context, const MAREA_AstNode *typeDeclaration, const MAREA_Character8 *token, MAREA_IntegerSize tokenLength, MAREA_IntegerSize *outCount);

    /**
     * @brief Finds the functions that the implementations of a tree mark with #[operator = "token"] for a type
     * of that same tree. The type is matched by its name, so the tree must be the one that declares the type -
     * the counterpart of MAREA_SemaFindOperatorFunction for a structure or an enum found through a FOUND
     * namespace, whose implementation lives in that namespace's own tree rather than the file of the run.
     * @param root Tree of a namespace. May be null, which gives null.
     * @param typeDeclaration Declaration of the type in that tree. May be null, which gives null.
     * @param token Operator text without quotes. Must not be null.
     * @param tokenLength Length of token.
     * @param outCount Receives the count of such functions. May be null.
     * @return The first FUNCTION_DECLARATION, or null when the type declares none.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL const MAREA_AstNode *MAREA_CALL MAREA_SemaFindOperatorFunctionInTree(const MAREA_AstNode *root, const MAREA_AstNode *typeDeclaration, const MAREA_Character8 *token, MAREA_IntegerSize tokenLength, MAREA_IntegerSize *outCount);

    /**
     * @brief Checks that a call does not pass one name twice when one of the parameters is a write borrow.
     * @param context Context of the run. Must not be null.
     * @param call CALL_EXPRESSION node. Must not be null.
     * @param parameters PARAMETER_LIST of the callee. Must not be null.
     * @param arguments ARGUMENT_LIST of the call. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckBorrowArguments(MAREA_SemaContext * context, const MAREA_AstNode *call, const MAREA_AstNode *parameters, const MAREA_AstNode *arguments);

    /**
     * @brief Checks that a write-borrow parameter is given a writable place: a read-only borrow is rejected,
     * and so is a call result or a literal, which has no storage to write back.
     * @param context Context of the run. Must not be null.
     * @param parameters PARAMETER_LIST of the callee. Must not be null.
     * @param arguments ARGUMENT_LIST of the call. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckWriteArguments(MAREA_SemaContext * context, const MAREA_AstNode *parameters, const MAREA_AstNode *arguments);

    /**
     * @brief Checks that an existing value (a name, a field or an element) given to an owned parameter carries
     * copy or move: reports ASSIGNMENT_NEEDS_COPY_OR_MOVE at the argument otherwise. A call result, a literal,
     * an argument of an unknown type and a vector or task parameter raise nothing.
     * @param context Context of the run. Must not be null.
     * @param parameters PARAMETER_LIST of the callee. Must not be null.
     * @param arguments ARGUMENT_LIST of the call. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckOwnedArguments(MAREA_SemaContext * context, const MAREA_AstNode *parameters, const MAREA_AstNode *arguments);

    /**
     * @brief Checks the arguments of a spawn inside a fork_join block: each must be a part of a partition, a
     * literal, a constant, or a name that is neither a write borrow nor the source of an active mutable
     * partition. A spawn outside a fork_join block raises PARALLEL_CONSTRUCT_OUTSIDE_FORK_JOIN and nothing else.
     * @param context Context of the run. Must not be null.
     * @param node UNARY_EXPRESSION node whose operator is spawn. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckSpawn(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Compares one valid argument of a spawn with what the earlier workers of the same fork_join block
     * took, then records it. Two uses of one value, or of one value and a field of it, conflict when one is a
     * write, and CONFLICTING_PARALLEL_ACCESS is reported. A write in a spawn that repeats (inside a loop or
     * a partition body) of a value declared before the block conflicts with itself. An argument that is not a
     * place, or a callee that sema cannot see, is not recorded.
     * @param context Context of the run. Must not be null.
     * @param call CALL_EXPRESSION of the spawn. Must not be null.
     * @param index Index of the argument in the call.
     * @param argument The argument node. Must not be null.
     * @param ownStart Size of the capture table before the spawn, so two arguments of one call are not compared.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCaptureArgument(MAREA_SemaContext * context, const MAREA_AstNode *call, MAREA_IntegerSize index, const MAREA_AstNode *argument, MAREA_IntegerSize ownStart);

    /**
     * @brief Compares the source of a partition with what the workers of the same fork_join block took, then
     * records it as a write for a partition mutable and as a read for any other.
     * @param context Context of the run. Must not be null.
     * @param node PARTITION_STATEMENT node. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCapturePartition(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Checks that the arguments of one call do not name overlapping places (a field and its owner, one
     * field twice, one element twice, a loop element and its own collection, a value and a move of it) when one
     * of them is a write borrow or is moved. A name passed twice is left to MAREA_SemaCheckBorrowArguments.
     * Reports EXCLUSIVE_BORROW_CONFLICT.
     * @param context Context of the run. Must not be null.
     * @param call CALL_EXPRESSION node. Must not be null.
     * @param parameters PARAMETER_LIST of the callee. Must not be null.
     * @param arguments ARGUMENT_LIST of the call. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckAliasedArguments(MAREA_SemaContext * context, const MAREA_AstNode *call, const MAREA_AstNode *parameters, const MAREA_AstNode *arguments);

    /**
     * @brief Checks the body of a for each or a with statement against its source: while the body runs, the
     * source is borrowed, so a write of it, a move of it and a call that changes it (append and the like) report VALUE_CHANGED_WHILE_BORROWED. Any other node is ignored.
     * @param context Context of the run. Must not be null.
     * @param node Node in the visit. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckBorrowedSource(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Checks a statement that stands directly in a fork_join block (the code of the block, not of a
     * worker) against what the workers started before it took: a use of a value that a worker writes, or a
     * write of a value that a worker uses, reports CONFLICTING_PARALLEL_ACCESS. Any other node is ignored.
     * @param context Context of the run. Must not be null.
     * @param node Node in the visit. Must not be null.
     * @param parent Parent of the node, null for the root.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCaptureBody(MAREA_SemaContext * context, const MAREA_AstNode *node, const MAREA_AstNode *parent);

    /**
     * @brief Checks a partition statement: it needs an enclosing fork_join block in the current function, or
     * PARALLEL_CONSTRUCT_OUTSIDE_FORK_JOIN is reported.
     * @param context Context of the run. Must not be null.
     * @param node PARTITION_STATEMENT node. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, or ERROR_NULL_POINTER on a null argument.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckPartition(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Checks a break, a continue or a return inside the body of a partition: the body of a worker ends
     * only at its own "end", so a jump that leaves it is rejected. A break or a continue that targets a loop
     * inside the body is accepted. A jump outside every partition body is not checked here.
     * @param context Context of the run. Must not be null.
     * @param node BREAK_STATEMENT, CONTINUE_STATEMENT or RETURN_STATEMENT node. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, or ERROR_NULL_POINTER on a null argument.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckJump(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Finds the return type of a function or contract function: the first type after the parameter list.
     * @param function FUNCTION_DECLARATION, CONTRACT_FUNCTION or FUNCTION_TYPE node. May be null.
     * @return The type node, or null when there is none.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL const MAREA_AstNode *MAREA_CALL MAREA_SemaReturnType(const MAREA_AstNode *function);

    /**
     * @brief Checks the control flow of one node: a function with a return type ends every path with a
     * return, and a switch over an enum names every variant or has a default arm.
     * @param context Context of the run. Must not be null.
     * @param node Node about to be visited. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckControlFlow(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Reports TYPE_MISMATCH when the type that sema knows for an expression cannot be the primitive type
     * the context expects: a literal, a name with a declared type, a field or an element of a known type, a unary
     * or binary operator, or a call of a plain function of the file. Two primitives are the same only by name; a
     * number literal fits any number type and a fraction literal any float type. An expression with an unknown
     * type, and a type that is not a primitive, are accepted, because sema never guesses.
     * @param context Context of the run. Must not be null.
     * @param type NAMED_TYPE or FUNCTION_TYPE node that the value must have. May be null.
     * @param expression Expression node. May be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER when context is null, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckExpressionFit(MAREA_SemaContext * context, const MAREA_AstNode *type, const MAREA_AstNode *expression);

    /**
     * @brief Gives the FUNCTION_TYPE node that a written type stands for: the node itself, or the target of an
     * alias chain of the file (type Callback = function(text: string);).
     * @param context Context of the run. Must not be null.
     * @param type NAMED_TYPE or FUNCTION_TYPE node. May be null.
     * @return The FUNCTION_TYPE node, or null when the type is not a function type that sema can see.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL const MAREA_AstNode *MAREA_CALL MAREA_SemaResolveFunctionType(const MAREA_SemaContext *context, const MAREA_AstNode *type);

    /**
     * @brief Tells whether a function declaration has the signature of a function type: the same parameter count,
     * the same passing mode and type of each parameter, and the same result type, compared as written (an alias
     * renders as its original). A generic function, a function type that names an unbound generic and, with no
     * bindings, one that mentions a generic parameter in scope are never compared and give true.
     * @param context Context of the run. Must not be null.
     * @param function FUNCTION_DECLARATION node. Must not be null.
     * @param functionType FUNCTION_TYPE node. Must not be null.
     * @param bindings Generic names that functionType may mention. Must not be null.
     * @return MAREA_BOOLEAN_TRUE when the function fits or when sema cannot compare, MAREA_BOOLEAN_FALSE otherwise.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaFunctionFitsFunctionType(const MAREA_SemaContext *context, const MAREA_AstNode *function, const MAREA_AstNode *functionType, const MAREA_SemaBindings *bindings);

    /**
     * @brief Tells whether a value of one written function type fits a target function type: the same parameters, by
     * semantics and type, and the same result. A target that mentions an unbound generic name and a value that
     * mentions a generic name are not compared.
     * @param context Context of the run. Must not be null.
     * @param target Target, whose type is a FUNCTION_TYPE node. Must not be null.
     * @param value Value, whose type is a FUNCTION_TYPE node. Must not be null.
     * @return MAREA_BOOLEAN_TRUE when the value fits or is not compared.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaFunctionTypesFit(const MAREA_SemaContext *context, const MAREA_SemaWrittenType *target, const MAREA_SemaWrittenType *value);

    /**
     * @brief The check of MAREA_SemaCheckExpressionFit against a written type that may mention generic names, each
     * read as its bound type.
     * @param context Context of the run. Must not be null.
     * @param target Written type of the target. Must not be null; its type may be null.
     * @param expression Expression node. May be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckWrittenFit(MAREA_SemaContext * context, const MAREA_SemaWrittenType *target, const MAREA_AstNode *expression);

    /**
     * @brief Reports TYPE_MISMATCH the same way MAREA_SemaCheckExpressionFit does, against a primitive type
     * named by fixed text instead of a written NAMED_TYPE node: the shape of the signature of a member of
     * an EXTERNAL namespace, which the host gives as canonical type spellings, not as AST nodes.
     * @param context Context of the run. Must not be null.
     * @param primitiveName Primitive type name, not NUL terminated. May be null, which accepts anything.
     * @param primitiveLength Length of primitiveName in bytes.
     * @param expression Expression node. May be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER when context is null, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckExpressionFitsPrimitive(MAREA_SemaContext * context, const MAREA_Character8 *primitiveName, MAREA_IntegerSize primitiveLength, const MAREA_AstNode *expression);

    /**
     * @brief Reports LITERAL_OUT_OF_RANGE when an expression is an integer literal (decimal, 0x or 0b, with "_"
     * between digits, one leading minus and any parentheses allowed) whose value does not fit the integer primitive
     * that type names. A negated literal never fits an unsigned type, except zero. A float, string, boolean or
     * character target is never checked here, so TYPE_MISMATCH is the only code for it. A type that is null or is
     * not a primitive is checked against the widest range: the literal must fit uinteger64, or sinteger64 when it
     * is negative. An expression that is not an integer literal is accepted.
     * @param context Context of the run. Must not be null.
     * @param type NAMED_TYPE or FUNCTION_TYPE node that the value must have. May be null.
     * @param expression Expression node. May be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER when context is null, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckLiteralRange(MAREA_SemaContext * context, const MAREA_AstNode *type, const MAREA_AstNode *expression);

    /**
     * @brief Reports LITERAL_OUT_OF_RANGE the same way MAREA_SemaCheckLiteralRange does, against a primitive type
     * named by fixed text, the shape of the signature of a member of an EXTERNAL namespace.
     * @param context Context of the run. Must not be null.
     * @param primitiveName Primitive type name, not NUL terminated. May be null, which checks the widest range.
     * @param primitiveLength Length of primitiveName in bytes.
     * @param expression Expression node. May be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER when context is null, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckLiteralRangePrimitive(MAREA_SemaContext * context, const MAREA_Character8 *primitiveName, MAREA_IntegerSize primitiveLength, const MAREA_AstNode *expression);

    /**
     * @brief Runs MAREA_SemaCheckLiteralRange on every field entry of a struct literal, against the type that the
     * structure of the file declares for that field. A literal of a type that is not a structure of the file is
     * accepted, and a field the structure does not declare is checked against the widest range.
     * @param context Context of the run. Must not be null.
     * @param literal LITERAL_VALUE node. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER when an argument is null, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckLiteralFields(MAREA_SemaContext * context, const MAREA_AstNode *literal);

    /**
     * @brief Gives the primitive type that sema knows for a written type, the same type MAREA_SemaCheckExpressionFit
     * uses as its target. A local type alias is followed. Any type that is not a primitive gives false.
     * @param context Context of the run. Must not be null.
     * @param type NAMED_TYPE or FUNCTION_TYPE node. May be null.
     * @param outName Receives the primitive name, a pointer into the source or a static text, not NUL terminated.
     * Must not be null.
     * @param outLength Receives the byte length of outName. Must not be null.
     * @return MAREA_BOOLEAN_TRUE when type is a primitive, else MAREA_BOOLEAN_FALSE with both outputs cleared.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaPrimitiveOfType(const MAREA_SemaContext *context, const MAREA_AstNode *type, const MAREA_Character8 **outName, MAREA_IntegerSize *outLength);

    /**
     * @brief Gives the primitive type that sema knows for an expression, the same shape the TYPE_MISMATCH checks
     * compare. A number literal has no primitive of its own, so it gives false.
     * @param context Context of the run. Must not be null.
     * @param expression Expression node. May be null.
     * @param outName Receives the primitive name, a pointer into the source or a static text, not NUL terminated.
     * Must not be null.
     * @param outLength Receives the byte length of outName. Must not be null.
     * @return MAREA_BOOLEAN_TRUE when the expression has a known primitive type, else MAREA_BOOLEAN_FALSE with both
     * outputs cleared.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaPrimitiveOfExpression(const MAREA_SemaContext *context, const MAREA_AstNode *expression, const MAREA_Character8 **outName, MAREA_IntegerSize *outLength);

    /**
     * @brief Tells whether the type of an expression is known and is not boolean. An unknown type, a generic
     * parameter and a library type give false.
     * @param context Context of the run. Must not be null.
     * @param expression Expression node. May be null.
     * @param outName Receives the name of the type, or "another type". Must not be null.
     * @param outLength Receives the length of the name. Must not be null.
     * @return MAREA_BOOLEAN_TRUE when the value cannot be a boolean.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaIsSurelyNotBoolean(const MAREA_SemaContext *context, const MAREA_AstNode *expression, const MAREA_Character8 **outName, MAREA_IntegerSize *outLength);

    /**
     * @brief Tells whether the type of an expression is known and is no primitive, so a {} of a format text cannot
     * take it. An unknown type, a generic parameter and a library type give false.
     * @param context Context of the run. Must not be null.
     * @param expression Expression node. May be null.
     * @return MAREA_BOOLEAN_TRUE when the value cannot be printed.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaIsSurelyNotPrintable(const MAREA_SemaContext *context, const MAREA_AstNode *expression);

    /**
     * @brief Tells whether sema knows an expression is not an array. A number literal, a primitive (a string
     * included), a structure, an enum, a function value and a registered type with no index, no partition part
     * role and no owner role are known not to be an array; every other shape, an unclassified one included,
     * answers false.
     * @param context Context of the run. Must not be null.
     * @param expression Expression node. May be null.
     * @return MAREA_BOOLEAN_TRUE when the expression is known not to be an array, else MAREA_BOOLEAN_FALSE.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaExpressionIsKnownNotArray(const MAREA_SemaContext *context, const MAREA_AstNode *expression);

    /**
     * @brief Reports NEGATE_UNSIGNED when a unary minus has an operand of a known unsigned primitive type. A negated
     * literal is not this rule.
     * @param context Context of the run. Must not be null.
     * @param unary UNARY_EXPRESSION node. May be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER when context is null, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckNegation(MAREA_SemaContext * context, const MAREA_AstNode *unary);

    /**
     * @brief Reports SIGNED_DIVISION_OVERFLOW when an expression is a division or modulo whose left side folds to the
     * lowest value of a signed type and whose right side folds to -1. The signed type is the primitive of an operand,
     * else the primitive of targetType. With no known signed type nothing is reported.
     * @param context Context of the run. Must not be null.
     * @param targetType Declared type that holds the expression. May be null.
     * @param expression Expression node. May be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER when context is null, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckSignedDivision(MAREA_SemaContext * context, const MAREA_AstNode *targetType, const MAREA_AstNode *expression);

    /**
     * @brief Reports DIVISION_BY_ZERO for /, %, /= and %= whose divisor is a constant zero and the left side is an
     * integer, and SHIFT_COUNT_TOO_LARGE for a shift or compound shift whose constant count is negative or not below
     * the width of the left primitive integer type. A constant is an integer literal (decimal, 0x, 0b, "_"), one
     * leading minus on a constant, or a parenthesized constant; a named constant is not folded. Any other operator,
     * a divisor or count that is not constant, and a left side with no known width, raise nothing.
     * @param context Context of the run. Must not be null.
     * @param operatorKind Operator token of the binary expression or the compound assignment.
     * @param left Left operand node (the assignment target for a compound assignment). May be null.
     * @param right Right operand node. May be null.
     * @param position Position of the expression, used for the diagnostic.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, or ERROR_NULL_POINTER when context is null.
     */
    MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckConstantOperands(MAREA_SemaContext * context, MAREA_TokenKind operatorKind, const MAREA_AstNode *left, const MAREA_AstNode *right, MAREA_SourcePosition position);

    /**
     * @brief Finds the constant that an implementation block of this file gives a type, for Type.NAME or Self.NAME.
     * @param context Context of the run. May be null, which gives null.
     * @param typeName Identifier before the dot. May be null. A local of that name hides the type.
     * @param name Identifier after the dot. May be null.
     * @return The CONSTANT_DECLARATION, or null.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL const MAREA_AstNode *MAREA_CALL MAREA_SemaFindTypeConstant(const MAREA_SemaContext *context, const MAREA_AstNode *typeName, const MAREA_AstNode *name);

    /**
     * @brief Reports ASSIGNMENT_TO_CONSTANT for an assignment (= or a compound form) whose target is a file
     * constant, or a MEMBER_ACCESS or INDEX_ACCESS path whose root identifier is one. A local, parameter or for
     * variable of the same name hides the constant, so it raises nothing.
     * @param context Context of the run. Must not be null.
     * @param assignment ASSIGNMENT node: child 0 is the target. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, or ERROR_NULL_POINTER when an argument is null.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckConstantAssignment(MAREA_SemaContext * context, const MAREA_AstNode *assignment);

    /**
     * @brief Reports CYCLIC_CONSTANT once for each cycle of file constants, where the initial value of a constant
     * names a constant whose value leads back to the first one. A name counts only where it stands as a value: a
     * member name, a field key, a type and a call target are not followed. The cycle is reported at its member that
     * comes first in the file. A constant that only uses a cycle is not reported, and the search keeps its state in
     * the arena, with no recursion over the constants.
     * @param context Context of the run, after the name table is filled. Must not be null.
     * @param root Compilation unit node. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER when an argument is null, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckConstantCycles(MAREA_SemaContext * context, const MAREA_AstNode *root);

    /**
     * @brief Reports COMPILE_TIME_ASSERTION_FAILED for a compile_error macro call, whatever its arguments are, and for
     * a static_assert macro call with two arguments whose condition is a constant that is false. The condition is
     * read by a small evaluator: boolean, integer, float and string literals, a file constant in its declared type
     * (depth limit 32, so a cycle ends as unknown), size_of and align_of of a measured type, parentheses, not, unary
     * minus, and, or, the comparisons and + - * / %. Integer arithmetic wraps in the width of a narrow type. Overflow of
     * a 64-bit value, a division by zero, any other call, a name that is not a file constant (a local or a parameter of
     * the same name hides the constant) and every other node are unknown, and an unknown condition is accepted. Any
     * other macro, and a static_assert with another argument count, is skipped. The message holds the text of the
     * string literal argument when there is one.
     * @param context Context of the run. Must not be null.
     * @param call Macro call node. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER when an argument is null, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckMacroEvaluation(MAREA_SemaContext * context, const MAREA_AstNode *call);

    /**
     * @brief Tells whether a number literal fits a primitive type under the rule of MAREA_SemaCheckExpressionFit:
     * an integer literal fits any number type, a float literal fits float32 and float64 only.
     * @param kind MAREA_AST_KIND_INTEGER_LITERAL or MAREA_AST_KIND_FLOAT_LITERAL. Any other kind gives false.
     * @param name Primitive type name, not NUL terminated. Must not be null.
     * @param length Byte length of name.
     * @return MAREA_BOOLEAN_TRUE when the literal fits, else MAREA_BOOLEAN_FALSE.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaNumberLiteralFitsPrimitive(MAREA_AstKind kind, const MAREA_Character8 *name, MAREA_IntegerSize length);

    /**
     * @brief Returns the target type of a built-in conversion: the one type argument of convert<T>(x) when the call
     * has one argument and the unit binds no name convert of its own.
     * @param context Context of the run. Must not be null.
     * @param call CALL_EXPRESSION node. Must not be null.
     * @return The type argument node, or null when the call is not a built-in conversion.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL const MAREA_AstNode *MAREA_CALL MAREA_SemaConvertTarget(const MAREA_SemaContext *context, const MAREA_AstNode *call);

    /**
     * @brief Checks the expressions of one statement: every bare name is declared (UNDECLARED_NAME), a plain
     * assignment, a return value and the initializer of a constant fit the declared type (TYPE_MISMATCH). The
     * expressions checked are the initializer of a local, the two sides of an assignment, an expression
     * statement, the condition of an if, elseif and while, the value of a return and the value of a switch. A
     * call argument is checked by MAREA_SemaCheckCall and a local initializer by MAREA_SemaCheckOwnership.
     * @param context Context of the run. Must not be null.
     * @param node Node about to be visited. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckExpressions(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Reports NAME_ALREADY_DECLARED for a name that is declared twice in one scope: a generic parameter
     * that repeats an earlier one or names a top-level declaration, a repeated parameter, and a local that repeats
     * a parameter or a local of the same block. A name that hides one of an outer block raises nothing.
     * @param context Context of the run. Must not be null.
     * @param node Node about to be visited. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckDuplicateNames(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Records the name of a for, for each, partition or with statement in the local scope with no type, so
     * a local of an outer scope with the same name is hidden for the length of the statement.
     * @param context Context of the run. Must not be null.
     * @param node Node about to be visited. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaDeclareBinders(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Gives the places of the names that a for, for each, partition or with statement declares.
     * @param node Statement node. May be null.
     * @param outFirst Receives the first place. Must not be null.
     * @param outEnd Receives the place after the last one. Must not be null.
     * @return MAREA_BOOLEAN_TRUE for one of the four statements, else MAREA_BOOLEAN_FALSE with the outputs untouched.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaBinderRange(const MAREA_AstNode *node, MAREA_IntegerSize *outFirst, MAREA_IntegerSize *outEnd);

    /**
     * @brief Counts the names that MAREA_SemaDeclareBinders records for a node.
     * @param node Node. May be null.
     * @return The count, 0 for a node that declares no name.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_IntegerSize MAREA_CALL MAREA_SemaBinderCount(const MAREA_AstNode *node);

    /**
     * @brief Checks what the operands of an operator may be. A bitwise operator (&, |, ^, ~ and the compound forms)
     * rejects a float, a boolean, a string or a character operand with BITWISE_OPERAND_NOT_INTEGER; and, or and not
     * reject an operand that is not a boolean with LOGICAL_OPERAND_NOT_BOOLEAN; an arithmetic operator rejects a
     * boolean or a string operand, and a comparison rejects two booleans, with TYPE_MISMATCH. An operand of an
     * unknown type is accepted, and any other operator is ignored. The caller calls it only when the operands already agree in type, so one node
     * never carries this code together with TYPE_MISMATCH.
     * @param context Context of the run. Must not be null.
     * @param operatorKind Token kind of the operator.
     * @param left Left operand, or the only operand of a unary operator. May be null.
     * @param right Right operand. Null for a unary operator.
     * @param position Position the diagnostic is reported at.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null context, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckOperatorOperands(MAREA_SemaContext * context, MAREA_TokenKind operatorKind, const MAREA_AstNode *left, const MAREA_AstNode *right, MAREA_SourcePosition position);

    /**
     * @brief Raises LOCAL_WITHOUT_INITIAL_VALUE when a local has no written value, that is, fewer than three
     * children. The check is syntactic: a branch that assigns the local later does not change it. A local with an
     * error node as its name or type is not checked.
     * @param context Context of the run. Must not be null.
     * @param local The LOCAL_DECLARATION node. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckLocalInitializer(MAREA_SemaContext * context, const MAREA_AstNode *local);

    /**
     * @brief Raises NON_BOOLEAN_CONDITION when the condition of an if, an elseif or a while is a number, string or
     * character literal, or has a known primitive type that is not boolean. An unknown type raises nothing.
     * @param context Context of the run. Must not be null.
     * @param condition The condition expression, any parentheses included. May be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null context, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckCondition(MAREA_SemaContext * context, const MAREA_AstNode *condition);

    /**
     * @brief Tells whether a name is one of the built-in macros: assert, debug_assert, unreachable, compile_error,
     * static_assert, include_bytes, include_text, format, print, log, line, file, namespace and build_value.
     * @param text Text of the name, not NUL terminated. May be null when length is 0.
     * @param length Length of text in bytes.
     * @return MAREA_BOOLEAN_TRUE for a built-in macro name, else MAREA_BOOLEAN_FALSE.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaIsBuiltInMacroName(const MAREA_Character8 *text, MAREA_IntegerSize length);

    /**
     * @brief Reports RESERVED_MACRO_NAME for a name that a for, for each, partition or with statement declares and
     * that is a built-in macro. A parameter and a local are reported by MAREA_SemaDeclareLocal.
     * @param context Context of the run. Must not be null.
     * @param node Any node; another kind is skipped. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckBinderNames(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Tells whether a name is one of the 13 primitive type names: boolean, sinteger8 to sinteger64, uinteger8 to
     * uinteger64, float32, float64, character and string.
     * @param text Text of the name, not NUL terminated.
     * @param length Length of text in bytes.
     * @return MAREA_BOOLEAN_TRUE for a primitive type name, else MAREA_BOOLEAN_FALSE.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaIsPrimitiveTypeName(const MAREA_Character8 *text, MAREA_IntegerSize length);

    /**
     * @brief What a built-in macro gives as a value, as far as sema types it.
     */
    typedef enum MAREA_SemaMacroValue
    {
        MAREA_SEMA_MACRO_VALUE_UNKNOWN = MAREA_UINTEGER_8(0),
        MAREA_SEMA_MACRO_VALUE_NONE = MAREA_UINTEGER_8(1),
        MAREA_SEMA_MACRO_VALUE_STRING = MAREA_UINTEGER_8(2),
        MAREA_SEMA_MACRO_VALUE_UINTEGER_32 = MAREA_UINTEGER_8(3),
    } MAREA_SemaMacroValue;

    /**
     * @brief Gives the value of a built-in macro: NONE for assert, debug_assert, unreachable, compile_error,
     * static_assert, print and log, STRING for format, include_text, file and namespace, UINTEGER_32 for line, and
     * UNKNOWN for include_bytes (MAREA_SemaMacroTypeOf types it) and for a name that is no built-in macro.
     * @param text Text of the name, not NUL terminated. May be null when length is 0.
     * @param length Length of text in bytes.
     * @return The value.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaMacroValue MAREA_CALL MAREA_SemaMacroValueOf(const MAREA_Character8 *text, MAREA_IntegerSize length);

    /**
     * @brief The kind of type that the value of a macro call has, as far as sema types it.
     */
    typedef enum MAREA_SemaMacroTypeKind
    {
        MAREA_SEMA_MACRO_TYPE_KIND_UNKNOWN = MAREA_UINTEGER_8(0),
        MAREA_SEMA_MACRO_TYPE_KIND_PRIMITIVE = MAREA_UINTEGER_8(1),
        MAREA_SEMA_MACRO_TYPE_KIND_ENUM = MAREA_UINTEGER_8(2),
        MAREA_SEMA_MACRO_TYPE_KIND_REGISTERED = MAREA_UINTEGER_8(3),
    } MAREA_SemaMacroTypeKind;

    /**
     * @brief The type of the value of one macro call: a build_value! call has the type of its second argument
     * (a primitive, or an enum with its declaration), and a call of a macro that a shipped library registers has
     * the result type of the descriptor (the name is the name of that type). The bare include_bytes! has the type of
     * the macro of that name that marea.array registers. Every other call is UNKNOWN here.
     */
    typedef struct MAREA_SemaMacroType
    {
        const MAREA_AstNode *declaration;
        const MAREA_Character8 *name;
        MAREA_IntegerSize length;
        MAREA_SemaMacroTypeKind kind;
    } MAREA_SemaMacroType;

    /**
     * @brief Gives the type of the value of a macro call. build_value! with three arguments whose second one is a
     * primitive type name or an enum of the file gives that type. A call whose qualified name a require covers
     * and whose last name a registered macro owns gives the result type of the descriptor. A call with the wrong
     * shape, an unknown name or a name of a library that is off gives UNKNOWN, and MAREA_SemaCheckMacro reports it.
     * @param context Context of the run. Must not be null.
     * @param call MACRO_CALL node. May be null, which gives UNKNOWN.
     * @return The type.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaMacroType MAREA_CALL MAREA_SemaMacroTypeOf(const MAREA_SemaContext *context, const MAREA_AstNode *call);

    /**
     * @brief Gives the macro that the registry holds for a call (a qualified name, or the bare include_bytes!) and
     * the count that its expander gives.
     * @param context Context of the run. Must not be null.
     * @param call MACRO_CALL node. Must not be null.
     * @param outDescriptor Receives the macro. Must not be null.
     * @param outCount Receives the count. Must not be null.
     * @return MAREA_BOOLEAN_TRUE when the macro is known, its arguments match and its expander gives a count.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaMacroResultOf(const MAREA_SemaContext *context, const MAREA_AstNode *call, const MAREA_MacroDescriptor **outDescriptor, MAREA_IntegerSize *outCount);

    /**
     * @brief Checks the fit of the value of a registered macro call with the declared type it initializes. The
     * declared type must be the result type of the descriptor, and its type arguments must be the element type
     * of the descriptor and the count that the expander gives (the size of the file). A type that the registry
     * does not know, a type with no type argument, and an expander that fails (MAREA_SemaCheckMacro reports it)
     * raise nothing here. An expression that is no registered macro call raises nothing.
     * @param context Context of the run. Must not be null.
     * @param type NAMED_TYPE node that the value must have. May be null.
     * @param expression Expression node. May be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null context, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckMacroResultFit(MAREA_SemaContext * context, const MAREA_AstNode *type, const MAREA_AstNode *expression);

    /**
     * @brief What the build gave to one build_value! call.
     */
    typedef enum MAREA_SemaBuildGiven
    {
        MAREA_SEMA_BUILD_GIVEN_NOT_GIVEN = MAREA_UINTEGER_8(0),
        MAREA_SEMA_BUILD_GIVEN_UNKNOWN = MAREA_UINTEGER_8(1),
        MAREA_SEMA_BUILD_GIVEN_BOOLEAN = MAREA_UINTEGER_8(2),
        MAREA_SEMA_BUILD_GIVEN_INTEGER = MAREA_UINTEGER_8(3),
    } MAREA_SemaBuildGiven;

    /**
     * @brief Reads the value that the build settings of the context give to a build_value! call. NOT_GIVEN when
     * the context has no settings, no pair holds the name of the call, or the call is not a well-formed build_value!
     * call (the default then stands). BOOLEAN or INTEGER when a pair holds a text that converts to a boolean or to an
     * integer that fits 64 bits signed. UNKNOWN when the pair holds a text of another type (a float, a string, a
     * character, an enum), a text that does not fit its type (MAREA_SemaCheckMacro reports it) or an integer that
     * only fits 64 bits unsigned.
     * @param context Context of the run. Must not be null.
     * @param call MACRO_CALL node. May be null, which gives NOT_GIVEN.
     * @param outBoolean Receives the boolean when the answer is BOOLEAN. May be null.
     * @param outInteger Receives the integer when the answer is INTEGER. May be null.
     * @return The answer.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaBuildGiven MAREA_CALL MAREA_SemaBuildValueGiven(const MAREA_SemaContext *context, const MAREA_AstNode *call, MAREA_Boolean *outBoolean, MAREA_Sinteger64 *outInteger);

    /**
     * @brief Checks one call of a macro (a MACRO_CALL node): a built-in macro by its bare name, build_value!, or a
     * macro that a shipped library registers by its qualified name. A name that no macro has is UNKNOWN_MACRO, and a
     * qualified name whose namespace no import or require covers is UNIMPORTED_NAMESPACE. A call with the wrong number of arguments, a literal of the wrong kind for a condition or a
     * text, a log level that is not one of trace, debug, info, warning and error, or a format text whose count of
     * {} differs from the count of values is INVALID_MACRO_ARGUMENT. At most one diagnostic is raised for a call. A
     * call with an ERROR_NODE below it raises nothing. The type of a value is never checked.
     * @param context Context of the run. Must not be null.
     * @param call MACRO_CALL node. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckMacro(MAREA_SemaContext * context, const MAREA_AstNode *call);

    /**
     * @brief How a use of a full path stands against the imports and requires of the file.
     */
    typedef enum MAREA_SemaPathStatus
    {
        MAREA_SEMA_PATH_STATUS_NOT_A_PATH = MAREA_UINTEGER_8(0),
        MAREA_SEMA_PATH_STATUS_COVERED = MAREA_UINTEGER_8(1),
        MAREA_SEMA_PATH_STATUS_UNIMPORTED = MAREA_UINTEGER_8(2),
        MAREA_SEMA_PATH_STATUS_UNKNOWN = MAREA_UINTEGER_8(3),
    } MAREA_SemaPathStatus;

    /**
     * @brief Asks the resolvers about a namespace: the import resolver first, then the require registry when
     * the context has one.
     * @param context Context of the run. Must not be null.
     * @param text Text of the namespace, not NUL terminated.
     * @param length Length of text in bytes.
     * @param outRoot Receives the tree when the answer is FOUND, else null. Must not be null.
     * @return The answer of the first resolver that does not say NOT_FOUND, else NOT_FOUND.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaImportResult MAREA_CALL MAREA_SemaResolveNamespace(const MAREA_SemaContext *context, const MAREA_Character8 *text, MAREA_IntegerSize length, const MAREA_AstNode **outRoot);

    /**
     * @brief Asks the resolver that a keyword uses about a namespace: the import resolver for an import, the
     * require registry for a require (the import resolver again when the context has no registry).
     * @param context Context of the run. Must not be null.
     * @param kind Keyword of the declaration.
     * @param text Text of the namespace, not NUL terminated.
     * @param length Length of text in bytes.
     * @param outRoot Receives the tree when the answer is FOUND, else null. Must not be null.
     * @return The answer of the resolver of the keyword.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaImportResult MAREA_CALL MAREA_SemaResolveForKeyword(const MAREA_SemaContext *context, MAREA_SemaCoverKind kind, const MAREA_Character8 *text, MAREA_IntegerSize length, const MAREA_AstNode **outRoot);

    /**
     * @brief Gives the resolver that knows a namespace, for the signature of its members.
     * @param context Context of the run. Must not be null.
     * @param text Text of the namespace, not NUL terminated.
     * @param length Length of text in bytes.
     * @return The resolver, or null when none knows the namespace.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL const MAREA_SemaImportResolver *MAREA_CALL MAREA_SemaResolverOf(const MAREA_SemaContext *context, const MAREA_Character8 *text, MAREA_IntegerSize length);

    /**
     * @brief Records the full path that an import or a require makes legal, and reports AMBIGUOUS_NAMESPACE
     * when a path that the other keyword covers is covered again by this one.
     * @param context Context of the run. Must not be null.
     * @param kind Keyword of the declaration.
     * @param position Position of the declaration, for the report.
     * @param text Text of the path, in the arena or the source.
     * @param length Length of text in bytes.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCoverAdd(MAREA_SemaContext * context, MAREA_SemaCoverKind kind, MAREA_SourcePosition position, const MAREA_Character8 *text, MAREA_IntegerSize length);

    /**
     * @brief Tells whether a full path is covered: it is a recorded path or it lies below one.
     * @param context Context of the run. Must not be null.
     * @param text Text of the path, not NUL terminated.
     * @param length Length of text in bytes.
     * @return True when covered.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaPathIsCovered(const MAREA_SemaContext *context, const MAREA_Character8 *text, MAREA_IntegerSize length);

    /**
     * @brief Joins an IDENTIFIER, or a MEMBER_ACCESS chain of identifiers, into its dotted text.
     * @param context Context of the run. Must not be null.
     * @param node Expression to read. May be null.
     * @param outText Receives the text in the arena, or null when the node is no such chain. Must not be null.
     * @param outLength Receives the length. Must not be null.
     * @param outHead Receives the first IDENTIFIER of the chain, or null. May be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaChainJoin(MAREA_SemaContext * context, const MAREA_AstNode *node, const MAREA_Character8 **outText, MAREA_IntegerSize *outLength, const MAREA_AstNode **outHead);

    /**
     * @brief Classifies the use of a dotted path whose first segment is no declared name of the file: NOT_A_PATH
     * when the first segment is a local, a generic parameter or a name that is not a namespace alias, UNKNOWN when
     * no prefix of the path is a namespace that a resolver knows, COVERED when a recorded cover reaches the path
     * (or an alias stands for its first segment), UNIMPORTED when none does.
     * @param context Context of the run. Must not be null.
     * @param text Dotted text of the path, not NUL terminated.
     * @param length Length of text in bytes.
     * @param lastIsMember True when the last segment is a member and not a part of the namespace.
     * @param outStatus Receives the status. Must not be null.
     * @param outNamespace Receives the text of the longest namespace prefix, after an alias is expanded, in the
     * arena. May be null.
     * @param outNamespaceLength Receives its length. May be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaClassifyPath(MAREA_SemaContext * context, const MAREA_Character8 *text, MAREA_IntegerSize length, MAREA_Boolean lastIsMember, MAREA_SemaPathStatus *outStatus, const MAREA_Character8 **outNamespace, MAREA_IntegerSize *outNamespaceLength);

    /**
     * @brief Gives the name entry that a base of a member access stands for. A bare name gives its entry of the
     * name table. A full path (a chain, or a bare name that is no table entry) that a cover reaches and whose
     * whole text is a namespace gives a NAMESPACE entry made in the arena, as the import of that namespace used to
     * bind. Anything else gives null.
     * @param context Context of the run. Must not be null.
     * @param base Base of the member access. May be null.
     * @param member Member written after the base. May be null.
     * @param outEntry Receives the entry, or null. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaBaseEntry(MAREA_SemaContext * context, const MAREA_AstNode *base, const MAREA_AstNode *member, const MAREA_SemaName **outEntry);

    /**
     * @brief What a written type of a sequence holds: the shape that a descriptor with the index protocol and no
     * role gives. An inline run has the copy class and two type parameters (the element and the count). A growable
     * run (isGrowable) has the move class and one type parameter (the element).
     */
    typedef struct MAREA_SemaInlineRun
    {
        const MAREA_AstNode *type;
        const MAREA_AstNode *element;
        MAREA_Uinteger64 count;
        MAREA_Boolean hasCount;
        MAREA_Boolean isGrowable;
    } MAREA_SemaInlineRun;

    /**
     * @brief The members of an inline run, which the compiler implements itself.
     */
    typedef enum MAREA_SemaInlineRunMember
    {
        MAREA_SEMA_INLINE_RUN_MEMBER_NONE = MAREA_UINTEGER_8(0),
        MAREA_SEMA_INLINE_RUN_MEMBER_FRONT = MAREA_UINTEGER_8(1),
        MAREA_SEMA_INLINE_RUN_MEMBER_BACK = MAREA_UINTEGER_8(2),
        MAREA_SEMA_INLINE_RUN_MEMBER_SIZE = MAREA_UINTEGER_8(3),
        MAREA_SEMA_INLINE_RUN_MEMBER_MAX_SIZE = MAREA_UINTEGER_8(4),
        MAREA_SEMA_INLINE_RUN_MEMBER_EMPTY = MAREA_UINTEGER_8(5),
        MAREA_SEMA_INLINE_RUN_MEMBER_FILL = MAREA_UINTEGER_8(6),
        MAREA_SEMA_INLINE_RUN_MEMBER_SWAP = MAREA_UINTEGER_8(7),
        MAREA_SEMA_INLINE_RUN_MEMBER_FILLED = MAREA_UINTEGER_8(8),
        MAREA_SEMA_INLINE_RUN_MEMBER_CAPACITY = MAREA_UINTEGER_8(9),
        MAREA_SEMA_INLINE_RUN_MEMBER_RESERVE = MAREA_UINTEGER_8(10),
        MAREA_SEMA_INLINE_RUN_MEMBER_SHRINK_TO_FIT = MAREA_UINTEGER_8(11),
        MAREA_SEMA_INLINE_RUN_MEMBER_APPEND = MAREA_UINTEGER_8(12),
        MAREA_SEMA_INLINE_RUN_MEMBER_POP = MAREA_UINTEGER_8(13),
        MAREA_SEMA_INLINE_RUN_MEMBER_INSERT = MAREA_UINTEGER_8(14),
        MAREA_SEMA_INLINE_RUN_MEMBER_ERASE = MAREA_UINTEGER_8(15),
        MAREA_SEMA_INLINE_RUN_MEMBER_CLEAR = MAREA_UINTEGER_8(16),
        MAREA_SEMA_INLINE_RUN_MEMBER_RESIZE = MAREA_UINTEGER_8(17),
        MAREA_SEMA_INLINE_RUN_MEMBER_DATA = MAREA_UINTEGER_8(18),
    } MAREA_SemaInlineRunMember;

    /**
     * @brief One call whose receiver is an inline run. member is NONE for a name that the run does not have.
     * written is the type of the receiver with the bindings of its frame.
     */
    typedef struct MAREA_SemaInlineRunCall
    {
        const MAREA_AstNode *receiver;
        const MAREA_AstNode *name;
        MAREA_SemaWrittenType written;
        MAREA_SemaInlineRun run;
        MAREA_IntegerSize argumentCount;
        MAREA_SemaInlineRunMember member;
        MAREA_Boolean isStatic;
    } MAREA_SemaInlineRunCall;

    /**
     * @brief Reads a written type as an inline run. The count is known when it is written as an integer literal.
     * @return MAREA_BOOLEAN_TRUE when the type is an inline run.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaInlineRunOfType(const MAREA_SemaContext *context, const MAREA_AstNode *type, MAREA_SemaInlineRun *outRun);

    /**
     * @brief Reads the written type of an expression as an inline run.
     * @param outWritten Receives the written type; its node is null when sema does not know it. Must not be null.
     * @return MAREA_BOOLEAN_TRUE when the type is an inline run.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaInlineRunOfValue(const MAREA_SemaContext *context, const MAREA_AstNode *expression, MAREA_SemaWrittenType *outWritten, MAREA_SemaInlineRun *outRun);

    /**
     * @brief Tells whether a written type is a type that the language ships, under the root marea, whose members the
     * compiler gives. The members of a type that a host registers may come from its signatures.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaInlineRunIsShipped(const MAREA_SemaContext *context, const MAREA_AstNode *type);

    /**
     * @brief Finds the member of a run that a name gives, on the type itself when isStatic is true, of a growable
     * run when isGrowable is true.
     * @param outArgumentCount Receives the argument count of a member that is found. May be null.
     * @return The member, or NONE.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaInlineRunMember MAREA_CALL MAREA_SemaInlineRunMemberOf(const MAREA_AstNode *name, MAREA_Boolean isStatic, MAREA_Boolean isGrowable, MAREA_IntegerSize *outArgumentCount);

    /**
     * @brief Reads a call expression as a call of a member of an inline run, on a value or on the type itself.
     * @return MAREA_BOOLEAN_TRUE when the receiver is an inline run.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaInlineRunCallOf(const MAREA_SemaContext *context, const MAREA_AstNode *call, MAREA_SemaInlineRunCall *outCall);

    /**
     * @brief Checks a call of a member of an inline run: the name, the argument count, the Copyable element, the
     * writable receiver, the fit of a value and the two arrays of a swap.
     * @param outHandled Receives MAREA_BOOLEAN_TRUE when the call is one of an inline run. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckInlineRunCall(MAREA_SemaContext * context, const MAREA_AstNode *node, MAREA_Boolean *outHandled);

    /**
     * @brief Reports a copy of a growable run whose element does not meet the contract Copyable, since the copy
     * is a deep copy of the elements.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckGrowableRunCopy(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Reports a constant index of an INDEX_ACCESS that is not below the count of its inline run.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckInlineRunIndex(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Checks the entries of a LITERAL_VALUE of an inline run against its count.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckInlineRunLiteral(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Reads an INTEGER_LITERAL node.
     * @return MAREA_BOOLEAN_TRUE when the node is an integer literal that fits 64 bits.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaReadIntegerLiteral(const MAREA_AstNode *node, MAREA_Uinteger64 *outValue);

    /**
     * @brief Tells whether a member name is one of the library calls that change their receiver in place.
     * @param method Member name node of a method callee. Null or a node that is not an identifier gives false.
     * @return MAREA_BOOLEAN_TRUE when the name is one of those calls, else MAREA_BOOLEAN_FALSE.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaIsChangingMethod(const MAREA_AstNode *method);

    /**
     * @brief Tells whether two places may name the same storage.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaPlacesAlias(const MAREA_AstNode *left, const MAREA_AstNode *right);

    /**
     * @brief Tells whether a written type meets the contract Copyable. A type that sema cannot see meets it.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaIsCopyable(const MAREA_SemaContext *context, const MAREA_AstNode *type);

    /**
     * @brief Reads the file of a call of a registered macro whose result is an array of uinteger8: the bytes of the
     * file that its argument names, copied into the arena with their path.
     * @param outFile Receives the file, or null when the call is no such macro or the resolver gives no bytes. Must
     * not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS or MAREA_SEMA_EXCEPT_ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaMacroIncludedFile(const MAREA_SemaContext *context, const MAREA_AstNode *call, const MAREA_SemaIncludedFile **outFile);

    /**
     * @brief Reads a written type as a tuple.
     * @param outArguments Receives the TYPE_ARGUMENTS node, or null when the type writes none. May be null.
     * @return MAREA_BOOLEAN_TRUE when the type is a tuple.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaTupleOfType(const MAREA_SemaContext *context, const MAREA_AstNode *type, const MAREA_AstNode **outArguments);

    /**
     * @brief The written type of the element that a constant index of a tuple names.
     * @return The type, or null when the type is no tuple or the key is no integer literal below the arity.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL const MAREA_AstNode *MAREA_CALL MAREA_SemaTupleElement(const MAREA_SemaContext *context, const MAREA_AstNode *type, const MAREA_AstNode *key);

    /**
     * @brief Reports a written tuple type whose arity is outside the limits, or that holds an element with no layout.
     * @return MAREA_SEMA_EXCEPT_SUCCESS or MAREA_SEMA_EXCEPT_ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckTupleType(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Reports an index of a tuple that is no integer literal, or that is not below its arity.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckTupleIndex(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Reports UNDECLARED_OPERATOR on an INDEX_ACCESS of a structure, of the file of the run or of a
     * FOUND namespace, that no implementation of its own tree marks with "[]". Any other value raises nothing.
     * @param context Context of the run. Must not be null.
     * @param node INDEX_ACCESS node. Must not be null.
     * @return MAREA_SEMA_EXCEPT_SUCCESS, ERROR_NULL_POINTER on a null argument, or ERROR_OUT_OF_MEMORY.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckIndexOperator(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Checks the entries of a LITERAL_VALUE of a tuple: their count, their types, and copy or move for a
     * value that exists and is not held by value. A literal with no entry is the zero value.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckTupleLiteral(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Checks a method call whose receiver is a tuple: swap is the only one.
     * @param outHandled Receives MAREA_BOOLEAN_TRUE when the receiver is a tuple. Must not be null.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckTupleCall(MAREA_SemaContext * context, const MAREA_AstNode *node, MAREA_Boolean *outHandled);

    /**
     * @brief Checks a binary expression with a tuple on a side: only == and != of two tuples of one type, whose
     * elements are primitives, enums or tuples of these.
     * @param outHandled Receives MAREA_BOOLEAN_TRUE when a side is a tuple. Must not be null.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckTupleOperands(MAREA_SemaContext * context, const MAREA_AstNode *expression, MAREA_Boolean *outHandled);

    /**
     * @brief Reports a for each whose collection is a tuple.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckTupleForEach(MAREA_SemaContext * context, const MAREA_AstNode *node);

    /**
     * @brief Tells whether every element of a written tuple type meets the contract Copyable.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaTupleIsCopyable(const MAREA_SemaContext *context, const MAREA_AstNode *type);

    /**
     * @brief Tells whether a type can be held by value in a holder with the given roles.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_Boolean MAREA_CALL MAREA_SemaHasKnownLayout(const MAREA_SemaContext *context, const MAREA_AstNode *type, MAREA_TypeRole holderRoles);

    /**
     * @brief Tells whether a place needs storage of this function that is not a read-only borrow, and reports the
     * write of a member that is named name when it does not.
     */
    MAREA_NODISCARD MAREA_EXTERN_DECL MAREA_SemaExcept MAREA_CALL MAREA_SemaCheckWritablePlace(MAREA_SemaContext * context, const MAREA_AstNode *place, const MAREA_AstNode *name);

MAREA_END_EXTERN_C

#endif /* MAREA_INTERNAL_SEMA_MAREASEMAINTERNAL_H */
