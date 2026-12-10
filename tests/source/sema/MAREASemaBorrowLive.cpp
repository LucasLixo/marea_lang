// Copyright (c) 2026 Paulo Lucas Alves Franca
// Licensed under the MIT License. See LICENSE.txt for full terms.

#include "tests/dependencies.hpp"

#include "tests/MAREASemaHelpers.hpp"

namespace
{
    using Codes = std::vector<MAREA_Uinteger32>;

    constexpr MAREA_Uinteger32 EXCLUSIVE{ MAREA_SEMA_DIAGNOSTIC_CODE_EXCLUSIVE_BORROW_CONFLICT };

    constexpr MAREA_Uinteger32 CHANGED{ MAREA_SEMA_DIAGNOSTIC_CODE_VALUE_CHANGED_WHILE_BORROWED };

    const std::string HEAD{ "structure P x: sinteger32; end structure B inner: P; other: P; end function w(#[semantics = reference_mutable] a: P, #[semantics = reference_mutable] b: P) end function r(#[semantics = reference_read_only] a: P, #[semantics = reference_read_only] b: P) end function wr(#[semantics = reference_mutable] a: P, #[semantics = reference_read_only] b: B) end function wt(#[semantics = reference_mutable] a: P, b: owned<P>) end function pair(#[semantics = reference_mutable] item: P, #[semantics = reference_read_only] all: vector<P>) end function make(): P return P{ x = 1 }; end " };

    Codes MAREA_codesOf(const std::string &body)
    {
        MAREA_SemaFixture fixture([](const std::string &, const MAREA_AstNode **) { return MAREA_SEMA_IMPORT_RESULT_EXTERNAL; });

        if (fixture.MAREA_sema("namespace main; " + HEAD + body) != MAREA_SEMA_EXCEPT_SUCCESS) {
            return { 0 };
        }

        return fixture.MAREA_semaCodes();
    }
} // namespace

TEST(MAREASemaBorrowLive, OneCallThatSharesAPlaceWithAWriteBorrowIsRejected)
{
    GTEST_COUT << "Validating one call cannot pass overlapping places when one is a write borrow." << std::endl;

    EXPECT_EQ(MAREA_codesOf("function f() local b: B = B{ inner = make(), other = make() }; w(b.inner, b.inner); end"), Codes{ EXCLUSIVE }) << "One field passed twice to write borrows must raise 3019.";

    EXPECT_EQ(MAREA_codesOf("function f(#[semantics = reference_mutable] v: vector<P>) w(v[0], v[0]); end"), Codes{ EXCLUSIVE }) << "One element passed twice to write borrows must raise 3019.";

    EXPECT_EQ(MAREA_codesOf("function f() local b: B = B{ inner = make(), other = make() }; wr(b.inner, b); end"), Codes{ EXCLUSIVE }) << "A field and its owner passed to a write and a read borrow must raise 3019.";

    EXPECT_EQ(MAREA_codesOf("function f() local p: P = make(); wt(p, move p); end"), Codes{ EXCLUSIVE }) << "A value passed to a write borrow and moved in the same call must raise 3019.";

    EXPECT_EQ(MAREA_codesOf("function f(#[semantics = reference_mutable] v: vector<P>) for each item in mutable v do pair(item, v); end end"), Codes{ EXCLUSIVE }) << "A mutable loop element and its own vector in one call must raise 3019.";
}

TEST(MAREASemaBorrowLive, OneCallThatSharesNoPlaceOrOnlyReadsIsAccepted)
{
    GTEST_COUT << "Validating disjoint fields and two read borrows of one place raise nothing." << std::endl;

    EXPECT_TRUE(MAREA_codesOf("function f() local b: B = B{ inner = make(), other = make() }; w(b.inner, b.other); end").empty()) << "Two fields of one value must raise nothing.";

    EXPECT_TRUE(MAREA_codesOf("function f() local b: B = B{ inner = make(), other = make() }; r(b.inner, b.inner); end").empty()) << "Two read borrows of one field must raise nothing.";

    EXPECT_TRUE(MAREA_codesOf("function f(#[semantics = reference_mutable] v: vector<P>) w(v[0], v[1]); end").empty()) << "Two elements with two literal indices must raise nothing.";

    EXPECT_TRUE(MAREA_codesOf("function f() local p: P = make(); wt(p, copy p); end").empty()) << "A write borrow and a copy of one value must raise nothing.";
}

