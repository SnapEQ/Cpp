#include <cmath>
#include <cstdlib>
#include <iostream>
#include <new>
#include <sstream>
#include <stdexcept>
#include <string>
#include "Poly.h"

// ===================== allocation counting =====================
// Replacing the global operator new/delete lets the tests see every new/new[]/delete/delete[]
// your code makes. That's how they catch leaks (AddressSanitizer on macOS can't) and how
// Part B checks that copying a Poly doesn't allocate at all.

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

bool near(double actual, double expected) {
    return std::fabs(actual - expected) < 1e-9;
}

std::string str(const Poly& poly) {
    std::ostringstream out;
    out<<poly;
    return out.str();
}

// Reads through the const operator[], so the checks don't depend on CoeffRef.
double coeff(const Poly& poly, int exponent) {
    return poly[exponent];
}

// p1 = -2.3x^3 + 5x^2 - 4.5
Poly makeP1() {
    Poly p;
    p[3] = -2.3;
    p[2] = 5;
    p[0] = -4.5;
    return p;
}

// p2 = x^4 - 7x^2 + 3x + 2.6
Poly makeP2() {
    Poly p = 2.6;
    p[1] = 3;
    p[2] = -7;
    p[4] = 1;
    return p;
}

// ===================== PART A - 60% (no reference counting needed) =====================

void testDefault() {
    Poly p;
    check("default - degree is 0", p.degree() == 0);
    check("default - coefficient 0 is 0", coeff(p, 0) == 0.0);
    check("default - value is 0", p(5.0) == 0.0);
    check("default - prints 0", str(p) == "0");
}

void testConstant() {
    Poly p = 2.6;
    check("constant - degree is 0", p.degree() == 0);
    check("constant - coefficient 0", coeff(p, 0) == 2.6);
    check("constant - prints 2.6", str(p) == "2.6");

    Poly zero = 0.0;
    check("constant - Poly(0) prints 0", str(zero) == "0");
}

void testWriteCoefficients() {
    Poly p = makeP1();
    check("write - degree is 3", p.degree() == 3);
    check("write - coefficient 3", coeff(p, 3) == -2.3);
    check("write - coefficient 2", coeff(p, 2) == 5.0);
    check("write - coefficient 1 was never set, is 0", coeff(p, 1) == 0.0);
    check("write - coefficient 0", coeff(p, 0) == -4.5);
    check("write - const read past the degree is 0", coeff(p, 100) == 0.0);
}

void testGrow() {
    Poly p = 1;
    p[50] = 2;
    check("grow - degree 50", p.degree() == 50);
    check("grow - new coefficient", coeff(p, 50) == 2.0);
    check("grow - old coefficient kept", coeff(p, 0) == 1.0);
    check("grow - gap is zero-filled", coeff(p, 25) == 0.0);

    p[1000] = 3;
    check("grow - degree 1000", p.degree() == 1000);
    check("grow - everything kept", coeff(p, 0) == 1.0 && coeff(p, 50) == 2.0 && coeff(p, 999) == 0.0);
}

void testZeroingTopLowersDegree() {
    Poly p;
    p[5] = 3;
    p[2] = 1;
    p[5] = 0;
    check("zeroing - degree drops to 2", p.degree() == 2);
    check("zeroing - prints 1x^2", str(p) == "1x^2");

    p[2] = 0;
    check("zeroing - all zero, degree 0", p.degree() == 0);
    check("zeroing - all zero prints 0", str(p) == "0");
}

void testNonConstReadPastDegree() {
    Poly p = 1;
    double value = p[100];
    check("non-const read past degree - value is 0", value == 0.0);
    check("non-const read past degree - degree still 0", p.degree() == 0);
    check("non-const read past degree - in an expression", p[7] + 1.0 == 1.0);
}

void testNegativeExponent() {
    Poly p = makeP1();
    const Poly& constP = p;

    bool threwConst = false;
    try {
        constP[-1];
    } catch (const std::out_of_range&) {
        threwConst = true;
    }
    check("negative exponent - const [] throws out_of_range", threwConst);

    bool threwNonConst = false;
    try {
        p[-1] = 5;
    } catch (const std::out_of_range&) {
        threwNonConst = true;
    }
    check("negative exponent - non-const [] throws out_of_range", threwNonConst);
    check("negative exponent - polynomial unchanged", str(p) == "-2.3x^3+5x^2-4.5");
}

