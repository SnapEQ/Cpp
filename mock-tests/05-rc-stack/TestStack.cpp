#include <cstdlib>
#include <iostream>
#include <new>
#include <sstream>
#include <stdexcept>
#include <string>
#include "Stack.h"

// ===================== allocation counting =====================
// Replacing the global operator new/delete lets the tests see every new/new[]/delete/delete[]
// your code makes. That's how they catch leaks (AddressSanitizer on macOS can't) and how
// Part B checks that copying a Stack doesn't allocate at all.

long liveAllocations = 0;
long totalAllocations = 0;

void* operator new(std::size_t size) {
    void* pointer = std::malloc(size == 0 ? 1 : size);
    if (pointer == nullptr) {
        throw std::bad_alloc();
    }
    liveAllocations++;
    totalAllocations++;
    return pointer;
}

void* operator new[](std::size_t size) {
    return operator new(size);
}

void operator delete(void* pointer) noexcept {
    if (pointer != nullptr) {
        liveAllocations--;
        std::free(pointer);
    }
}

void operator delete[](void* pointer) noexcept {
    operator delete(pointer);
}

void operator delete(void* pointer, std::size_t) noexcept {
    operator delete(pointer);
}

void operator delete[](void* pointer, std::size_t) noexcept {
    operator delete(pointer);
}

// ===================== test helpers =====================

int passed = 0;
int failed = 0;
int partPassed = 0;
int partFailed = 0;

void check(const char* name, bool condition) {
    if (condition) {
        std::cout<<"PASS: "<<name<<std::endl;
        passed++;
        partPassed++;
    } else {
        std::cout<<"FAIL: "<<name<<std::endl;
        failed++;
        partFailed++;
    }
}

void fail(const char* testName, const std::string& reason) {
    std::cout<<"FAIL: "<<testName<<" - "<<reason<<std::endl;
    failed++;
    partFailed++;
}

void run(const char* testName, void (*test)()) {
    long liveBefore = liveAllocations;
    try {
        test();
    } catch (const std::exception& e) {
        fail(testName, std::string("unexpected exception: ") + e.what());
        return;
    } catch (...) {
        fail(testName, "unexpected unknown exception");
        return;
    }
    long leaked = liveAllocations - liveBefore;
    if (leaked != 0) {
        fail(testName, "memory leak: " + std::to_string(leaked) + " allocation(s) never freed");
    }
}

std::string str(const Stack& stack) {
    std::ostringstream out;
    out<<stack;
    return out.str();
}

// Reads through the const operator[], so the checks don't depend on ElemRef.
int at(const Stack& stack, int index) {
    return stack[index];
}

// Pushes 1, 2, ..., n (n ends up on top).
Stack makeStack(int n) {
    Stack stack;
    for (int i = 1; i <= n; i++) {
        stack.push(i);
    }
    return stack;
}

// ===================== PART A - 60% (no reference counting needed) =====================

void testEmpty() {
    Stack stack;
    check("empty - isEmpty", stack.isEmpty());
    check("empty - size is 0", stack.size() == 0);
    check("empty - prints []", str(stack) == "[]");

    bool threwPop = false;
    try {
        stack.pop();
    } catch (const std::underflow_error&) {
        threwPop = true;
    }
    check("empty - pop throws underflow_error", threwPop);

    bool threwTop = false;
    try {
        stack.top();
    } catch (const std::underflow_error&) {
        threwTop = true;
    }
    check("empty - top throws underflow_error", threwTop);
}

void testPushPop() {
    Stack stack;
    stack.push(1);
    stack.push(2);
    stack.push(3);
    check("push - size 3", stack.size() == 3 && !stack.isEmpty());
    check("push - top is the last pushed", stack.top() == 3);
    check("push - top doesn't remove", stack.size() == 3);
    check("push - prints bottom to top", str(stack) == "[1, 2, 3]");

    check("pop - 3", stack.pop() == 3);
    check("pop - 2", stack.pop() == 2);
    stack.push(7);
    check("pop - push after pop", stack.top() == 7 && stack.size() == 2);
    check("pop - 7", stack.pop() == 7);
    check("pop - 1", stack.pop() == 1);
    check("pop - empty again", stack.isEmpty() && str(stack) == "[]");
}

