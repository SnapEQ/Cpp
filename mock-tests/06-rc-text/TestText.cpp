#include <cstdlib>
#include <cstring>
#include <iostream>
#include <new>
#include <sstream>
#include <stdexcept>
#include <string>
#include "Text.h"

// ===================== allocation counting =====================
// Replacing the global operator new/delete lets the tests see every new/new[]/delete/delete[]
// your code makes. That's how they catch leaks (AddressSanitizer on macOS can't) and how
// Part B checks that copying a Text doesn't allocate at all.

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

// What operator<< prints.
std::string str(const Text& text) {
    std::ostringstream out;
    out<<text;
    return out.str();
}

// Reads through the const operator[], so the checks don't depend on CharRef.
char at(const Text& text, int index) {
    return text[index];
}

// "aaa...": n copies of letter.
Text makeText(int n, char letter = 'a') {
    Text text;
    for (int i = 0; i < n; i++) {
        text += letter;
    }
    return text;
}

// ===================== PART A - 60% (no reference counting needed) =====================

void testEmpty() {
    Text text;
    check("empty - length is 0", text.length() == 0);
    check("empty - c_str is \"\" (not nullptr)", text.c_str() != nullptr && std::strcmp(text.c_str(), "") == 0);
    check("empty - prints nothing", str(text) == "");

    Text fromEmptyLiteral = "";
    check("empty - from \"\"", fromEmptyLiteral.length() == 0 && str(fromEmptyLiteral) == "");
}

void testFromCString() {
    Text text = "hello";
    check("from const char* - length", text.length() == 5);
    check("from const char* - c_str", std::strcmp(text.c_str(), "hello") == 0);
    check("from const char* - prints", str(text) == "hello");

    char buffer[] = "abc";
    Text copied = buffer;
    buffer[0] = 'X';
    check("from const char* - copies the characters (not the pointer)", str(copied) == "abc");

    const Text constText = "const";
    check("length and c_str work on a const Text", constText.length() == 5
        && std::strcmp(constText.c_str(), "const") == 0);
}

void testIndexRead() {
    Text text = "hello";
    check("[] const - first", at(text, 0) == 'h');
    check("[] const - last", at(text, 4) == 'o');

    char c = text[1];
    check("[] non-const - read", c == 'e');
    check("[] non-const - compare with a char", text[2] == 'l' && text[4] != 'l');
}

void testIndexOutOfRange() {
    Text text = "hello";
    const Text& constText = text;

    bool threwConstPast = false;
    try {
        constText[5];
    } catch (const std::out_of_range&) {
        threwConstPast = true;
    }
    check("[] const - index == length throws out_of_range (the '\\0' is not an element)", threwConstPast);

    bool threwConstNegative = false;
    try {
        constText[-1];
    } catch (const std::out_of_range&) {
        threwConstNegative = true;
    }
    check("[] const - negative index throws out_of_range", threwConstNegative);

    bool threwWrite = false;
    try {
        text[5] = '!';
    } catch (const std::out_of_range&) {
        threwWrite = true;
    }
    check("[] non-const - writing past the end throws out_of_range", threwWrite);
    check("[] non-const - text unchanged after the throw", str(text) == "hello" && text.length() == 5);

    Text empty;
    bool threwEmpty = false;
    try {
        empty[0] = 'a';
    } catch (const std::out_of_range&) {
        threwEmpty = true;
    }
    check("[] non-const - any index on an empty text throws", threwEmpty);
}

void testIndexWrite() {
    Text text = "hello";
    text[0] = 'j';
    check("CharRef = char", str(text) == "jello");

    text[1] = text[4];
    check("CharRef = CharRef", str(text) == "jollo");

    Text other = "abc";
    other[2] = text[0] = 'h';
    check("CharRef chained assignment", str(text) == "hollo" && str(other) == "abh");
    check("c_str sees the write", std::strcmp(text.c_str(), "hollo") == 0);
}

void testAppendChar() {
    Text text = "ab";
    Text& result = (text += 'c');
    check("+= char - appends", str(text) == "abc" && text.length() == 3);
    check("+= char - returns *this", &result == &text);
    check("+= char - c_str still ends with '\\0'", std::strcmp(text.c_str(), "abc") == 0);

    (text += 'd') += 'e';
    check("+= char - chained", str(text) == "abcde");

    Text empty;
    empty += 'x';
    check("+= char - on an empty text", str(empty) == "x");
}