void testCoeffRefOperators() {
    Poly p;
    p[1] += 2;
    p[1] += 3;
    check("CoeffRef += on a missing coefficient", coeff(p, 1) == 5.0);

    p[1] -= 5;
    check("CoeffRef -= down to zero", coeff(p, 1) == 0.0);
    check("CoeffRef -= down to zero lowers degree", p.degree() == 0);

    p[2] = 7;
    p[0] = p[2];
    check("CoeffRef = CoeffRef", coeff(p, 0) == 7.0 && coeff(p, 2) == 7.0);

    Poly q;
    q[1] = p[2] = 4;
    check("CoeffRef chained assignment", coeff(q, 1) == 4.0 && coeff(p, 2) == 4.0);

    double sum = p[0] + p[2];
    check("CoeffRef converts to double", sum == 11.0);
}

void testPrint() {
    check("print - p1", str(makeP1()) == "-2.3x^3+5x^2-4.5");
    check("print - p2", str(makeP2()) == "1x^4-7x^2+3x+2.6");

    Poly p;
    p[1] = -1;
    check("print - -1x", str(p) == "-1x");

    p[0] = -3;
    check("print - -1x-3", str(p) == "-1x-3");

    Poly q;
    q[2] = 0.5;
    q[0] = 1;
    check("print - 0.5x^2+1", str(q) == "0.5x^2+1");
}

void testEvaluate() {
    Poly p1 = makeP1();
    check("evaluate - p1(0)", near(p1(0), -4.5));
    check("evaluate - p1(1)", near(p1(1), -1.8));
    check("evaluate - p1(2)", near(p1(2), -2.9));

    Poly p2 = makeP2();
    check("evaluate - p2(-1)", near(p2(-1), -6.4));
    check("evaluate - p2(3)", near(p2(3), 29.6));
}

void testAdd() {
    Poly p1 = makeP1();
    Poly p2 = makeP2();
    Poly sum = p1 + p2;
    check("add - p1 + p2", str(sum) == "1x^4-2.3x^3-2x^2+3x-1.9");
    check("add - p1 unchanged", str(p1) == "-2.3x^3+5x^2-4.5");
    check("add - p2 unchanged", str(p2) == "1x^4-7x^2+3x+2.6");

    Poly a;
    a[2] = 1;
    a[0] = 1;
    Poly b;
    b[2] = -1;
    Poly cancelled = a + b;
    check("add - top terms cancel, degree drops", cancelled.degree() == 0);
    check("add - top terms cancel, prints 1", str(cancelled) == "1");

    check("add - with a constant", str(p1 + 4.5) == "-2.3x^3+5x^2");
}

void testSubtract() {
    Poly p1 = makeP1();
    Poly p2 = makeP2();
    check("subtract - p1 - p2", str(p1 - p2) == "-1x^4-2.3x^3+12x^2-3x-7.1");
    check("subtract - p2 - p1", str(p2 - p1) == "1x^4+2.3x^3-12x^2+3x+7.1");

    Poly zero = p1 - p1;
    check("subtract - p - p is 0", str(zero) == "0" && zero.degree() == 0);
}

void testMultiply() {
    Poly xPlus1;
    xPlus1[1] = 1;
    xPlus1[0] = 1;
    Poly xMinus1;
    xMinus1[1] = 1;
    xMinus1[0] = -1;

    Poly product = xPlus1 * xMinus1;
    check("multiply - (x+1)(x-1) = x^2-1", str(product) == "1x^2-1");
    check("multiply - degree 2", product.degree() == 2);

    check("multiply - p1 * p2",
        str(makeP1() * makeP2()) == "-2.3x^7+5x^6+16.1x^5-46.4x^4+9.02x^3+44.5x^2-13.5x-11.7");

    check("multiply - by zero polynomial", str(makeP1() * Poly()) == "0");
    check("multiply - by a constant", str(makeP1() * 2.0) == "-4.6x^3+10x^2-9");
}