void testGrowth() {
    long before = totalAllocations;
    Stack stack;
    for (int i = 0; i < 1000; i++) {
        stack.push(i);
    }
    long allocations = totalAllocations - before;

    check("growth - size 1000", stack.size() == 1000);
    check("growth - bottom kept", at(stack, 0) == 0);
    check("growth - middle kept", at(stack, 500) == 500);
    check("growth - top", stack.top() == 999);
    check("growth - array grows by doubling (fewer than 40 allocations for 1000 pushes)", allocations < 40);
}

void testIndexRead() {
    Stack stack = makeStack(3);
    check("[] const - bottom is index 0", at(stack, 0) == 1);
    check("[] const - top is index size-1", at(stack, 2) == 3);

    int value = stack[1];
    check("[] non-const - read", value == 2);
    check("[] non-const - in an expression", stack[0] + stack[2] == 4);
}

void testIndexOutOfRange() {
    Stack stack = makeStack(3);
    const Stack& constStack = stack;

    bool threwConstPast = false;
    try {
        constStack[3];
    } catch (const std::out_of_range&) {
        threwConstPast = true;
    }
    check("[] const - index == size throws out_of_range", threwConstPast);

    bool threwConstNegative = false;
    try {
        constStack[-1];
    } catch (const std::out_of_range&) {
        threwConstNegative = true;
    }
    check("[] const - negative index throws out_of_range", threwConstNegative);

    bool threwWrite = false;
    try {
        stack[3] = 4;
    } catch (const std::out_of_range&) {
        threwWrite = true;
    }
    check("[] non-const - writing past the top throws out_of_range", threwWrite);
    check("[] non-const - stack unchanged after the throw", str(stack) == "[1, 2, 3]");

    Stack empty;
    bool threwEmpty = false;
    try {
        empty[0] = 1;
    } catch (const std::out_of_range&) {
        threwEmpty = true;
    }
    check("[] non-const - any index on an empty stack throws", threwEmpty);
}

void testIndexWrite() {
    Stack stack = makeStack(3);
    stack[1] = 20;
    check("ElemRef = int", str(stack) == "[1, 20, 3]");

    stack[0] += 5;
    stack[2] -= 1;
    check("ElemRef += and -=", str(stack) == "[6, 20, 2]");

    stack[0] = stack[2];
    check("ElemRef = ElemRef", str(stack) == "[2, 20, 2]");

    Stack other = makeStack(2);
    other[0] = stack[1] = 9;
    check("ElemRef chained assignment", str(stack) == "[2, 9, 2]" && str(other) == "[9, 2]");

    int returned = ++stack[0];
    check("prefix ++ increments and returns the new value", returned == 3 && at(stack, 0) == 3);

    int old = stack[2]++;
    check("postfix ++ increments and returns the old value", old == 2 && at(stack, 2) == 3);

    ++ ++stack[1];
    check("prefix ++ returns the reference (++ ++s[1])", at(stack, 1) == 11);
}

void testClear() {
    Stack stack = makeStack(5);
    stack.clear();
    check("clear - empty", stack.isEmpty() && stack.size() == 0 && str(stack) == "[]");
    stack.push(4);
    check("clear - push after clear", str(stack) == "[4]");

    Stack empty;
    empty.clear();
    check("clear - on an empty stack", empty.isEmpty());
}

