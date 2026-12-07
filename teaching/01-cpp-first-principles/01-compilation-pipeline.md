# 01. The Native Compilation Pipeline

Understanding how plain-text C++ source code is converted into binary x86-64 machine instructions executed directly by the CPU.

---

## The 4 Pipeline Phases

When you execute [`build.bat`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/build.bat), the toolchain (`cl.exe` and `link.exe`) executes four distinct stages in sequence:

```
[.hpp / .cpp Files]
        │
        ▼ (Phase 1: Preprocessor)
[Translation Units (Expanded Plain Text)]
        │
        ▼ (Phase 2: Compiler Frontend & Optimizer)
[Intermediate Representation (IR)]
        │
        ▼ (Phase 3: Assembler / Code Generator)
[.obj Files (COFF Machine Code with Unresolved Symbols)]
        │
        ▼ (Phase 4: Linker + .lib Import Libraries)
[.exe (Portable Executable Binary)]
```

---

### Phase 1: Preprocessing

The preprocessor is a text-replacement engine that runs before any syntax validation or compilation.

- **`#include <header>` or `#include "file.hpp"`**: Literally copies and pastes the entire contents of the target file into the current file at that exact line.
- **`#define NAME VALUE`**: Replaces every subsequent token `NAME` with `VALUE`.
- **`#pragma once`**: An instruction telling the preprocessor: *"If you have already pasted this file into this specific translation unit, skip it."* Without this, including `capture.hpp` in multiple files would cause duplicate declarations.
- **Output**: A **Translation Unit** (TU). Each `.cpp` file, along with all headers recursively pasted into it, forms exactly one standalone translation unit.

---

### Phase 2: Compilation (Syntax to Intermediate Representation)

The compiler frontend parses the translation unit:
1. **Lexical Analysis (Tokenizing)**: Breaks text into language tokens (`int`, `while`, identifiers, operators).
2. **Parsing & Abstract Syntax Tree (AST)**: Validates grammar and builds a hierarchical tree representing expressions, control flows, and types.
3. **Semantic Analysis & Type Checking**: Enforces C++ type safety, const correctness, and template instantiation.
4. **Optimization (`/O2` or `/O1`)**: Rewrites code into an optimized Intermediate Representation (IR). Functions are inlined, dead code is stripped, and arithmetic expressions are vectorized.

---

### Phase 3: Assembly & Code Generation

The compiler backend converts the optimized IR into binary CPU instructions for the target architecture (x86-64):
- Translates operations into assembly instructions (`mov`, `call`, `jmp`, `test`, `lea`).
- Generates a **COFF (Common Object File Format) `.obj` file** for each `.cpp` file (e.g., `main.obj`, `capture.obj`, `tray.obj`).
- **Unresolved Symbols**: If `main.cpp` calls `CaptureFocusedWindow()`, `main.obj` does not know the actual memory address of that function. It leaves an entry in its **Symbol Import Table** stating: *"I need a function named `?CaptureFocusedWindow@FocusSnap@@YA?AUCaptureResult@1@XZ`. Fill in the address later."*

---

### Phase 4: Linking (Symbol Resolution)

The linker (`link.exe`) stitches all `.obj` files and `.lib` library files together into a final `.exe`:
1. **Symbol Resolution**: It matches every unresolved external symbol call in `main.obj` to the matching symbol definition in `capture.obj`.
2. **Import Libraries (`.lib`)**:
   - In [`build.bat`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/build.bat), we passed `user32.lib`, `gdi32.lib`, `dwmapi.lib`.
   - These are **Import Libraries**. They do not contain the actual function code; they contain pointers to the dynamic system DLLs (`user32.dll`, etc.) that Windows maps into memory at runtime.
3. **Address Relocation**: The linker calculates relative jumps and call offsets so every instruction points to valid memory.
4. **PE Header Generation**: Packages the code sections (`.text`), read-only constants (`.rdata`), and global data (`.data`) into a Windows **Portable Executable (PE)** file.

---

## Declarations vs. Definitions (The One Definition Rule)

C++ strictly separates **what exists** from **how it works**:

| Concept | What it is | Where it lives | Example |
| :--- | :--- | :--- | :--- |
| **Declaration** | Informs the compiler that a symbol (function, variable, struct) exists and defines its signature. | Header files ([`.hpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/capture.hpp)) | `CaptureResult CaptureFocusedWindow();` |
| **Definition** | Allocates physical memory or provides the actual body of machine instructions. | Source files ([`.cpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/capture.cpp)) | `CaptureResult CaptureFocusedWindow() { ... }` |

> **The One Definition Rule (ODR)**: A symbol can be declared unlimited times across different translation units, but can have **exactly one definition** in the entire linked executable. Violating this produces linker error `LNK2005` (symbol already defined).

---

## Connecting Theory to FocusSnap

Look at [`build.bat`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/build.bat#L24-L27):

```bat
cl.exe /nologo /O1 /GL /Gy /W4 /EHsc /permissive- /utf-8 /std:c++20 /DUNICODE /D_UNICODE ^
    src\main.cpp src\capture.cpp src\clipboard.cpp src\storage.cpp src\tray.cpp ^
    /link /SUBSYSTEM:WINDOWS /LTCG /OPT:REF /OPT:ICF /OUT:bin\FocusSnap.exe ^
    user32.lib gdi32.lib dwmapi.lib shell32.lib gdiplus.lib ole32.lib
```

- **`cl.exe [source files]`**: Compiles each `.cpp` into an `.obj` translation unit.
- **`/DUNICODE /D_UNICODE`**: Preprocessor flags defining macros that configure Windows headers for 16-bit wide characters (`wchar_t`).
- **`/SUBSYSTEM:WINDOWS`**: Instructs the linker that the PE entrypoint is `wWinMain` rather than console `main`, preventing a terminal window from opening.
- **`/OPT:REF /OPT:ICF`**: Instructs the linker to eliminate unused functions and merge identical code sections, minimizing the binary footprint.