void testCompound() {
    Poly a = makeP1();
    Poly b = makeP2();

    Poly& result = (a += b);
    check("+= - result", str(a) == "1x^4-2.3x^3-2x^2+3x-1.9");
    check("+= - returns *this", &result == &a);
    check("+= - rhs unchanged", str(b) == "1x^4-7x^2+3x+2.6");

    Poly x;
    x[1] = 1;
    Poly c = 1;
    (c *= x) *= x;
    check("*= - chained", str(c) == "1x^2");
}

void testCompoundSelf() {
    Poly a;
    a[1] = 1;
    a[0] = 1;
    a += a;
    check("a += a doubles", str(a) == "2x+2");

    Poly b;
    b[1] = 1;
    b[0] = 1;
    b *= b;
    check("b *= b squares", str(b) == "1x^2+2x+1");
}

void testEqual() {
    check("== - equal polynomials", makeP1() == makeP1());
    check("!= - equal polynomials", !(makeP1() != makeP1()));
    check("== - different polynomials", !(makeP1() == makeP2()));
    check("!= - different polynomials", makeP1() != makeP2());

    Poly grown;
    grown[10] = 1;
    grown[10] = 0;
    check("== - ignores extra capacity", grown == Poly());

    Poly three;
    three[0] = 3;
    check("== - with a constant", three == 3.0);
}

void testCopyIndependent() {
    Poly a = makeP1();
    Poly b = a;
    check("copy - same contents", str(b) == "-2.3x^3+5x^2-4.5");

    b[1] = 9;
    check("copy - writing the copy doesn't change the original", str(a) == "-2.3x^3+5x^2-4.5");
    check("copy - the copy changed", str(b) == "-2.3x^3+5x^2+9x-4.5");

    a[3] = 0;
    check("copy - writing the original doesn't change the copy", coeff(b, 3) == -2.3);
}

void testAssignIndependent() {
    Poly a = makeP1();
    Poly b = makeP2();
    b = a;
    check("assign - same contents", str(b) == "-2.3x^3+5x^2-4.5");

    b[0] = 1;
    check("assign - writing the target doesn't change the source", coeff(a, 0) == -4.5);

    Poly small = 7;
    Poly big = makeP2();
    big = small;
    check("assign - bigger target, smaller source", str(big) == "7" && big.degree() == 0);

    Poly empty;
    Poly full = makeP2();
    full = empty;
    check("assign - from zero polynomial", str(full) == "0");
}

void testAssignSelfAndChain() {
    Poly a = makeP1();
    Poly& alias = a;
    Poly& result = (a = alias);
    check("self-assign - unchanged", str(a) == "-2.3x^3+5x^2-4.5");
    check("self-assign - returns *this", &result == &a);

    Poly b;
    Poly c;
    c = b = a;
    check("chain - b", str(b) == "-2.3x^3+5x^2-4.5");
    check("chain - c", str(c) == "-2.3x^3+5x^2-4.5");
}

Poly squaredByValue(Poly p) {
    p *= p;
    return p;
}

void testPassByValue() {
    Poly a;
    a[1] = 1;
    a[0] = 1;
    Poly squared = squaredByValue(a);
    check("pass by value - result", str(squared) == "1x^2+2x+1");
    check("pass by value - argument unchanged", str(a) == "1x+1");
}

// ===================== PART B - 100% (reference counting) =====================

void testCopyShares() {
    Poly a = makeP1();
    check("refcount - fresh polynomial has count 1", a.refCount() == 1);

    long before = totalAllocations;
    Poly b = a;
    Poly c(b);
    check("refcount - copy constructor doesn't allocate", totalAllocations == before);
    check("refcount - copies share data", b.sharesWith(a) && c.sharesWith(a));
    check("refcount - count is 3", a.refCount() == 3 && b.refCount() == 3 && c.refCount() == 3);
}

void testAssignShares() {
    Poly a = makeP1();
    Poly b = makeP2();

    long before = totalAllocations;
    b = a;
    check("refcount - assignment doesn't allocate", totalAllocations == before);
    check("refcount - assignment shares data", b.sharesWith(a));
    check("refcount - count is 2", a.refCount() == 2);
}