void testGrowth() {
    long before = totalAllocations;
    Text text;
    for (int i = 0; i < 1000; i++) {
        text += static_cast<char>('a' + i % 26);
    }
    long allocations = totalAllocations - before;

    check("growth - length 1000", text.length() == 1000);
    check("growth - first kept", at(text, 0) == 'a');
    check("growth - middle kept", at(text, 500) == static_cast<char>('a' + 500 % 26));
    check("growth - last", at(text, 999) == static_cast<char>('a' + 999 % 26));
    check("growth - c_str is terminated", std::strlen(text.c_str()) == 1000);
    check("growth - array grows by doubling (fewer than 40 allocations for 1000 appends)", allocations < 40);
}

void testAppendText() {
    Text a = "foo";
    Text b = "bar";
    Text& result = (a += b);
    check("+= Text - appends", str(a) == "foobar" && a.length() == 6);
    check("+= Text - returns *this", &result == &a);
    check("+= Text - rhs unchanged", str(b) == "bar");

    a += "baz";
    check("+= literal", str(a) == "foobarbaz");

    Text c = "x";
    (c += b) += "!";
    check("+= chained", str(c) == "xbar!");

    Text d = "same";
    d += Text();
    d += "";
    check("+= empty changes nothing", str(d) == "same" && d.length() == 4);
}

void testAppendSelf() {
    Text a = "abc";
    a += a;
    check("t += t doubles", str(a) == "abcabc" && a.length() == 6);

    // Different lengths, so for some of them the array is exactly full before += has to grow.
    bool allOk = true;
    for (int n = 1; n <= 17; n++) {
        Text text = makeText(n, 'q');
        text += text;
        if (str(text) != std::string(2 * n, 'q') || text.length() != 2 * n) {
            allOk = false;
        }
    }
    check("t += t for lengths 1..17", allOk);

    Text b = "xyz";
    b += b.c_str();
    check("t += t.c_str()", str(b) == "xyzxyz");
}

void testPlus() {
    Text a = "foo";
    Text b = "bar";
    check("Text + Text", str(a + b) == "foobar");
    check("+ - operands unchanged", str(a) == "foo" && str(b) == "bar");
    check("Text + literal", str(a + "!") == "foo!");
    check("literal + Text (free function)", str("<" + a) == "<foo");
    check("literal + Text + literal", str("[" + a + "]") == "[foo]");

    Text empty;
    check("+ - empty on the right", str(a + empty) == "foo");
    check("+ - empty on the left", str(empty + a) == "foo");
    check("+ - both empty", (empty + empty).length() == 0);
    check("+ - result length", (a + b + a).length() == 9);
}

void testCompare() {
    Text a = "apple";
    Text b = "apple";
    Text c = "apples";
    Text d = "banana";

    check("== - equal texts", a == b && !(a != b));
    check("== - prefix is not equal", !(a == c) && a != c);
    check("== - with a literal on the right", a == "apple" && a != "apples");
    check("== - with a literal on the left", "apple" == a && "pear" != a);
    check("== - empty texts", Text() == Text() && Text() == "");

    check("< - alphabetical", a < d && !(d < a));
    check("< - prefix comes first", a < c && !(c < a));
    check("< - not less than itself", !(a < b) && !(b < a));
    check("< - empty is less than anything else", Text() < a && !(a < Text()));
    check("< - with a literal on the right", a < "b");
    check("< - with a literal on the left (free function)", "a" < a && !("b" < a));
    check("< - compares character codes ('Z' < 'a')", Text("Zebra") < Text("apple"));
}

void testSubstr() {
    const Text text = "hello world";
    check("substr - middle", str(text.substr(6, 5)) == "world");
    check("substr - from the start", str(text.substr(0, 5)) == "hello");
    check("substr - length 0", text.substr(3, 0).length() == 0);
    check("substr - length past the end is cut", str(text.substr(6, 100)) == "world");
    check("substr - pos == length gives empty", text.substr(11, 3).length() == 0);
    check("substr - original unchanged", str(text) == "hello world");

    bool threwPast = false;
    try {
        text.substr(12, 1);
    } catch (const std::out_of_range&) {
        threwPast = true;
    }
    check("substr - pos > length throws out_of_range", threwPast);

    bool threwNegativePos = false;
    try {
        text.substr(-1, 2);
    } catch (const std::out_of_range&) {
        threwNegativePos = true;
    }
    check("substr - negative pos throws out_of_range", threwNegativePos);

    bool threwNegativeLength = false;
    try {
        text.substr(0, -1);
    } catch (const std::out_of_range&) {
        threwNegativeLength = true;
    }
    check("substr - negative length throws out_of_range", threwNegativeLength);
}

void testToUpper() {
    Text text = "Hello, World 42! xyz";
    text.toUpper();
    check("toUpper - letters only", str(text) == "HELLO, WORLD 42! XYZ");

    Text empty;
    empty.toUpper();
    check("toUpper - empty text", empty.length() == 0);
}

