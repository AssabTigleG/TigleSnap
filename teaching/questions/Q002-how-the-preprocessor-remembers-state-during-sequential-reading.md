# Q002: How Does the Preprocessor Remember State During Sequential Reading?

How the preprocessor maintains an in-memory lookup table to detect duplicate includes during top-to-bottom execution.

---

## The Key Insight: The Preprocessor Has In-Memory State

The preprocessor is not just a static text reader. It is an active program running on your CPU that maintains an **internal hash table / state dictionary in RAM** while reading through your files line-by-line.

```
CPU Memory (Preprocessor State Table):
┌──────────────────────────────┬────────┐
│ Macro Symbol / File Path     │ State  │
├──────────────────────────────┼────────┤
│ FOCUSSNAP_CAPTURE_HPP        │ TRUE   │  <-- Stored in RAM
│ C:\...\src\capture.hpp       │ SEEN   │  <-- Stored in RAM
└──────────────────────────────┴────────┘
```

---

## Step-by-Step Execution Trace

Watch what happens to the preprocessor's file cursor and RAM table as it processes `main.cpp`:

```
main.cpp
  ├── Line 1: #include "capture.hpp"
  └── Line 2: #include "storage.hpp" (which contains #include "capture.hpp")
```

---

### Step 1: Preprocessor reads Line 1 of `main.cpp`
- Sees: `#include "capture.hpp"`.
- Pauses reading `main.cpp`.
- Opens `capture.hpp` from disk.

### Step 2: Reads the top of `capture.hpp`
- **Case A (`#ifndef FOCUSSNAP_CAPTURE_HPP`)**:
  - Checks internal RAM table: *"Is `FOCUSSNAP_CAPTURE_HPP` in my table?"* $\rightarrow$ **NO**.
  - Reads next line: `#define FOCUSSNAP_CAPTURE_HPP`.
  - **Writes into RAM table**: `table["FOCUSSNAP_CAPTURE_HPP"] = true`.
- **Case B (`#pragma once`)**:
  - Checks internal RAM table: *"Have I seen `capture.hpp` before?"* $\rightarrow$ **NO**.
  - **Writes into RAM table**: `seen_files["capture.hpp"] = true`.

### Step 3: Copies file contents & finishes `capture.hpp`
- Preprocessor copies `struct CaptureResult { ... };` into the output text.
- Closes `capture.hpp`.
- Resumes reading `main.cpp`.

---

### Step 4: Preprocessor reads Line 2 of `main.cpp`
- Sees: `#include "storage.hpp"`.
- Pauses reading `main.cpp`.
- Opens `storage.hpp`.

### Step 5: Inside `storage.hpp`, it encounters `#include "capture.hpp"`
- Pauses reading `storage.hpp`.
- Opens `capture.hpp` **a second time**.
- Reads Line 1:
  - **Case A (`#ifndef FOCUSSNAP_CAPTURE_HPP`)**:
    - Checks internal RAM table: *"Is `FOCUSSNAP_CAPTURE_HPP` in my table?"*
    - **YES!** It was stored back in Step 2.
    - Because the macro is already defined, `#ifndef` evaluates to **FALSE**.
    - The preprocessor skips every line directly to `#endif` at the bottom of the file.
  - **Case B (`#pragma once`)**:
    - Checks internal RAM table: *"Have I seen `capture.hpp` before?"*
    - **YES!** It was logged in Step 2.
    - The preprocessor closes `capture.hpp` immediately without reading another line.

### Step 6: Resumes `storage.hpp`
- No duplicate code was copied.
- Finishes `storage.hpp`, closes it.
- Resumes and finishes `main.cpp`.

---

## Summary

The preprocessor moves sequentially, but it has **memory**:
1. When it hits the guard the **first time**, it writes a flag into its RAM table and copies the code.
2. When it hits the guard the **second time**, it checks the flag in RAM, sees it already exists, and jumps to the end of the file.