void testReadDoesNotDetach() {
    Poly a = makeP1();
    Poly b = a;

    double value = b[2];
    double past = b[100];
    double sum = b[2] + b[3];
    bool compared = b[0] == -4.5;
    double evaluated = b(2.0);
    int degree = b.degree();
    std::string printed = str(b);

    check("read - values are right", value == 5.0 && past == 0.0 && near(sum, 2.7) && compared
        && near(evaluated, -2.9) && degree == 3 && printed == "-2.3x^3+5x^2-4.5");
    check("read through non-const [] - still shared", b.sharesWith(a));
    check("read through non-const [] - count still 2", a.refCount() == 2);
}

void testWriteDetaches() {
    Poly a = makeP1();
    Poly b = a;
    Poly c = a;

    c[2] = 7;
    check("write - writer stops sharing", !c.sharesWith(a));
    check("write - writer has count 1", c.refCount() == 1);
    check("write - the others still share", a.sharesWith(b) && a.refCount() == 2);
    check("write - the others are unchanged", coeff(a, 2) == 5.0 && coeff(b, 2) == 5.0);
    check("write - the writer changed", coeff(c, 2) == 7.0);
}

void testWriteWhenNotSharedDoesNotCopy() {
    Poly a = makeP1();
    long before = totalAllocations;
    a[2] = 1;
    a[0] = 1;
    check("write - unshared polynomial is written in place (no allocation)", totalAllocations == before);
}

void testWritePastDegreeDetaches() {
    Poly a = makeP1();
    Poly b = a;
    b[50] = 1;
    check("write past degree - detached", !b.sharesWith(a) && a.refCount() == 1);
    check("write past degree - original unchanged", a.degree() == 3);
    check("write past degree - copy grown", b.degree() == 50 && coeff(b, 3) == -2.3);
}

void testCoeffRefCompoundDetaches() {
    Poly a = makeP1();
    Poly b = a;
    b[2] += 1;
    check("CoeffRef += - detached", !b.sharesWith(a));
    check("CoeffRef += - values", coeff(a, 2) == 5.0 && coeff(b, 2) == 6.0);

    Poly c = a;
    c[0] -= 1;
    check("CoeffRef -= - detached", !c.sharesWith(a));
    check("CoeffRef -= - values", coeff(a, 0) == -4.5 && coeff(c, 0) == -5.5);
}

void testCoeffRefCopyBetweenShared() {
    Poly a = makeP1();
    Poly b = a;
    b[1] = b[2];
    check("b[1] = b[2] on shared - b changed", coeff(b, 1) == 5.0);
    check("b[1] = b[2] on shared - a unchanged", coeff(a, 1) == 0.0);
    check("b[1] = b[2] on shared - detached", !b.sharesWith(a));

    Poly c = a;
    c[0] = a[2];
    check("c[0] = a[2] on shared - values", coeff(c, 0) == 5.0 && coeff(a, 0) == -4.5);
}

void testCompoundOperatorsDetach() {
    Poly a = makeP1();
    Poly b = a;
    b += Poly(1);
    check("+= on shared - original unchanged", str(a) == "-2.3x^3+5x^2-4.5");
    check("+= on shared - target changed", str(b) == "-2.3x^3+5x^2-3.5");
    check("+= on shared - count back to 1", a.refCount() == 1 && b.refCount() == 1);

    Poly c = a;
    c *= Poly(2);
    check("*= on shared - original unchanged", str(a) == "-2.3x^3+5x^2-4.5");
    check("*= on shared - target changed", str(c) == "-4.6x^3+10x^2-9");

    Poly d = a;
    d += d;
    check("d += d on shared - original unchanged", str(a) == "-2.3x^3+5x^2-4.5");
    check("d += d on shared - doubled", str(d) == "-4.6x^3+10x^2-9");
}

void testOperatorsReturnFreshData() {
    Poly a = makeP1();
    Poly b = a;
    Poly sum = a + b;
    check("a + b - result has its own data", sum.refCount() == 1 && !sum.sharesWith(a));
    check("a + b - operands still share", a.refCount() == 2);
}

