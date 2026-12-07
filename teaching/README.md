# Native C++ & Win32 Systems Curriculum

Master syllabus, top-view roadmap, and knowledge index. Grounded in hardware memory architecture, CPU execution models, compiler mechanics, and native Windows OS internals.

---

## Curriculum Roadmap

### Stage 1: C++ From First Principles
- [x] [**01. Compilation Pipeline**](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/teaching/01-cpp-first-principles/01-compilation-pipeline.md) — Preprocessor, translation units, AST, object code, linker symbol resolution.
- [x] [**02. Memory Architecture & Pointers**](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/teaching/01-cpp-first-principles/02-memory-and-pointers.md) — Stack frame, heap address space, virtual memory pages, pointer arithmetic, memory alignment.
- [x] [**03. Data Representation & Types**](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/teaching/01-cpp-first-principles/03-types-and-representation.md) — Primitive byte sizes, endianness, sign extension, UTF-16 wide characters (`wchar_t`), Win32 typedefs.
- [x] [**04. RAII & Deterministic Lifecycles**](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/teaching/01-cpp-first-principles/04-raii-and-lifecycles.md) — Scope-bound object lifecycles, destructors, stack unwinding, resource management without runtime garbage collection.

### Stage 2: Windows System Architecture (Win32)
- [x] [**01. Handles & Kernel Objects**](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/teaching/02-win32-subsystems/01-handles-and-objects.md) — Opaque tokens (`HANDLE`, `HWND`, `HDC`), user-mode vs kernel-mode tables, reference counts.
- [x] [**02. The Message Pump & Event Loop**](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/teaching/02-win32-subsystems/02-message-pump.md) — Thread message queues, blocking syscalls (`GetMessageW`), window procedure dispatch (`WndProc`), 0.0% CPU mechanics.
- [x] [**03. Window Graphics Architecture**](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/teaching/02-win32-subsystems/03-dwm-and-gdi.md) — Desktop Window Manager (DWM) composition, GDI device contexts, frame buffer memory (`BitBlt`), invisible border elimination.
- [x] [**04. Windows Subsystems & Processes**](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/teaching/02-win32-subsystems/04-subsystems-and-dpi.md) — Windows Subsystem (`wWinMain`) vs Console (`main`), process address spaces, PE headers, working set memory trimming.

### Stage 3: FocusSnap Case Study Dissection
- [x] [**01. Entrypoint & Lifecycle**](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/teaching/03-focussnap-anatomy/01-entry-and-lifecycle.md) — Single-instance mutex, hidden window creation, hotkey `MOD_NOREPEAT` dispatch ([`src/main.cpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/main.cpp)).
- [x] [**02. Pixel Extraction Engine**](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/teaching/03-focussnap-anatomy/02-frame-capture.md) — Foreground window filtering, DWM visual boundary extraction, layered `BitBlt` capture ([`src/capture.cpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/capture.cpp)).
- [x] [**03. Clipboard Protocols**](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/teaching/03-focussnap-anatomy/03-clipboard-contracts.md) — Atomic clipboard locking, ownership transfer rules, bitmap duplication ([`src/clipboard.cpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/clipboard.cpp)).
- [x] [**04. Image Encoding & Storage**](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/teaching/03-focussnap-anatomy/04-gdiplus-encoding.md) — GDI+ COM tokens, dynamic PNG CLSID enumeration, Shell desktop resolution ([`src/storage.cpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/storage.cpp)).
- [x] [**05. Shell Tray Integration**](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/teaching/03-focussnap-anatomy/05-shell-tray.md) — `Shell_NotifyIconW`, popup menu dismiss mechanics (`SetForegroundWindow`), Explorer invocation ([`src/tray.cpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/tray.cpp)).

---

## Question & Insight Archive (`teaching/questions/`)

Every question, deep-dive inquiry, and technical tangent raised during lessons is cataloged here:

| ID | Title | Core Subject | File Link |
| :--- | :--- | :--- | :--- |
| **Q001** | What is `#pragma once` and how do header guards work? | Preprocessor & Header Guards | [**Q001-what-is-pragma-once-and-how-do-header-guards-work.md**](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/teaching/questions/Q001-what-is-pragma-once-and-how-do-header-guards-work.md) |
| **Q002** | How does the preprocessor remember state during sequential reading? | Preprocessor State Memory | [**Q002-how-the-preprocessor-remembers-state-during-sequential-reading.md**](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/teaching/questions/Q002-how-the-preprocessor-remembers-state-during-sequential-reading.md) |
| **Q003** | Deep-dive into Phase 4: Linking and Symbol Resolution | Linking & PE Internals | [**Q003-deep-dive-into-phase-4-linking-and-symbol-resolution.md**](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/teaching/questions/Q003-deep-dive-into-phase-4-linking-and-symbol-resolution.md) |
