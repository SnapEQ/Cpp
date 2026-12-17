# Mock test 5 - Reference-counted stack

**Time limit:** 75 minutes. No internet.

The same skills as mock test 4 on a different class: your `stack-implementation-cpp-ext` stack, made
reference-counted. The new traps compared to the polynomial:

- `push` isn't the only write. **`pop` and `clear` change the stack too**, so they have to detach;
- `s[i]` **throws** for an index outside the stack instead of growing;
- `operator>>` has to leave the stack untouched when the input is bad;
- the proxy also needs `++` (prefix and postfix).

## Grading (same rules as the real test)

| Grade | What has to work |
|---|---|
| 0% | Doesn't compile, **or** any memory error / leak |
| 60% | Everything in Part A. Copies can be plain deep copies. |
| 100% | Part A **and** Part B: copies share one buffer (reference counting), and every write copies the data first (copy-on-write). |

## Files

| File | What it is | Edit it? |
|---|---|---|
| `Stack.h` | `Stack` and `Stack::ElemRef` declarations | Only the `private:` sections |
| `Stack.cpp` | Stubs. Every function throws "not implemented" | **Yes, this is your work** |
| `TestStack.cpp` | Test cases: Part A (60%), Part B (100%) | No |
| `build.sh` | Builds with AddressSanitizer and runs the tests | No |

```bash
./build.sh
```

The last line tells you your grade: `PASSED (100%)`, `PASSED (60%)` or `FAILED`. An AddressSanitizer
report is a fail no matter what the line says. Leaks are counted by the test itself and show up as
`FAIL: testX - memory leak: N allocation(s) never freed`.

**Harder version:** delete everything in `Stack.h` except `#pragma once` and write the header from
scratch, using the program below.

## Task

Write a class `Stack` that represents a LIFO stack of `int`. Requirements:

- the elements are stored in a **dynamically allocated array** that **doubles** when it's full
  (1000 pushes must not mean 1000 allocations). A `std::vector<int>` inside the buffer struct is fine too:
  the reference counting is still yours to write;
- `push`, `pop` (returns the removed element), `top` (returns it without removing), `size`,
  `isEmpty`, `clear`. `pop` and `top` on an empty stack throw `std::underflow_error`;
- `s[i]` reads or writes the element at index `i`. **Index 0 is the bottom**, `size() - 1` is the top.
  An index outside `0 .. size()-1` throws `std::out_of_range`, for both the const and the non-const
  `operator[]`. The non-const one throws straight away, before anything is written;
- the element proxy supports `=`, `+=`, `-=`, prefix `++` (returns the proxy) and postfix `++`
  (returns the old value as an `int`);
- `a + b` is a new stack with `b` placed on top of `a`, keeping `b`'s order. `a += b` does the same to `a`.
  `s += s` must work;
- `==` / `!=` compare the elements, not the capacity of the arrays;
- `operator<<` prints the elements bottom to top as `[1, 2, 3]`. An empty stack prints `[]`;
- `operator>>` reads a count and then that many numbers (`3 7 8 9` gives `[7, 8, 9]`, with 9 on top),
  **replacing** the old contents. If the count is missing or negative, or there are too few numbers,
  it throws `std::runtime_error` and **leaves the stack unchanged**.

**For 100%**, copies share one buffer with a reference count:

- the copy constructor and `operator=` **don't allocate**;
- every write (`push`, `pop`, `clear`, `s[i] = ...`, `+=`, `-=`, `++`, `+=` on stacks, `>>`) first makes the
  stack's own copy of the buffer, **but only if the buffer is shared**. An unshared stack with spare
  room pushes, pops and writes in place, with no allocation;
- **reading (`top`, `size`, `s[i]` as a value, `==`, `<<`) must not copy anything**;
- `refCount()` returns how many `Stack` objects share this buffer, and `a.sharesWith(b)` tells whether
  `a` and `b` use the same buffer. (For the 60% version just return `1` / `this == &other`.)

