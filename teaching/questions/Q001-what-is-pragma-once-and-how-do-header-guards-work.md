# Q001: What is `#pragma once` and How Do Header Guards Work?

How the preprocessor's text-copying mechanism causes type redefinition errors, and how traditional header guards (`#ifndef`) and modern `#pragma once` prevent them.

---

## 1. What `#include` Actually Does

In native C++, `#include` is not a dynamic module loader or namespace import. It is a **dumb textual copy-and-paste command** executed by the preprocessor before the compiler ever reads the code.

If you have:
```cpp
// math.hpp
int Add(int a, int b);
```
and:
```cpp
// main.cpp
#include "math.hpp"
int main() {}
```

The preprocessor outputs a single flat stream of text (the **Translation Unit**) where `#include "math.hpp"` is physically erased and replaced with the entire text of `math.hpp`:
```cpp
// Translation Unit for main.cpp:
int Add(int a, int b);
int main() {}
```

---

## 2. The Duplicate Inclusion Problem

In real projects, headers include other headers:

```
                  main.cpp
                 /        \
    #include "capture.hpp"  #include "storage.hpp"
           │                     │
           │               #include "capture.hpp"
           ▼                     ▼
      capture.hpp           capture.hpp
```

Suppose [`src/capture.hpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/capture.hpp) contains:
```cpp
struct CaptureResult {
    HBITMAP hBitmap;
    RECT rect;
    bool success;
};
```

### What happens WITHOUT protection:
1. The preprocessor reads `main.cpp`.
2. It hits `#include "capture.hpp"`: Pastes `struct CaptureResult { ... };`.
3. It hits `#include "storage.hpp"`: Opens `storage.hpp`, sees `#include "capture.hpp"`, and pastes `struct CaptureResult { ... };` **a second time**.

The generated plain-text stream sent to the compiler frontend looks like this:
```cpp
// --- Resulting Translation Unit for main.cpp ---
struct CaptureResult {
    HBITMAP hBitmap;
    RECT rect;
    bool success;
};

// ... other declarations ...

struct CaptureResult { // <--- DUPLICATE!
    HBITMAP hBitmap;
    RECT rect;
    bool success;
};
```

### The Compiler Error
The compiler halts with:
```
error C2011: 'FocusSnap::CaptureResult': 'struct' type redefinition
```
In C++, a `struct` or `class` cannot be defined twice in the same scope in a single translation unit.

---

## 3. How Traditional Header Guards Work (Line by Line)

Before `#pragma once` was created, developers solved this using preprocessor macro conditions:

```cpp
#ifndef FOCUSSNAP_CAPTURE_HPP
#define FOCUSSNAP_CAPTURE_HPP

struct CaptureResult {
    // ...
};

#endif // FOCUSSNAP_CAPTURE_HPP
```

### Line-by-Line Mechanics:

1. **`#ifndef FOCUSSNAP_CAPTURE_HPP`** (*"If Not Defined"*):
   - The preprocessor checks its internal macro lookup table: *"Has the macro token `FOCUSSNAP_CAPTURE_HPP` been defined yet in this translation unit?"*
   - **First time reading this file**: It has NOT been defined. The condition is **TRUE**, so the preprocessor enters the block.

2. **`#define FOCUSSNAP_CAPTURE_HPP`**:
   - The preprocessor immediately registers `FOCUSSNAP_CAPTURE_HPP` in its lookup table (like flipping a boolean flag to `true`).

3. **`struct CaptureResult { ... };`**:
   - The preprocessor copies these lines into the translation unit.

4. **`#endif`**:
   - Marks the end of the `#ifndef` conditional block.

### What happens when the file is included a SECOND time:
1. The preprocessor encounters `#include "capture.hpp"` again via `storage.hpp`.
2. It evaluates line 1: `#ifndef FOCUSSNAP_CAPTURE_HPP`.
3. It looks up `FOCUSSNAP_CAPTURE_HPP` in its table. **It is already defined!**
4. The condition evaluates to **FALSE**.
5. The preprocessor **instantly skips everything** until `#endif`.
6. Result: Zero duplicate code is sent to the compiler.

---

## 4. How `#pragma once` Replaces Header Guards

Instead of manually writing 3 lines and inventing a unique macro name for every single header file, modern compilers support:

```cpp
#pragma once
```

- When the preprocessor encounters `#pragma once`, it records the physical file path / inode on disk.
- If any file attempts to `#include` that exact file again in the same translation unit, the preprocessor skips opening the file entirely.

---

## 5. Comparison Summary

| Feature | Header Guards (`#ifndef`) | Modern `#pragma once` |
| :--- | :--- | :--- |
| **How it identifies duplicates** | Arbitrary macro name (`FOCUSSNAP_CAPTURE_HPP`) | Physical file identity on disk |
| **Code footprint** | 3 lines (`#ifndef`, `#define`, `#endif`) | 1 line (`#pragma once`) |
| **Human error risk** | If two files accidentally use the same macro name, one file is silently dropped | Zero risk of naming collisions |
| **Preprocessor speed** | Slower (preprocessor must open and scan every line looking for `#endif`) | Faster (preprocessor never re-opens the file) |