TEST(MAREASemaBorrowLive, ValueChangedWhileAForEachReadsItIsRejected)
{
    GTEST_COUT << "Validating a vector cannot be moved, written or appended to while a for each walks it." << std::endl;

    EXPECT_EQ(MAREA_codesOf("function f(v: owned<vector<P>>): sinteger32 for each item in v do local other: vector<P> = move v; break; end return 1; end"), Codes{ CHANGED }) << "A move of the walked vector must raise 3073.";

    EXPECT_EQ(MAREA_codesOf("function f(#[semantics = reference_mutable] v: vector<P>): sinteger32 for each item in v do v[0] = make(); end return 1; end"), Codes{ CHANGED }) << "A write of an element of the walked vector must raise 3073.";

    EXPECT_EQ(MAREA_codesOf("function f(#[semantics = reference_mutable] v: vector<P>): sinteger32 for each item in mutable v do v.append(make()); end return 1; end"), Codes{ CHANGED }) << "An append to the walked vector must raise 3073.";
}

TEST(MAREASemaBorrowLive, SourceOfAWithBlockChangedInsideIsRejected)
{
    GTEST_COUT << "Validating the source of a with block cannot be written or moved inside the block." << std::endl;

    EXPECT_EQ(MAREA_codesOf("function f(): sinteger32 local p: P = make(); with p as view do p.x = 2; end return 1; end"), Codes{ CHANGED }) << "A write of the source must raise 3073.";

    EXPECT_EQ(MAREA_codesOf("function f(): sinteger32 local p: P = make(); with p as view do local o: P = move p; end return 1; end"), Codes{ CHANGED }) << "A move of the source must raise 3073.";
}

TEST(MAREASemaBorrowLive, BorrowThatHasEndedOrOtherValuesAreAccepted)
{
    GTEST_COUT << "Validating a change after the block, of another value, or through the loop name raises nothing." << std::endl;

    EXPECT_TRUE(MAREA_codesOf("function f(#[semantics = reference_mutable] v: vector<P>): sinteger32 for each item in v do end v[0] = make(); return 1; end").empty()) << "A write after the loop has ended must raise nothing.";

    EXPECT_TRUE(MAREA_codesOf("function f(#[semantics = reference_mutable] v: vector<P>): sinteger32 for each item in mutable v do item.x = 2; end return 1; end").empty()) << "A write through the loop name must raise nothing.";

    EXPECT_TRUE(MAREA_codesOf("function f(v: vector<P>): sinteger32 local q: P = make(); for each item in v do q.x = 2; end return 1; end").empty()) << "A write of another local must raise nothing.";

    EXPECT_TRUE(MAREA_codesOf("function f(): sinteger32 local p: P = make(); with p as view do end p.x = 2; return 1; end").empty()) << "A write after the with block must raise nothing.";

    EXPECT_TRUE(MAREA_codesOf("function f(): sinteger32 with make() as view do view.x = 2; end return 1; end").empty()) << "A with over a call result may write its own name.";
}

TEST(MAREASemaBorrowLive, ParenthesesDoNotHideAPlaceFromTheBorrowRules)
{
    GTEST_COUT << "Validating a place in parentheses overlaps like the bare place, in one call and in a borrowed source." << std::endl;

    EXPECT_EQ(MAREA_codesOf("function f() local b: B = B{ inner = make(), other = make() }; w((b.inner), b.inner); end"), Codes{ EXCLUSIVE }) << "A parenthesized field passed twice to write borrows must raise 3019.";

    EXPECT_EQ(MAREA_codesOf("function f() local p: P = make(); wt(p, move (p)); end"), Codes{ EXCLUSIVE }) << "A move of a parenthesized value next to its write borrow must raise 3019.";

    EXPECT_EQ(MAREA_codesOf("function f() local p: P = make(); w((p), (p)); end"), Codes{ EXCLUSIVE }) << "One name passed twice in parentheses must raise 3019 once.";

    EXPECT_EQ(MAREA_codesOf("function f(): sinteger32 local p: P = make(); with (p) as view do p.x = 2; end return 1; end"), Codes{ CHANGED }) << "A write of a parenthesized with source must raise 3073.";

    EXPECT_EQ(MAREA_codesOf("function f(): sinteger32 local p: P = make(); with p as view do (p).x = 2; end return 1; end"), Codes{ CHANGED }) << "A write through parentheses must raise 3073.";

    EXPECT_EQ(MAREA_codesOf("function f(): sinteger32 local p: P = make(); with p as view do local o: P = move (p); end return 1; end"), Codes{ CHANGED }) << "A move of the parenthesized source must raise 3073.";

    EXPECT_EQ(MAREA_codesOf("function f(#[semantics = reference_mutable] v: vector<P>): sinteger32 for each item in v do (v).append(make()); end return 1; end"), Codes{ CHANGED }) << "An append through parentheses must raise 3073.";
}