```cpp
// Functionality for grade 60%:
Stack s1;
s1.push(1);
s1.push(2);
s1.push(3);
cout << s1 << endl;                          // prints [1, 2, 3]
cout << s1.top() << ' ' << s1.size() << endl;    // prints 3 3
cout << s1.pop() << endl;                    // prints 3
cout << s1 << endl;                          // prints [1, 2]

s1[0] = 10;
s1[1] += 5;
cout << s1 << endl;                          // prints [10, 7]
cout << s1[1]++ << endl;                     // prints 7
cout << ++s1[1] << endl;                     // prints 9
try {
    s1[2] = 0;                               // index 2 doesn't exist
} catch (const out_of_range&) {
    cout << "out of range" << endl;          // prints out of range
}

Stack s2;
s2.push(4);
s2.push(5);
cout << s1 + s2 << endl;                     // prints [10, 9, 4, 5]
s2 += s2;
cout << s2 << endl;                          // prints [4, 5, 4, 5]
cout << (s1 == s2) << endl;                  // prints 0

istringstream in("3 7 8 9");
in >> s1;
cout << s1 << endl;                          // prints [7, 8, 9]

Stack s3 = s1;                               // copy
s3.pop();
cout << s1 << ' ' << s3 << endl;             // prints [7, 8, 9] [7, 8]
s3 = s2;                                     // assignment
s3.clear();
cout << s2 << ' ' << s3 << endl;             // prints [4, 5, 4, 5] []

// Additional functionality for grade 100%:
Stack a = s1;
Stack b = a;
cout << a.refCount() << endl;                // prints 3   (s1, a, b - nothing was allocated)
cout << b[0] << ' ' << b.top() << ' ' << b.refCount() << endl;   // prints 7 9 3   (reads don't copy)

b.push(10);                                  // write: b gets its own copy first
cout << a.refCount() << ' ' << b.refCount() << endl;   // prints 2 1

Stack c = a;
c.pop();                                     // pop is a write too
cout << s1 << ' ' << c << ' ' << s1.refCount() << endl;   // prints [7, 8, 9] [7, 8] 2

c = a;
c.clear();                                   // and so is clear
cout << a << ' ' << a.refCount() << endl;    // prints [7, 8, 9] 2
```

Split into `Stack.h`, `Stack.cpp` and a test program. Compile with `g++ -g -Wall -pedantic`.

## Suggested time split (75 min)

| Time | What |
|---|---|
| ~10 min | Header: the buffer struct (`data`, `capacity`, `count`, `refCount`) and the `ElemRef` members |
| ~35 min | Part A: constructors, destructor, `push`/`pop`/`top`/`clear`, `operator[]` + `ElemRef`, `+ +=`, `==`, `<< >>` |
| ~20 min | Part B: share in the copy constructor / `operator=`, add `detach` and call it before every write |
| ~10 min | `./build.sh`, fix what's red |

Same strategy as mock 4: put `refCount` in the buffer struct from the start, so the 60% version only
differs in the copy constructor and `operator=`.

<details>
<summary><b>Traps</b> (read after your first attempt)</summary>

- **Where `count` lives:** if `count` is in the shared buffer, `pop` on a shared stack would shrink
  *everyone's* stack. Detach first. The same goes for `clear`: on a shared buffer, release it and
  make a new empty one. Don't set `count = 0` in a buffer others still use.
- **`detach(int minCapacity)` again:** `push` on a full *or* shared buffer goes through one function.
  When it's full, ask for `capacity * 2`, not `count + 1`, or you lose the doubling.
- **`s += s`:** `rhs` is `*this`. If your loop reads `rhs.count` while `push` keeps increasing it,
  the loop never ends (or runs off the array). Read the count **once** before the loop. If you grow
  in the middle of the loop, the buffer `rhs` points at may also be replaced. The simplest fix:
  `Stack keep = rhs;` at the top (no allocation thanks to sharing), then read from `keep`.
- **`operator>>`:** read into a local `Stack result`, then `stack = result;` at the end. If you clear
  the target and push into it directly, a bad input leaves it half-read. In the 100% version, a
  failed read must not even break the sharing.
- **`operator[]` checks first:** the non-const one calls the range check *before* returning the proxy,
  so `s[5] = 1` on a 3-element stack throws and writes nothing. The proxy itself only detaches on a write.
- **Postfix `++`:** `int operator++(int)` saves the old value (`int old = *this;`), then does
  `*this += 1`, then returns `old`. Prefix returns `*this`, so `++ ++s[0]` works.
- **`operator=` order:** increment `other`'s count before releasing your own buffer (or check
  `this == &other`).
- **`==` and capacity:** compare `count` and the first `count` elements only. A stack that had
  10 elements and popped 7 equals a fresh 3-element stack.

</details>

## Checklist before you hand in

- [ ] Every function that doesn't modify the object is `const`
- [ ] No `throwNotImplemented` calls left
- [ ] `./build.sh` → `PASSED (100%)`, no ASan output
- [ ] Also try `g++ -g -Wall -pedantic *.cpp && leaks --atExit -- ./a.out` (no ASan, like on the real test)
