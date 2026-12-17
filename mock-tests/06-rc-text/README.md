# Mock test 6 - Reference-counted text (you write the header)

**Time limit:** 90 minutes. No internet.

This one is closest to the real test: **no header and no stubs are given.** You create `Text.h`
and `Text.cpp` from scratch, using only the description and the example program below. Until your
header declares everything the tests use, `./build.sh` doesn't compile. That's on purpose:
a header that doesn't compile is a 0% on the real test too.

The class is a string, the classic reference-counting example (`rcstring` from lecture `examples04`).
New traps compared to mock tests 4 and 5:

- the buffer holds `char`s and **`c_str()` has to return a `'\0'`-terminated string**, so the array
  needs one more byte than the text is long;
- `"abc" + t` and `"abc" < t` (literal on the left) have to compile. You choose member or free function;
- you decide every signature yourself: what's `const`, what returns a reference and what a copy.

## Grading (same rules as the real test)

| Grade | What has to work |
|---|---|
| 0% | Doesn't compile, **or** any memory error / leak |
| 60% | Everything in Part A. Copies can be plain deep copies. |
| 100% | Part A **and** Part B: copies share one buffer (reference counting), and every write copies the data first (copy-on-write). |

## Files

| File | What it is | Edit it? |
|---|---|---|
| `Text.h` | **Doesn't exist yet. You write it** | Yes |
| `Text.cpp` | **Doesn't exist yet. You write it** | Yes |
| `TestText.cpp` | Test cases: Part A (60%), Part B (100%). Includes `"Text.h"` | No |
| `build.sh` | Builds every `.cpp` here with AddressSanitizer and runs the tests | No |

```bash
./build.sh
```

The last line tells you your grade: `PASSED (100%)`, `PASSED (60%)` or `FAILED`. An AddressSanitizer
report is a fail no matter what the line says. Leaks are counted by the test itself and show up as
`FAIL: testX - memory leak: N allocation(s) never freed`.

`build.sh` compiles **every** `.cpp` in the folder, so if you write your own `main` to try the
example, keep it somewhere else (otherwise there are two `main`s).

Don't open `TestText.cpp` to copy the interface out of it. Write the header from this README first, the
way you would on the test. Look at the tests only once something fails.

## Task

Write a class `Text` that represents a string of characters. Requirements:

- the characters are stored in a **dynamically allocated `char` array** (`new char[]`) **or a
  `std::vector<char>`**, terminated with `'\0'`. Appending must not allocate every time (1000 appends
  must not mean 1000 allocations): double a raw array when it's full, or let `push_back` do it. Not
  `std::string`, since that's the class you're writing;
- `Text()` is the empty text. `Text t = "hello";` works (an **implicit** constructor from `const char*`),
  so does `t = "xyz";`. The characters are copied, not the pointer;
- `length()` returns the number of characters (without the `'\0'`), and `c_str()` returns a
  `const char*` to the terminated characters. An empty text gives `""`, never `nullptr`. Both work on a `const Text`;
- `t[i]` reads or writes the character at index `i`. An index outside `0 .. length()-1` throws
  `std::out_of_range`, for both the const and the non-const `operator[]`. The non-const one throws straight
  away, before anything is written. The proxy supports reading (conversion to `char`), `= char` and `= t[j]`;
- `t += 'c'` appends a character, `t += other` and `t += "abc"` append a text. Both return `*this`.
  **`t += t` must work**, and so must `t += t.c_str()`;
- `a + b` is a new text. It must also work as `t + "abc"` and `"abc" + t`;
- `==`, `!=` and `<` compare the characters (`<` is alphabetical by character code, like `strcmp`).
  They must also work with a literal on either side: `t == "abc"`, `"abc" < t`;
- `substr(pos, len)` returns a new text with `len` characters starting at `pos`. If `len` goes past the
  end, it's cut short. `pos == length()` gives an empty text. `pos < 0`, `pos > length()` or `len < 0`
  throw `std::out_of_range`. The original doesn't change, and `substr` works on a `const Text`;
- `toUpper()` changes every letter `a`-`z` to upper case in place. Other characters stay as they are;
- `operator<<` prints the characters. There's no `operator>>` in this one.

**For 100%**, copies share one buffer with a reference count:

- the copy constructor and `operator=` **don't allocate**;
- every write (`t[i] = ...`, `+= char`, `+= text`, `toUpper`) first makes the text's own copy of
  the buffer, **but only if the buffer is shared**. An unshared text with spare room writes in place,
  with no allocation;