void testPlus() {
    Stack a = makeStack(3);
    Stack b;
    b.push(10);
    b.push(20);

    Stack result = a + b;
    check("+ - b goes on top of a", str(result) == "[1, 2, 3, 10, 20]");
    check("+ - top of the result is b's top", result.top() == 20);
    check("+ - a unchanged", str(a) == "[1, 2, 3]");
    check("+ - b unchanged", str(b) == "[10, 20]");

    Stack empty;
    check("+ - empty on the right", str(a + empty) == "[1, 2, 3]");
    check("+ - empty on the left", str(empty + a) == "[1, 2, 3]");
}

void testPlusAssign() {
    Stack a = makeStack(2);
    Stack b = makeStack(3);
    Stack& result = (a += b);
    check("+= - result", str(a) == "[1, 2, 1, 2, 3]");
    check("+= - returns *this", &result == &a);
    check("+= - rhs unchanged", str(b) == "[1, 2, 3]");

    Stack c = makeStack(1);
    (c += b) += b;
    check("+= - chained", str(c) == "[1, 1, 2, 3, 1, 2, 3]");
}

void testPlusAssignSelf() {
    Stack a = makeStack(3);
    a += a;
    check("s += s doubles", str(a) == "[1, 2, 3, 1, 2, 3]");

    // 4 elements, so a stack that doubles from 1 is exactly full - += has to grow while reading itself
    Stack b = makeStack(4);
    b += b;
    check("s += s on a full array", str(b) == "[1, 2, 3, 4, 1, 2, 3, 4]");
}

void testEqual() {
    check("== - equal stacks", makeStack(3) == makeStack(3));
    check("!= - equal stacks", !(makeStack(3) != makeStack(3)));
    check("== - different sizes", !(makeStack(3) == makeStack(4)));
    check("!= - different sizes", makeStack(3) != makeStack(4));

    Stack a = makeStack(3);
    Stack b = makeStack(3);
    b[1] = 7;
    check("== - same size, one element different", a != b && !(a == b));

    Stack popped = makeStack(10);
    for (int i = 0; i < 7; i++) {
        popped.pop();
    }
    check("== - ignores capacity (10 pushed, 7 popped vs 3 pushed)", popped == makeStack(3));
    check("== - empty stacks", Stack() == Stack());
}

void testRead() {
    Stack stack = makeStack(5);
    std::istringstream in("3 10 20 30");
    in>>stack;
    check(">> - replaces the old contents", str(stack) == "[10, 20, 30]");
    check(">> - last number is the top", stack.top() == 30);

    std::istringstream twice("2 1 2 1 5");
    Stack first;
    Stack second;
    twice>>first>>second;
    check(">> - chained reads", str(first) == "[1, 2]" && str(second) == "[5]");

    std::istringstream zero("0");
    Stack emptied = makeStack(2);
    zero>>emptied;
    check(">> - count 0 gives an empty stack", emptied.isEmpty());
}

void testReadError() {
    Stack stack = makeStack(2);

    std::istringstream missing("3 7 8");
    bool threwMissing = false;
    try {
        missing>>stack;
    } catch (const std::runtime_error&) {
        threwMissing = true;
    }
    check(">> - too few numbers throws runtime_error", threwMissing);
    check(">> - stack unchanged after a failed read", str(stack) == "[1, 2]");

    std::istringstream garbage("abc");
    bool threwGarbage = false;
    try {
        garbage>>stack;
    } catch (const std::runtime_error&) {
        threwGarbage = true;
    }
    check(">> - not a number throws runtime_error", threwGarbage);

    std::istringstream negative("-1");
    bool threwNegative = false;
    try {
        negative>>stack;
    } catch (const std::runtime_error&) {
        threwNegative = true;
    }
    check(">> - negative count throws runtime_error", threwNegative);
    check(">> - still unchanged", str(stack) == "[1, 2]");
}

void testCopyIndependent() {
    Stack a = makeStack(3);
    Stack b = a;
    check("copy - same contents", str(b) == "[1, 2, 3]");

    b.push(4);
    b[0] = 100;
    check("copy - changing the copy doesn't change the original", str(a) == "[1, 2, 3]");
    check("copy - the copy changed", str(b) == "[100, 2, 3, 4]");

    a.pop();
    check("copy - popping the original doesn't change the copy", str(b) == "[100, 2, 3, 4]");
}

