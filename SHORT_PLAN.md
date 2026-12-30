# Plan: a `Short` class for 16-bit arithmetic

Status: proposed. None of this is in the game yet.

## Goal

Make the vector maths in the rules easier to read, without changing how the game plays or going back to slow library calls on a 68000.

A 68000 multiplies two 16-bit numbers to give 32 bits, and divides 32 bits by 16. [arithmetic.hpp](src/game/arithmetic.hpp) reaches those instructions through `times(a, b)` and `over(n, d)`, which are hard to read when nested. `Short` holds a 16-bit number, and its `*` and `/` call the same two functions.

```cpp
// Before
int length = root(times(x, x) + times(y, y));
return {over(times(x, stride), length), over(times(y, stride), length)};

// After
const Short across(x), down(y), pace(stride), length(root(across * across + down * down));
return {across * pace / length, down * pace / length};
```

## The class

Add this to `arithmetic.hpp`, after `over()`:

```cpp
// A number that fits in 16 bits, so that * and / each take one 68000 instruction.
// Conversions are explicit, because mixing in an int would call a slow routine.
class Short {
    int16_t value;

  public:
    constexpr explicit Short(int n) : value(n) {
#ifndef __mc68000__
        assert(n == value);
#endif
    }
    constexpr explicit operator int() const { return value; }
    friend constexpr int operator*(Short a, Short b) { return times(a.value, b.value); }
    // Rounds towards zero. The result must fit in 16 bits too.
    friend constexpr int operator/(int n, Short d) { return over(n, d.value); }
};
```

### Design decisions

- **Both conversions are explicit.** With an implicit conversion to `int`, `Short * int` compiles and quietly calls `__mulsi3`. With an explicit one it is an error, as are `int % Short`, `Short / Short` and `Short + Short`.
- **`*` and `/` return `int`.** A product needs 32 bits. Sums of products are then ordinary `int` arithmetic, ready to be divided by a `Short`.
- **There are no other operators.** The code below needs none. Add one only when something uses it.
- **`times()` and `over()` stay.** `Short` is built on them, and they still suit single calls.
- **Values are checked on the desktop only**, as in `times()` and `over()`. A Release build normally turns the checks off.

## Steps

### 1. Add the class and its tests

Add `Short` as above. Near the top of [tests/game.cpp](tests/game.cpp), outside any function, add:

```cpp
static_assert(sizeof(Short) == 2 && int(Short(-5)) == -5);
static_assert(Short(-300) * Short(300) == -90000);
static_assert(-7 / Short(2) == -3);
template <typename A, typename B> concept Multiplies = requires(A a, B b) { a * b; };
static_assert(Multiplies<Short, Short> && !Multiplies<Short, int> && !Multiplies<int, Short>);
```

The last line keeps anyone from making the conversion implicit by accident.

### 2. Use it in `movement.hpp`

- **`square()`:** make `x` and `y` `Short`, and return `x * x + y * y`.
- **`stepTowards()`:** keep `x` and `y` as `int` for the doubling loop, then convert as in the example above.

### 3. Use it in `Segment` in `weapons.cpp`

- Make `vx` and `vy` `Short`. Keep `len` as an `int`, because -1 means it is not known yet.
- In `entry()`, after the check that `len` is not zero:

```cpp
const Short x(d.x / 16), y(d.y / 16), length(len);
const int along = (x * vx + y * vy) / length, side = (x * vy - y * vx) / length;
```

- Calculate `half` as `root(Short(reach) * Short(reach) - Short(side) * Short(side))`. Do this after the check against `reach`, as now, so that `side` is small.

### 4. Measure, then decide

Run the checks below. Keep the change only if the STE timings are acceptable.

## What to leave alone

- **`Point`:** positions reach 81,920 (320 × 256), which does not fit in 16 bits. Lowering their precision is a separate change that would alter play.
- **`product()`, `quotient()` and `remainder()`:** these take 32-bit unsigned numbers.
- **`root()`, `stride()` and the snake's strike in `foes.cpp`:** each has only one or two calls, so there is little to gain.
- **`src/view`:** its calls are mostly single multiplications for finding addresses.

## Checks

| Check | Pass if |
| --- | --- |
| Desktop tests in a **Debug** build, so that the assertions run | All pass |
| Replay test | `tests/replay.expected` matches without being regenerated |
| `tools/check-falcon.sh`, with Hatari and a ROM | Falcon and STE results match the desktop |
| PROFSTE.PRG and PROFILE.PRG, before and after | No busy scene is clearly slower than the usual variation between runs |

```sh
cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build-debug
ctest --test-dir build-debug --output-on-failure
```

A replay difference means a mistake in this change. Do not update the expected file.

## Results from a prototype

Steps 1 to 3, apart from the new tests, were tried in a scratch copy.

- The game, snake and replay tests passed with assertions on, and the replay matched `tests/replay.expected`. The other tests were not run.
- The forms listed above as errors were rejected by the compiler.
- Library calls and divisions were unchanged. `weapons.cpp` gained one 16-bit multiplication.
- The code grew by 0.6% to 2.4%:

| File | 68000 before | After | 68030 before | After |
| --- | ---: | ---: | ---: | ---: |
| `game.cpp` | 18,563 | 18,681 | 18,233 | 18,353 |
| `foes.cpp` | 7,727 | 7,837 | 7,575 | 7,735 |
| `weapons.cpp` | 4,849 | 4,953 | 4,755 | 4,871 |

Sizes are bytes of code and constants from GCC 13.3 for m68k Linux at `-O2`. The game uses CrossMiNT GCC 15.2, so its figures may differ. Speed has not been measured on either machine.

## Risks

- **Slower code:** the growth probably comes from extra conversions between 16 and 32 bits, and `square()` runs many times per tick. If the STE slows down, look at `square()` first and go back to `times()` there if necessary.
- **Overflow in a division:** `/` looks ordinary, but on a 68000 a result that does not fit in 16 bits is silently wrong. The Debug tests are the main protection.