- **reading (`length`, `c_str`, `t[i]` as a value, `==`, `<`, `substr`, `<<`) must not copy anything**;
- `refCount()` returns (as an `int`) how many `Text` objects share this buffer, and `a.sharesWith(b)`
  tells whether `a` and `b` use the same buffer. (For the 60% version just return `1` / `this == &other`.)

```cpp
// Functionality for grade 60%:
Text t1 = "hello";
Text t2;                                         // empty
cout << t1 << ' ' << t1.length() << ' ' << t2.length() << endl;   // prints hello 5 0

t1[0] = 'j';
t1[1] = t1[4];                                   // proxy = proxy
cout << t1 << ' ' << t1[2] << endl;              // prints jollo l
try {
    t1[5] = '!';                                 // index 5 doesn't exist
} catch (const out_of_range&) {
    cout << "out of range" << endl;              // prints out of range
}

t2 += 'a';
t2 += 'b';
t2 += t2;                                        // careful: t2 is on both sides
t2 += " cd";
cout << t2 << endl;                              // prints abab cd

Text t3 = "<" + t1 + ">";
cout << t3 << endl;                              // prints <jollo>
cout << (t1 == "jollo") << ' ' << ("apple" < t1) << ' ' << (t1 < "jam") << endl;   // prints 1 1 0

Text t4 = "hello world";
cout << t4.substr(6, 5) << '|' << t4.substr(6, 100) << '|' << t4.substr(11, 3) << '|' << endl;
                                                 // prints world|world||
t4.toUpper();
cout << t4 << endl;                              // prints HELLO WORLD

Text t5 = t1;                                    // copy
t5 += '!';
cout << t1 << ' ' << t5 << endl;                 // prints jollo jollo!
t5 = t4;
t5 = t5;
cout << t5 << endl;                              // prints HELLO WORLD

// Additional functionality for grade 100%:
Text a = t1;
Text b = a;
cout << a.refCount() << endl;                    // prints 3   (t1, a, b - nothing was allocated)

char c = b[0];                                   // read through the non-const operator[]
cout << c << ' ' << b.length() << ' ' << b.refCount() << endl;   // prints j 5 3   (reads don't copy)

b[0] = 'h';                                      // write: b gets its own copy first
cout << a.refCount() << ' ' << b.refCount() << endl;   // prints 2 1
cout << t1 << ' ' << b << endl;                  // prints jollo hollo

Text d = a;
d.toUpper();                                     // toUpper is a write too
cout << a << ' ' << d << ' ' << a.refCount() << endl;   // prints jollo JOLLO 2

a += a;                                          // a was shared with t1, t1 must not change
cout << t1 << ' ' << a << endl;                  // prints jollo jollojollo
```

Split into `Text.h` and `Text.cpp`. Compile with `g++ -g -Wall -pedantic`.

## Suggested time split (90 min)

| Time | What |
|---|---|
| ~15 min | `Text.h`: every declaration, the buffer struct (`chars`, `length`, `capacity`, `refCount`, or just a `std::vector<char>` and `refCount`), the `CharRef` class. Get it to **compile** with empty bodies before writing any logic |
| ~40 min | Part A: constructors, destructor, `length`/`c_str`, `operator[]` + `CharRef`, both `+=`, `+`, `== != <`, `substr`, `toUpper`, `<<` |
| ~20 min | Part B: share in the copy constructor / `operator=`, add `detach` and call it before every write |
| ~15 min | `./build.sh`, fix what's red |

Same strategy as mock tests 4 and 5: put `refCount` in the buffer struct from the start, so the 60% version
only differs in the copy constructor and `operator=`.

**Tip for the header:** the quickest way to a compiling build is to declare everything, then write a
`Text.cpp` where every function is a one-line stub (`return 0;`, `return *this;`, `return Text();` ...).
Then the tests run, and you fill in one function at a time, like in the earlier mock tests.