void testCopyIndependent() {
    Text a = "abc";
    Text b = a;
    check("copy - same contents", str(b) == "abc");

    b += 'd';
    b[0] = 'X';
    check("copy - changing the copy doesn't change the original", str(a) == "abc");
    check("copy - the copy changed", str(b) == "Xbcd");

    a.toUpper();
    check("copy - changing the original doesn't change the copy", str(b) == "Xbcd" && str(a) == "ABC");
}

void testAssignIndependent() {
    Text a = "abc";
    Text b = "a much longer text";
    b = a;
    check("assign - shorter source", str(b) == "abc" && b.length() == 3);
    b += 'd';
    check("assign - changing the target doesn't change the source", str(a) == "abc");

    Text small = "x";
    small = Text("a much longer text");
    check("assign - longer source", str(small) == "a much longer text");

    Text full = "abc";
    full = Text();
    check("assign - from empty", full.length() == 0 && str(full) == "");

    Text fromLiteral = "abc";
    fromLiteral = "xyz123";
    check("assign - from a literal", str(fromLiteral) == "xyz123");
}

void testAssignSelfAndChain() {
    Text a = "abc";
    Text& alias = a;
    Text& result = (a = alias);
    check("self-assign - unchanged", str(a) == "abc");
    check("self-assign - returns *this", &result == &a);

    Text b;
    Text c;
    c = b = a;
    check("chain - b and c", str(b) == "abc" && str(c) == "abc");
}

std::string shout(Text text) {
    text.toUpper();
    text += '!';
    return str(text);
}

void testPassByValue() {
    Text a = "hey";
    check("pass by value - result", shout(a) == "HEY!");
    check("pass by value - argument unchanged", str(a) == "hey");
}

// ===================== PART B - 100% (reference counting) =====================

void testCopyShares() {
    Text a = "abc";
    check("refcount - fresh text has count 1", a.refCount() == 1);

    long before = totalAllocations;
    Text b = a;
    Text c(b);
    check("refcount - copy constructor doesn't allocate", totalAllocations == before);
    check("refcount - copies share data", b.sharesWith(a) && c.sharesWith(a));
    check("refcount - count is 3", a.refCount() == 3 && c.refCount() == 3);
    check("refcount - c_str is the same pointer", a.c_str() == c.c_str());
}

void testAssignShares() {
    Text a = "abc";
    Text b = "something else";

    long before = totalAllocations;
    b = a;
    check("refcount - assignment doesn't allocate", totalAllocations == before);
    check("refcount - assignment shares data", b.sharesWith(a) && a.refCount() == 2);

    Text c = "abc";
    c = "from a literal";
    check("refcount - assigning a literal leaves count 1 (the temporary is gone)", c.refCount() == 1);
}

void testReadsDoNotDetach() {
    Text a = "hello";
    Text b = a;

    int length = b.length();
    const char* raw = b.c_str();
    char first = b[0];
    char second = b[1];
    bool same = b == a;
    bool less = b < "z";
    Text part = b.substr(1, 3);
    std::string printed = str(b);

    check("reads - values are right", length == 5 && std::strcmp(raw, "hello") == 0 && first == 'h'
        && second == 'e' && same && less && str(part) == "ell" && printed == "hello");
    check("reads - still shared", b.sharesWith(a) && a.refCount() == 2);
}

void testIndexWriteDetaches() {
    Text a = "abc";
    Text b = a;
    Text c = a;

    b[0] = 'X';
    check("CharRef = - writer stops sharing", !b.sharesWith(a) && b.refCount() == 1);
    check("CharRef = - the others still share", a.sharesWith(c) && a.refCount() == 2);
    check("CharRef = - values", str(a) == "abc" && str(c) == "abc" && str(b) == "Xbc");
}

void testCharRefBetweenShared() {
    Text a = "abc";
    Text b = a;
    b[0] = b[2];
    check("b[0] = b[2] on shared - values", str(b) == "cbc" && str(a) == "abc");

    Text c = a;
    c[1] = a[0];
    check("c[1] = a[0] on shared - values", str(c) == "aac" && str(a) == "abc");
    check("c[1] = a[0] on shared - a didn't detach", a.refCount() == 1 && !a.sharesWith(c));
}

void testAppendCharDetaches() {
    Text a = "abc";
    Text b = a;
    b += 'd';
    check("+= char on shared - the other is unchanged", str(a) == "abc" && a.length() == 3);
    check("+= char on shared - appended", str(b) == "abcd");
    check("+= char on shared - counts", a.refCount() == 1 && b.refCount() == 1);
}

void testAppendTextDetaches() {
    Text a = "abc";
    Text b = a;
    b += b;
    check("b += b on shared - the other is unchanged", str(a) == "abc");
    check("b += b on shared - doubled", str(b) == "abcabc");

    Text c = a;
    c += a;
    check("c += a on shared - values", str(c) == "abcabc" && str(a) == "abc");
    check("c += a on shared - count back to 1", a.refCount() == 1);

    Text d = a;
    d += "!";
    check("d += literal on shared", str(d) == "abc!" && str(a) == "abc");
}