namespace
{
    constexpr MAREA_Uinteger32 PARALLEL{ MAREA_SEMA_DIAGNOSTIC_CODE_CONFLICTING_PARALLEL_ACCESS };
} // namespace

TEST(MAREASemaBorrowLive, ParenthesesDoNotHideAPlaceFromTheForkJoinRule)
{
    GTEST_COUT << "Validating a parenthesized use in a fork_join block is the same use as the bare one." << std::endl;

    EXPECT_EQ(MAREA_codesOf("function f() local p: P = make(); fork_join spawn r(p, p); (p) = make(); end end"), Codes{ PARALLEL }) << "A write of a parenthesized name that a worker reads must raise 3074.";

    EXPECT_EQ(MAREA_codesOf("function f() local p: P = make(); fork_join spawn r(p, p); (p).x = 2; end end"), Codes{ PARALLEL }) << "A write of a field of a parenthesized name must raise 3074.";

    EXPECT_EQ(MAREA_codesOf("function f() local p: P = make(); local q: P = make(); fork_join spawn r(p, p); w((p), q); end end"), Codes{ PARALLEL }) << "A parenthesized write borrow in the block must raise 3074.";
}

TEST(MAREASemaBorrowLive, SourceOfAWithBlockIsAUseInTheForkJoinBlock)
{
    GTEST_COUT << "Validating a with block over a value that a worker writes is a use of it." << std::endl;

    EXPECT_EQ(MAREA_codesOf("function f() local p: P = make(); local q: P = make(); fork_join spawn w(p, q); with p as view do end end end"), Codes{ PARALLEL }) << "A with over a value that a worker writes must raise 3074.";

    EXPECT_TRUE(MAREA_codesOf("function f() local p: P = make(); fork_join spawn r(p, p); with p as view do end end end").empty()) << "A with over a value that a worker only reads must raise nothing.";
}

TEST(MAREASemaBorrowLive, MoveOrChangingMethodInTheForkJoinBlockIsAWrite)
{
    GTEST_COUT << "Validating the block cannot move or change in place a value that a worker reads." << std::endl;

    EXPECT_EQ(MAREA_codesOf("function f() local p: P = make(); fork_join spawn r(p, p); local o: P = move p; end end"), Codes{ PARALLEL }) << "A move of a value that a worker reads must raise 3074.";

    EXPECT_EQ(MAREA_codesOf("function g(#[semantics = reference_read_only] all: vector<P>) end function f() local v: vector<P> = vector<P>{}; fork_join spawn g(v); v.append(make()); end end"), Codes{ PARALLEL }) << "An append to a vector that a worker reads must raise 3074.";

    EXPECT_TRUE(MAREA_codesOf("function g(#[semantics = reference_read_only] all: vector<P>) end function f() local v: vector<P> = vector<P>{}; fork_join spawn g(v); local n: uinteger64 = v.size(); end end").empty()) << "A method that only reads must raise nothing.";
}

TEST(MAREASemaBorrowLive, CollectionOfAForEachKeepsItsOwnIdentity)
{
    GTEST_COUT << "Validating the walked collection stays the same value for the fork_join rule and for an outer loop name." << std::endl;

    const std::string VECTORS{ "function wv(#[semantics = reference_mutable] v: vector<P>) end function rv(#[semantics = reference_read_only] v: vector<P>) end function both(#[semantics = reference_mutable] a: vector<P>, all: vector<vector<P>>) end " };

    EXPECT_EQ(MAREA_codesOf(VECTORS + "function f() local v: vector<P> = vector<P>{}; fork_join spawn wv(v); for each item in v do end end end"), Codes{ PARALLEL }) << "A for each over a vector that a worker writes must raise 3074.";

    EXPECT_EQ(MAREA_codesOf(VECTORS + "function f() local v: vector<P> = vector<P>{}; fork_join spawn rv(v); for each item in mutable v do end end end"), Codes{ PARALLEL }) << "A mutable for each over a vector that a worker reads must raise 3074.";

    EXPECT_EQ(MAREA_codesOf(VECTORS + "function f(#[semantics = reference_mutable] vv: vector<vector<P>>) for each a in mutable vv do for each item in a do both(a, vv); end end end"), Codes{ EXCLUSIVE }) << "An outer loop name walked by an inner loop must still stand for its source.";
}

TEST(MAREASemaBorrowLive, CollectionOfAForEachIsNoReference)
{
    GTEST_COUT << "Validating a local vector can be returned from a loop that walks it." << std::endl;

    EXPECT_TRUE(MAREA_codesOf("function f(): vector<P> local v: vector<P> = vector<P>{}; for each item in v do return v; end return vector<P>{}; end").empty()) << "A local that is walked is no borrow, so it can be returned.";
}