<details>
<summary><b>Header questions you have to answer</b> (read if it doesn't compile)</summary>

- **Which functions are `const`?** Everything that only reads: `length`, `c_str`, `substr`,
  `refCount`, `sharesWith`, the reading `operator[]`, and the comparisons if they're members. The tests call
  them on `const Text&`.
- **Two `operator[]`s:** `char operator[](int) const` and `CharRef operator[](int)`. They differ only in
  `const`, and that's enough to overload.
- **`CharRef`** holds a `Text&` and an index. It needs `operator char() const`, `operator=(char)` and
  `operator=(const CharRef&)`. Without the last one the compiler generates a default one, which can't
  assign through a reference member, so `t[0] = t[1]` doesn't compile. Even if it did, it would copy the proxy, not the character.
- **Literal on the left:** `"abc" + t` can't call a member function, because `"abc"` isn't a `Text`. A free
  function `Text operator+(const Text&, const Text&)` works on both sides, because `"abc"` converts through the
  implicit constructor. Same for `<`. (`==` happens to work as a member in C++20, which `build.sh` uses,
  but not in C++17. Make it free too.)
- **Don't define both** a member `operator+(const Text&) const` and a free `operator+(const Text&, const Text&)`.
  `a + b` is then ambiguous.
- **`<<`** is a free function (`friend` if it needs private members). Return the stream by
  reference so it chains. `#include <iosfwd>` in the header is enough to declare it.
- **The buffer struct** can be declared in the header (`struct TextBuffer;`) and defined in the `.cpp`,
  like `MatrixBuffer`.

</details>

<details>
<summary><b>Raw array or <code>std::vector&lt;char&gt;</code>?</b></summary>

Both pass the same tests. With a vector in the buffer struct (`struct TextBuffer { std::vector<char> chars; int refCount; };`):

- **Gone:** `new[]`/`delete[]` of the characters, the capacity bookkeeping, and doubling by hand (`push_back` does it).
  Copying the buffer in `detach` is just `new TextBuffer{buffer_->chars, 1}` (or `*buffer_` with the count reset).
- **Still there:** everything about reference counting. The buffer struct is still `new`ed and shared through a
  pointer, `release()` still deletes it at count 0, and every write still detaches first. A `std::vector` copies
  itself on copy, so it **can't** give you sharing on its own. A `Text` holding a plain `std::vector<char>` member
  is the 60% version.
- **Still there:** the `'\0'`. Keep it as the last element so `c_str()` can return `chars.data()`, and
  `length()` is `chars.size() - 1`. Every append has to go *before* it.
- **Still there, and worse:** `t += t`. `chars.insert(chars.end(), rhs.chars.begin(), rhs.chars.end())` with
  `rhs` being `*this` inserts a vector into itself, which is undefined behaviour. `Text keep = rhs;` first.

</details>

<details>
<summary><b>Traps</b> (read after your first attempt)</summary>

- **The `'\0'`:** (raw array) allocate `capacity + 1` chars, and write the terminator after **every** change of
  length (`+=`, `substr`). `strlen` on a buffer without one reads off the end, and ASan will tell you.
- **Empty text needs a buffer too** (a 1-byte array holding `'\0'`), so `c_str()` never returns `nullptr`
  and copying/sharing works the same as for any other text. `Text()` and `Text("")` can both go through
  the `const char*` constructor.
- **`+= char` growth:** (raw array) when it's full, ask for `capacity * 2`, not `length + 1`. Watch out for
  capacity 0 (`0 * 2 == 0`).
- **`t += t`:** `rhs` is `*this`. If you grow the array, the old one (which `rhs` reads from) is deleted
  while you still need it. And `rhs.length()` changes as you append. `Text keep = rhs;` at the top fixes
  both in the 100% version (sharing, no allocation): detach makes `*this` move to a new buffer, and `keep`
  holds on to the old one. In the 60% version, `keep` is a real copy, which is also fine.
- **`t += t.c_str()`:** if you wrote a separate `operator+=(const char*)`, the pointer points into your own
  buffer, which you may delete while growing. Without that overload, the literal goes through the implicit
  constructor into a temporary `Text` first, which is safe.
- **Read vs. write in `CharRef`:** `operator char()` only reads, so no detach. Go through the const
  `operator[]` (`static_cast<const Text&>(text_)[index_]`). Only `operator=` detaches.
- **`b[0] = b[2]` on a shared `b`:** the right side is read first (still shared, fine), then the left side
  detaches and writes. `c[1] = a[0]` must not detach `a`.
- **`operator=` order:** increment `other`'s count before releasing your own buffer (or check
  `this == &other`).
- **`<` and `==` with `strcmp`** are fine, since the buffer is always terminated. Comparing only
  `length` first is fine for `==` but wrong for `<` (`"b" < "aa"` is false).
- **`toupper`:** `std::toupper` from `<cctype>` takes an `int`. Cast the `char` to `unsigned char` first,
  or write `if (c >= 'a' && c <= 'z') c -= 'a' - 'A';`.

</details>

## Checklist before you hand in

- [ ] Every function that doesn't modify the object is `const`
- [ ] `./build.sh` → `PASSED (100%)`, no ASan output
- [ ] Also try `g++ -g -Wall -pedantic *.cpp && leaks --atExit -- ./a.out` (no ASan, like on the real test)
