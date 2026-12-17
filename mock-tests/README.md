# Mock tests

Practice exams covering the material from `stack-implementation*` and `cmplx-num`:
dynamic memory, destructor, copy constructor, `operator=`, exceptions, `const` members,
pass-by-value vs. pass-by-reference, and operator overloading (member and free `double op X` forms).
Mock tests 4-6 add `poly` and `Matrix`: proxy objects for `p[i]` and reference counting with copy-on-write.

| Folder | Topic | Time |
|---|---|---|
| [`01-queue`](01-queue/README.md) | FIFO queue on a dynamic array | 90 min |
| [`02-linked-list`](02-linked-list/README.md) | Singly linked list with head + tail | 90 min |
| [`03-stack`](03-stack/README.md) | `ComplexNumber` + a stack of complex numbers | 120 min |
| [`04-rc-poly`](04-rc-poly/README.md) | Polynomial on a dynamic array with reference counting (60% / 100%) | 75 min |
| [`05-rc-stack`](05-rc-stack/README.md) | Stack of `int` with reference counting (60% / 100%) | 75 min |
| [`06-rc-text`](06-rc-text/README.md) | String with reference counting, **you write the header** (60% / 100%) | 90 min |

## How each one works

1. Read the folder's `README.md`. It's the task description.
2. The `.cpp` next to the header is the unfinished program. Every function throws
   `"... is not implemented"`, so the tests compile and run from minute one.
3. Run `./build.sh` as often as you like. It builds with **AddressSanitizer**, so shallow copies,
   double frees and use-after-free crash with a report instead of silently "working".
4. You pass when the output ends with `All tests passed - mock test PASSED` and ASan printed nothing.
   (Mock tests 4-6 print `PASSED (100%)` or `PASSED (60%)`.)

Mock test 6 gives no header and no stubs: you write `Text.h` and `Text.cpp` yourself.

Don't edit the `Test*.cpp` files or the public part of the headers.