void testToUpperDetaches() {
    Text a = "abc";
    Text b = a;
    b.toUpper();
    check("toUpper on shared - the other is unchanged", str(a) == "abc");
    check("toUpper on shared - changed", str(b) == "ABC");
    check("toUpper on shared - counts", a.refCount() == 1 && b.refCount() == 1);
}

void testUnsharedWritesDoNotCopy() {
    Text a = makeText(40, 'k');

    long before = totalAllocations;
    a[0] = 'x';
    a[1] = a[0];
    a.toUpper();
    check("unshared - CharRef and toUpper don't allocate", totalAllocations == before);

    before = totalAllocations;
    for (int i = 0; i < 100; i++) {
        a += 'z';
    }
    check("unshared - 100 appends allocate only to grow (fewer than 5)", totalAllocations - before < 5);
}

void testCStrOfTheOtherSurvivesWrites() {
    Text a = "original";
    const char* raw = a.c_str();
    Text b = a;
    b[0] = 'X';
    b += " and more";
    b.toUpper();
    check("c_str of the other owner still points at unchanged data", std::strcmp(raw, "original") == 0
        && raw == a.c_str());
}

void testOperatorsReturnFreshData() {
    Text a = "abc";
    Text b = a;
    Text sum = a + b;
    check("a + b - result has its own data", sum.refCount() == 1 && !sum.sharesWith(a));
    check("a + b - operands still share", a.refCount() == 2);

    Text part = a.substr(0, 2);
    check("substr - result has its own data", part.refCount() == 1 && !part.sharesWith(a));
}

void testAssignAmongSharing() {
    Text a = "abc";
    Text b = a;

    Text& alias = a;
    a = alias;
    check("a = a - count unchanged", a.refCount() == 2);

    a = b;
    check("a = b when already sharing - count still 2", a.refCount() == 2 && a.sharesWith(b));

    Text c = "other";
    c = a;
    c = b;
    check("reassigning between sharers - count 3", a.refCount() == 3);
}

void testLastOwnerReleases() {
    Text a = "abc";
    {
        Text b = a;
        Text c = b;
        check("scope - count 3 inside", a.refCount() == 3);
    }
    check("scope - count back to 1 after copies die", a.refCount() == 1);

    Text d = "old data";
    Text e = d;
    d = a;
    check("assign - old data still owned by e", e.refCount() == 1 && str(e) == "old data");
    e = a;
    check("assign - last owner of old data let go, count 3", a.refCount() == 3);
}

int countInside(Text text) {
    return text.refCount();
}

void testPassByValueShares() {
    Text a = "hey";
    check("pass by value - argument shares data (count 2 inside)", countInside(a) == 2);
    check("pass by value - count back to 1", a.refCount() == 1);
    check("pass by value - changing the argument doesn't touch the original",
        shout(a) == "HEY!" && str(a) == "hey");
}

void testEmptyShares() {
    Text empty;
    Text copy = empty;
    check("empty text - copies share too", copy.sharesWith(empty) && empty.refCount() == 2);
    copy += 'a';
    check("empty text - += detaches", empty.length() == 0 && str(copy) == "a");
}

int main() {

    std::cout<<"===== PART A - 60% (works without reference counting) ====="<<std::endl;
    run("testEmpty", testEmpty);
    run("testFromCString", testFromCString);
    run("testIndexRead", testIndexRead);
    run("testIndexOutOfRange", testIndexOutOfRange);
    run("testIndexWrite", testIndexWrite);
    run("testAppendChar", testAppendChar);
    run("testGrowth", testGrowth);
    run("testAppendText", testAppendText);
    run("testAppendSelf", testAppendSelf);
    run("testPlus", testPlus);
    run("testCompare", testCompare);
    run("testSubstr", testSubstr);
    run("testToUpper", testToUpper);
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
    run("testIndexWriteDetaches", testIndexWriteDetaches);
    run("testCharRefBetweenShared", testCharRefBetweenShared);
    run("testAppendCharDetaches", testAppendCharDetaches);
    run("testAppendTextDetaches", testAppendTextDetaches);
    run("testToUpperDetaches", testToUpperDetaches);
    run("testUnsharedWritesDoNotCopy", testUnsharedWritesDoNotCopy);
    run("testCStrOfTheOtherSurvivesWrites", testCStrOfTheOtherSurvivesWrites);
    run("testOperatorsReturnFreshData", testOperatorsReturnFreshData);
    run("testAssignAmongSharing", testAssignAmongSharing);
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
