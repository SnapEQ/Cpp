# Mock test 4 - Reference-counted polynomial

**Time limit:** 75 minutes. No internet.

This one combines the last three projects: a **dynamic array that grows** (`stack-implementation-cpp-ext`),
a polynomial with a **`p[i]` proxy** and arithmetic operators (`poly`), and **reference counting with
copy-on-write** (`Matrix`). This time there's no `std::map`: the coefficients live in a plain `new[]` array.

## Grading (same rules as the real test)

| Grade | What has to work |
| --- | --- |
| 0% | Doesn't compile, **or** any memory error / leak |
| 60% | Everything in Part A. Copies can be plain deep copies. |
| 100% | Part A **and** Part B: copies share one buffer (reference counting), and a write copies the data first (copy-on-write). |

## Files

| File | What it is | Edit it? |
| --- | --- | --- |
| `Poly.h` | `Poly` and `Poly::CoeffRef` declarations | Only the `private:` sections |
| `Poly.cpp` | Stubs. Every function throws "not implemented" | **Yes, this is your work** |
| `TestPoly.cpp` | Test cases: Part A (60%), Part B (100%) | No |
| `build.sh` | Builds with AddressSanitizer and runs the tests | No |

```bash
./build.sh
```

The last line tells you your grade: `PASSED (100%)`, `PASSED (60%)` or `FAILED`. An AddressSanitizer
report is a fail no matter what the line says.

AddressSanitizer on macOS can't find leaks, so `TestPoly.cpp` counts every `new`/`delete` itself.
A test that leaks prints `FAIL: testX - memory leak: N allocation(s) never freed`.

**Harder version (closer to the real test):** delete everything in `Poly.h` except `#pragma once`
and write the header from scratch, using the program below. On the real test nobody gives you a header.

## Task

Write a class `Poly` that represents a polynomial with real coefficients. Requirements:

- the coefficients are stored in a **dynamically allocated array** (index = exponent), or a
  `std::vector<double>` inside the buffer struct. The reference counting is still yours to write;
- `p[i] = x` sets the coefficient of `x^i`. Writing to an exponent beyond the current array makes
  the array **grow**, and the gap is filled with zeros;
- reading `p[i]` beyond the degree returns `0` and **doesn't allocate**, even on a non-const `p`;
- a negative exponent throws `std::out_of_range` (const and non-const `operator[]`);
- `degree()` is the highest exponent with a non-zero coefficient. The zero polynomial has degree `0`.
  If you set the top coefficient to `0`, the degree drops;
- `p(x)` evaluates the polynomial;
- `+`, `-`, `*`, `+=`, `*=` between polynomials. A `double` works too, through the implicit `Poly(double)`
  constructor (`p + 4.5`, `p * 2.0`, `p == 3.0`);
- `==` / `!=` compare the coefficients, not the size of the arrays;
- `operator<<` prints the terms from the highest exponent down, skips zero coefficients, writes `x`
  for exponent 1 and nothing for exponent 0, and puts a `+` before positive coefficients (except the first).
  The coefficient is always printed, even `1`. The zero polynomial prints `0`.

**For 100%**, copies share one buffer with a reference count:

- the copy constructor and `operator=` **don't allocate**. They point at the same buffer and increase the count;
- anything that writes (`p[i] = ...`, `p[i] += ...`, `p[i] -= ...`, `+=`, `*=`) first makes the
  polynomial's own copy of the buffer, **but only if the buffer is shared**;
- **reading through the non-const `p[i]` must not copy anything.** That's what `CoeffRef` is for;
- `refCount()` returns how many `Poly` objects share this buffer, and `a.sharesWith(b)` tells whether
  `a` and `b` use the same buffer. (For the 60% version just return `1` / `this == &other`.)

```cpp
// Functionality for grade 60%:
Poly p1;                             // zero polynomial
p1[3] = -2.3;
p1[2] = 5;
p1[0] = -4.5;
cout << p1 << endl;                  // prints -2.3x^3+5x^2-4.5
cout << p1.degree() << endl;         // prints 3
cout << p1(2) << endl;               // prints -2.9

Poly p2 = 2.6;                       // constant polynomial
p2[1] = 3;
p2[2] = -7;
p2[4] = 1;
cout << p2 << endl;                  // prints 1x^4-7x^2+3x+2.6
cout << p2[10] << endl;              // prints 0   (and p2 doesn't grow)

cout << p1 + p2 << endl;             // prints 1x^4-2.3x^3-2x^2+3x-1.9
cout << p1 - p2 << endl;             // prints -1x^4-2.3x^3+12x^2-3x-7.1
cout << p1 * p2 << endl;             // prints -2.3x^7+5x^6+16.1x^5-46.4x^4+9.02x^3+44.5x^2-13.5x-11.7
cout << p1 * 2.0 << endl;            // prints -4.6x^3+10x^2-9

Poly p3;
p3[1] = 1;
p3[0] = 1;
p3 *= p3;                            // careful: p3 is on both sides
cout << p3 << endl;                  // prints 1x^2+2x+1
p3[2] -= 1;
p3[0] = p3[1];                       // CoeffRef = CoeffRef
cout << p3 << endl;                  // prints 2x+2

p3[2] = 0;                           // was already 0, degree stays 1
p3[1] = 0;
cout << p3.degree() << endl;         // prints 0

Poly p4 = p1;                        // copy
p4[1] = 9;
cout << p1 << endl;                  // prints -2.3x^3+5x^2-4.5   (p1 unchanged)
cout << p4 << endl;                  // prints -2.3x^3+5x^2+9x-4.5
p4 = p2;
p4 = p4;
cout << (p4 == p2) << endl;          // prints 1

// Additional functionality for grade 100%:
Poly a = p1;
Poly b = a;
cout << a.refCount() << endl;        // prints 3   (p1, a, b - nothing was allocated)

double c = b[2];                     // read through non-const operator[]
cout << c << ' ' << b.refCount() << endl;   // prints 5 3   (reading didn't copy)

b[2] = 7;                            // write: b gets its own copy first
cout << b.refCount() << ' ' << a.refCount() << endl;   // prints 1 2
cout << p1 << endl;                  // prints -2.3x^3+5x^2-4.5
cout << b << endl;                   // prints -2.3x^3+7x^2-4.5

a += a;                              // a was shared with p1, p1 must not change
cout << p1 << endl;                  // prints -2.3x^3+5x^2-4.5
cout << a << endl;                   // prints -4.6x^3+10x^2-9
```