TEST(MAREASemaBorrowLive, ParenthesizedCalleeIsTheSameMethod)
{
    GTEST_COUT << "Validating parentheses around a method callee hide nothing from the escape and fork_join rules." << std::endl;

    EXPECT_EQ(MAREA_codesOf("function f(#[semantics = reference_mutable] all: vector<P>, p: P) (all.append)(p); end"), Codes{ MAREA_SEMA_DIAGNOSTIC_CODE_REFERENCE_ESCAPES_SCOPE }) << "A borrow stored by a parenthesized append must raise 3018.";

    EXPECT_EQ(MAREA_codesOf("function g(#[semantics = reference_read_only] all: vector<P>) end function f() local v: vector<P> = vector<P>{}; fork_join spawn g(v); (v.append)(make()); end end"), Codes{ PARALLEL }) << "A parenthesized append to a vector that a worker reads must raise 3074.";

    EXPECT_EQ(MAREA_codesOf("function f() local p: P = make(); local q: P = make(); fork_join spawn r(p, p); (w)(p, q); end end"), Codes{ PARALLEL }) << "A parenthesized callee must keep the write borrows of its parameters.";

    EXPECT_EQ(MAREA_codesOf("function f() local p: P = make(); (w)(p, p); end"), Codes{ EXCLUSIVE }) << "A parenthesized callee must give the same value to two write borrows only with EXCLUSIVE_BORROW_CONFLICT.";
}

TEST(MAREASemaBorrowLive, MethodReceiverInTheForkJoinBlockIsAUse)
{
    GTEST_COUT << "Validating a method call in the block uses the whole receiver." << std::endl;

    EXPECT_EQ(MAREA_codesOf("implementation B function get(self: B): sinteger32 return 1; end end function f() local b: B = B{ inner = make(), other = make() }; local q: P = make(); fork_join spawn w(b.inner, q); local n: sinteger32 = b.get(); end end"), Codes{ PARALLEL }) << "A method on a value whose field a worker writes must raise 3074.";
}

TEST(MAREASemaBorrowLive, MemberNameIsNoUseInTheForkJoinBlock)
{
    GTEST_COUT << "Validating the member name after a call result is not read as a local of the same name." << std::endl;

    EXPECT_TRUE(MAREA_codesOf("function f() local x: P = make(); local q: P = make(); fork_join spawn w(x, q); local n: sinteger32 = make().x; end end").empty()) << "A field of a call result is not the local with the same name.";
}

TEST(MAREASemaBorrowLive, LoopNameOverALoopNameStandsForTheOuterSource)
{
    GTEST_COUT << "Validating the element of an inner loop over an outer loop name is part of the outer source." << std::endl;

    EXPECT_EQ(MAREA_codesOf("function both(#[semantics = reference_mutable] item: P, all: vector<P>) end function f(#[semantics = reference_mutable] vv: vector<vector<P>>) for each a in mutable vv do for each item in mutable a do both(item, a); end end end"), Codes{ EXCLUSIVE }) << "An inner element and its own collection in one call must raise 3019.";
}

TEST(MAREASemaBorrowLive, TwoFieldsOfOneLoopElementDoNotOverlap)
{
    GTEST_COUT << "Validating two fields of one loop element are two places, and one field twice is one place." << std::endl;

    EXPECT_TRUE(MAREA_codesOf("function f(#[semantics = reference_mutable] v: vector<B>) for each item in mutable v do w(item.inner, item.other); end end").empty()) << "Two fields of one element must raise nothing.";

    EXPECT_EQ(MAREA_codesOf("function f(#[semantics = reference_mutable] v: vector<B>) for each item in mutable v do w(item.inner, item.inner); end end"), Codes{ EXCLUSIVE }) << "One field of one element passed twice must raise 3019.";
}

TEST(MAREASemaBorrowLive, LiteralIndicesCompareByValue)
{
    GTEST_COUT << "Validating one element written with two spellings of its index is one element." << std::endl;

    EXPECT_EQ(MAREA_codesOf("function f(#[semantics = reference_mutable] v: vector<P>) w(v[1], v[0x1]); end"), Codes{ EXCLUSIVE }) << "One element under two spellings must raise 3019.";

    EXPECT_TRUE(MAREA_codesOf("function f(#[semantics = reference_mutable] v: vector<P>) w(v[(0)], v[1]); end").empty()) << "A literal index in parentheses is still a literal.";
}