void testAssignAmongSharing() {
    Poly a = makeP1();
    Poly b = a;

    Poly& alias = a;
    a = alias;
    check("a = a - count unchanged", a.refCount() == 2);

    a = b;
    check("a = b when already sharing - count still 2", a.refCount() == 2 && a.sharesWith(b));

    Poly c = makeP2();
    c = a;
    c = b;
    check("reassigning between sharers - count 3", a.refCount() == 3);
}

void testAssignChainShares() {
    Poly a = makeP1();
    Poly b;
    Poly c;
    c = b = a;
    check("chain - all three share", a.sharesWith(b) && a.sharesWith(c) && a.refCount() == 3);
}

void testDetachThenShareAgain() {
    Poly a = makeP1();
    Poly b = a;
    b[0] = 1;
    check("detach - count 1 each", a.refCount() == 1 && b.refCount() == 1);
    b = a;
    check("share again after detaching", b.sharesWith(a) && a.refCount() == 2);
    check("share again - contents", str(b) == "-2.3x^3+5x^2-4.5");
}

void testLastOwnerReleases() {
    Poly a = makeP1();
    {
        Poly b = a;
        Poly c = b;
        check("scope - count 3 inside", a.refCount() == 3);
    }
    check("scope - count back to 1 after copies die", a.refCount() == 1);

    Poly d = makeP2();
    Poly e = d;
    d = a;
    check("assign - old data still owned by e", e.refCount() == 1 && str(e) == "1x^4-7x^2+3x+2.6");
    e = a;
    check("assign - last owner of old data let go, count 3", a.refCount() == 3);
}

int countInside(Poly p) {
    return p.refCount();
}

void testPassByValueShares() {
    Poly a = makeP1();
    check("pass by value - argument shares data (count 2 inside)", countInside(a) == 2);
    check("pass by value - count back to 1", a.refCount() == 1);

    Poly squared = squaredByValue(a);
    check("pass by value - modified argument detached", str(a) == "-2.3x^3+5x^2-4.5");
}

void testZeroPolyShares() {
    Poly zero;
    Poly copy = zero;
    check("zero polynomial - copies share too", copy.sharesWith(zero) && zero.refCount() == 2);
    copy[3] = 1;
    check("zero polynomial - write detaches", str(zero) == "0" && str(copy) == "1x^3");
}

int main() {

    std::cout<<"===== PART A - 60% (works without reference counting) ====="<<std::endl;
    run("testDefault", testDefault);
    run("testConstant", testConstant);
    run("testWriteCoefficients", testWriteCoefficients);
    run("testGrow", testGrow);
    run("testZeroingTopLowersDegree", testZeroingTopLowersDegree);
    run("testNonConstReadPastDegree", testNonConstReadPastDegree);
    run("testNegativeExponent", testNegativeExponent);
    run("testCoeffRefOperators", testCoeffRefOperators);
    run("testPrint", testPrint);
    run("testEvaluate", testEvaluate);
    run("testAdd", testAdd);
    run("testSubtract", testSubtract);
    run("testMultiply", testMultiply);
    run("testCompound", testCompound);
    run("testCompoundSelf", testCompoundSelf);
    run("testEqual", testEqual);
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
    run("testReadDoesNotDetach", testReadDoesNotDetach);
    run("testWriteDetaches", testWriteDetaches);
    run("testWriteWhenNotSharedDoesNotCopy", testWriteWhenNotSharedDoesNotCopy);
    run("testWritePastDegreeDetaches", testWritePastDegreeDetaches);
    run("testCoeffRefCompoundDetaches", testCoeffRefCompoundDetaches);
    run("testCoeffRefCopyBetweenShared", testCoeffRefCopyBetweenShared);
    run("testCompoundOperatorsDetach", testCompoundOperatorsDetach);
    run("testOperatorsReturnFreshData", testOperatorsReturnFreshData);
    run("testAssignAmongSharing", testAssignAmongSharing);
    run("testAssignChainShares", testAssignChainShares);
    run("testDetachThenShareAgain", testDetachThenShareAgain);
    run("testLastOwnerReleases", testLastOwnerReleases);
    run("testPassByValueShares", testPassByValueShares);
    run("testZeroPolyShares", testZeroPolyShares);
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