Split into `Poly.h`, `Poly.cpp` and a test program. Compile with `g++ -g -Wall -pedantic`.

## Suggested time split (75 min)

| Time | What |
| --- | --- |
| ~10 min | Header: the buffer struct (`coeffs`, `size`, `refCount`) and the `CoeffRef` members |
| ~35 min | Part A: constructors, destructor, `operator[]` + `CoeffRef`, `degree`, `<<`, `()`, `+ - *`, `+= *=`, `==` |
| ~20 min | Part B: share in the copy constructor / `operator=`, add a `detach` and call it before every write |
| ~10 min | `./build.sh`, fix what's red |

**Strategy:** put the coefficients in a struct that has a `refCount` field **from the start**, even
for the 60% version. Then the 60% copy constructor allocates a new struct and copies, and upgrading
to 100% means changing two functions and adding `detach()`. If you run out of time at minute 60, you
still hand in a working 60% version, not a half-converted one that crashes.

<details>
<summary><b>Traps</b> (read after your first attempt)</summary>

- **Read vs. write:** `CoeffRef::operator double()` only reads, so no `detach`. Only `operator=`,
  `+=` and `-=` detach. If the non-const `operator[]` detaches, every `double v = b[2]` copies the buffer.
- **Read past the end:** `operator double()` can't just do `coeffs[exponent]`. Go through the const
  `operator[]`, which returns 0 beyond the array (`static_cast<const Poly&>(poly)[exponent]`).
- **Detach and grow at once:** writing `b[50] = 1` on a shared, short buffer has to copy *and* make
  the array bigger. A `detach(int minSize)` that does both avoids copying twice.
- **Don't copy when you're the only owner:** `refCount == 1` and the array is big enough means write in place.
- **`operator=` order:** increment `other`'s count *before* releasing your own buffer. Otherwise
  `a = a` frees the buffer it's about to point at (when `a` is its only owner). The `Matrix` version
  gets this right. A `this == &other` check also works.
- **`release()`:** `if (--refCount == 0) delete buffer;`. Use it in the destructor, `operator=`
  and `detach`.
- **Self-aliasing:** in `p3 *= p3` / `a += a`, `rhs` *is* `*this`. `*this = *this * rhs` is the safe
  way for `*=`. For `+=`, make sure you don't read `rhs` after you've changed or released the buffer it points at.
- **Degree with trailing zeros:** the array can be longer than `degree() + 1` (after `p[5] = 0`, or after
  `+` cancels the top term). Compute the degree by scanning down from the end, and make `==`, `<<`
  and `*` use `degree()`, not the array size.
- **Zero-filled growth:** `new double[n]()` (with the `()`) zeroes the array.
- **The zero polynomial** still needs a buffer (size 1 holding `0`) so that copying and sharing work
  the same as for any other polynomial. Or handle `nullptr` everywhere.
- **Destructor:** `release()`. Never `delete` a buffer someone else is still using.

</details>

## Other things that might be on the real test

The real class won't be a polynomial, but the reference-counting part is always the same. Practise
on whatever comes up:

- a **matrix**, a **vector**, a **string** (`rcstring` from lecture `examples04`) or a **stack** with
  reference counting. For a stack, `push`/`pop` are the writes that need `detach()`, and `top()` const is a read
- `operator[]` that throws on an index past the end (like `Matrix::operator()`) instead of returning 0
- `operator>>` reading into a temporary first, so a bad input leaves the object unchanged
- `operator-()` (unary), `double * Poly` as a free function, `operator/` by a `double`
- `derivative()`, `compose(q)` (`p(q(x))`), `resize`/`reserve`
- a `print()` member instead of `operator<<`

## Checklist before you hand in

- [ ] Every function that doesn't modify the object is `const`
- [ ] No `throwNotImplemented` calls left
- [ ] `./build.sh` → `PASSED (100%)`, no ASan output
- [ ] Also try `g++ -g -Wall -pedantic *.cpp && leaks --atExit -- ./a.out` (no ASan, like on the real test)