void testAssignIndependent() {
    Stack a = makeStack(3);
    Stack b = makeStack(10);
    b = a;
    check("assign - smaller source", str(b) == "[1, 2, 3]");
    b.push(4);
    check("assign - pushing the target doesn't change the source", str(a) == "[1, 2, 3]");

    Stack small = makeStack(1);
    small = makeStack(6);
    check("assign - bigger source", str(small) == "[1, 2, 3, 4, 5, 6]");

    Stack full = makeStack(4);
    full = Stack();
    check("assign - from empty", full.isEmpty() && str(full) == "[]");
}

void testAssignSelfAndChain() {
    Stack a = makeStack(3);
    Stack& alias = a;
    Stack& result = (a = alias);
    check("self-assign - unchanged", str(a) == "[1, 2, 3]");
    check("self-assign - returns *this", &result == &a);

    Stack b;
    Stack c;
    c = b = a;
    check("chain - b and c", str(b) == "[1, 2, 3]" && str(c) == "[1, 2, 3]");
}

int popAll(Stack stack) {
    int sum = 0;
    while (!stack.isEmpty()) {
        sum += stack.pop();
    }
    return sum;
}

void testPassByValue() {
    Stack a = makeStack(4);
    check("pass by value - result", popAll(a) == 10);
    check("pass by value - argument unchanged", str(a) == "[1, 2, 3, 4]");
}

// ===================== PART B - 100% (reference counting) =====================

void testCopyShares() {
    Stack a = makeStack(3);
    check("refcount - fresh stack has count 1", a.refCount() == 1);

    long before = totalAllocations;
    Stack b = a;
    Stack c(b);
    check("refcount - copy constructor doesn't allocate", totalAllocations == before);
    check("refcount - copies share data", b.sharesWith(a) && c.sharesWith(a));
    check("refcount - count is 3", a.refCount() == 3 && c.refCount() == 3);
}

void testAssignShares() {
    Stack a = makeStack(3);
    Stack b = makeStack(5);

    long before = totalAllocations;
    b = a;
    check("refcount - assignment doesn't allocate", totalAllocations == before);
    check("refcount - assignment shares data", b.sharesWith(a) && a.refCount() == 2);
}

void testReadsDoNotDetach() {
    Stack a = makeStack(3);
    Stack b = a;

    int top = b.top();
    int first = b[0];
    int sum = b[1] + b[2];
    bool same = b == a;
    int size = b.size();
    std::string printed = str(b);

    check("reads - values are right", top == 3 && first == 1 && sum == 5 && same && size == 3
        && printed == "[1, 2, 3]");
    check("reads - still shared", b.sharesWith(a) && a.refCount() == 2);
}

void testPushDetaches() {
    Stack a = makeStack(3);
    Stack b = a;
    Stack c = a;

    c.push(4);
    check("push - pusher stops sharing", !c.sharesWith(a) && c.refCount() == 1);
    check("push - the others still share", a.sharesWith(b) && a.refCount() == 2);
    check("push - the others are unchanged", str(a) == "[1, 2, 3]" && str(b) == "[1, 2, 3]");
    check("push - the pusher changed", str(c) == "[1, 2, 3, 4]");
}

void testPopDetaches() {
    Stack a = makeStack(3);
    Stack b = a;

    check("pop - returns the top", b.pop() == 3);
    check("pop - popper stops sharing", !b.sharesWith(a) && a.refCount() == 1 && b.refCount() == 1);
    check("pop - the other is unchanged", str(a) == "[1, 2, 3]" && a.top() == 3);
    check("pop - the popper changed", str(b) == "[1, 2]");
}

void testUnsharedWritesDoNotCopy() {
    Stack a = makeStack(3);
    a.pop();

    long before = totalAllocations;
    a.push(9);
    a[0] = 5;
    a.pop();
    check("unshared - push/pop/[] with spare room don't allocate", totalAllocations == before);
}

void testElemRefDetaches() {
    Stack a = makeStack(3);

    Stack b = a;
    b[0] = 7;
    check("ElemRef = - detached", !b.sharesWith(a) && str(a) == "[1, 2, 3]" && str(b) == "[7, 2, 3]");

    Stack c = a;
    c[1] += 10;
    check("ElemRef += - detached", !c.sharesWith(a) && str(a) == "[1, 2, 3]" && str(c) == "[1, 12, 3]");

    Stack d = a;
    ++d[2];
    check("prefix ++ - detached", !d.sharesWith(a) && str(a) == "[1, 2, 3]" && str(d) == "[1, 2, 4]");

    Stack e = a;
    int old = e[0]++;
    check("postfix ++ - detached", old == 1 && str(a) == "[1, 2, 3]" && str(e) == "[2, 2, 3]");
}

void testElemRefCopyBetweenShared() {
    Stack a = makeStack(3);
    Stack b = a;
    b[0] = b[2];
    check("b[0] = b[2] on shared - values", str(b) == "[3, 2, 3]" && str(a) == "[1, 2, 3]");

    Stack c = a;
    c[1] = a[0];
    check("c[1] = a[0] on shared - values", str(c) == "[1, 1, 3]" && str(a) == "[1, 2, 3]");
}

void testClearShared() {
    Stack a = makeStack(3);
    Stack b = a;
    b.clear();
    check("clear on shared - the other is unchanged", str(a) == "[1, 2, 3]");
    check("clear on shared - cleared stack is empty", b.isEmpty());
    check("clear on shared - counts", a.refCount() == 1 && b.refCount() == 1);

    b.push(8);
    check("clear on shared - push afterwards", str(b) == "[8]" && str(a) == "[1, 2, 3]");
}

void testPlusAssignShared() {
    Stack a = makeStack(3);
    Stack b = a;
    b += b;
    check("b += b on shared - the other is unchanged", str(a) == "[1, 2, 3]");
    check("b += b on shared - doubled", str(b) == "[1, 2, 3, 1, 2, 3]");

    Stack c = a;
    c += a;
    check("c += a on shared - values", str(c) == "[1, 2, 3, 1, 2, 3]" && str(a) == "[1, 2, 3]");
    check("c += a on shared - count back to 1", a.refCount() == 1);
}

void testOperatorsReturnFreshData() {
    Stack a = makeStack(3);
    Stack b = a;
    Stack sum = a + b;
    check("a + b - result has its own data", sum.refCount() == 1 && !sum.sharesWith(a));
    check("a + b - operands still share", a.refCount() == 2);
}

void testAssignAmongSharing() {
    Stack a = makeStack(3);
    Stack b = a;

    Stack& alias = a;
    a = alias;
    check("a = a - count unchanged", a.refCount() == 2);

    a = b;
    check("a = b when already sharing - count still 2", a.refCount() == 2 && a.sharesWith(b));

    Stack c = makeStack(5);
    c = a;
    c = b;
    check("reassigning between sharers - count 3", a.refCount() == 3);
}

void testReadIntoShared() {
    Stack a = makeStack(3);
    Stack b = a;

    std::istringstream in("2 8 9");
    in>>b;
    check(">> into shared - the other is unchanged", str(a) == "[1, 2, 3]");
    check(">> into shared - target read", str(b) == "[8, 9]");
    check(">> into shared - counts", a.refCount() == 1);

    Stack c = a;
    std::istringstream bad("5 1 2");
    try {
        bad>>c;
    } catch (const std::runtime_error&) {
    }
    check(">> failed into shared - still unchanged and still shared",
        str(c) == "[1, 2, 3]" && c.sharesWith(a) && a.refCount() == 2);
}

void testLastOwnerReleases() {
    Stack a = makeStack(3);
    {
        Stack b = a;
        Stack c = b;
        check("scope - count 3 inside", a.refCount() == 3);
    }
    check("scope - count back to 1 after copies die", a.refCount() == 1);

    Stack d = makeStack(5);
    Stack e = d;
    d = a;
    check("assign - old data still owned by e", e.refCount() == 1 && str(e) == "[1, 2, 3, 4, 5]");
    e = a;
    check("assign - last owner of old data let go, count 3", a.refCount() == 3);
}

int countInside(Stack stack) {
    return stack.refCount();
}

void testPassByValueShares() {
    Stack a = makeStack(4);
    check("pass by value - argument shares data (count 2 inside)", countInside(a) == 2);
    check("pass by value - count back to 1", a.refCount() == 1);
    check("pass by value - popping the argument doesn't touch the original",
        popAll(a) == 10 && str(a) == "[1, 2, 3, 4]");
}

void testEmptyShares() {
    Stack empty;
    Stack copy = empty;
    check("empty stack - copies share too", copy.sharesWith(empty) && empty.refCount() == 2);
    copy.push(1);
    check("empty stack - push detaches", empty.isEmpty() && str(copy) == "[1]");
}

int main() {

    std::cout<<"===== PART A - 60% (works without reference counting) ====="<<std::endl;
    run("testEmpty", testEmpty);
    run("testPushPop", testPushPop);
    run("testGrowth", testGrowth);
    run("testIndexRead", testIndexRead);
    run("testIndexOutOfRange", testIndexOutOfRange);
    run("testIndexWrite", testIndexWrite);
    run("testClear", testClear);
    run("testPlus", testPlus);
    run("testPlusAssign", testPlusAssign);
    run("testPlusAssignSelf", testPlusAssignSelf);
    run("testEqual", testEqual);
    run("testRead", testRead);
    run("testReadError", testReadError);
    run("testCopyIndependent", testCopyIndependent);
    run("testAssignIndependent", testAssignIndependent);
    run("testAssignSelfAndChain", testAssignSelfAndChain);
    run("testPassByValue", testPassByValue);
    int partAFailed = partFailed;
    int partAPassed = partPassed;
    partFailed = 0;
    partPassed = 0;

    std::cout<<std::endl<<"===== PART B - 100% (reference counting) ====="<<std::endl;
    run("testCopyShares", testCopyShares);
    run("testAssignShares", testAssignShares);
    run("testReadsDoNotDetach", testReadsDoNotDetach);
    run("testPushDetaches", testPushDetaches);
    run("testPopDetaches", testPopDetaches);
    run("testUnsharedWritesDoNotCopy", testUnsharedWritesDoNotCopy);
    run("testElemRefDetaches", testElemRefDetaches);
    run("testElemRefCopyBetweenShared", testElemRefCopyBetweenShared);
    run("testClearShared", testClearShared);
    run("testPlusAssignShared", testPlusAssignShared);
    run("testOperatorsReturnFreshData", testOperatorsReturnFreshData);
    run("testAssignAmongSharing", testAssignAmongSharing);
    run("testReadIntoShared", testReadIntoShared);
    run("testLastOwnerReleases", testLastOwnerReleases);
    run("testPassByValueShares", testPassByValueShares);
    run("testEmptyShares", testEmptyShares);
    int partBFailed = partFailed;
    int partBPassed = partPassed;

    std::cout<<std::endl;
    std::cout<<"Part A (60%):  "<<partAPassed<<" passed, "<<partAFailed<<" failed"<<std::endl;
    std::cout<<"Part B (100%): "<<partBPassed<<" passed, "<<partBFailed<<" failed"<<std::endl;

    if (failed == 0) {
        std::cout<<"All tests passed - mock test PASSED (100%)"<<std::endl;
    } else if (partAFailed == 0) {
        std::cout<<"Part A passed - mock test PASSED (60%)"<<std::endl;
    } else {
        std::cout<<"Mock test FAILED"<<std::endl;
    }

    return failed != 0;
}
