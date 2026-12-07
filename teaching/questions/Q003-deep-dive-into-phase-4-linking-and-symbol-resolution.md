# Q003: Deep-Dive Into Phase 4: Linking & Symbol Resolution

A thorough hardware and operating-system level breakdown of the 4 stages of linking: Symbol Resolution, Import Libraries, Address Relocation, and PE Header generation.

---

## 1. Symbol Resolution (Name Matching & Mangling)

### The Hardware Reality
A CPU instruction like `call` cannot jump to a name like `"CaptureFocusedWindow"`. CPUs only jump to raw memory addresses (e.g. `0x00007FF7B1201040`).

When [`src/main.cpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/main.cpp) calls `FocusSnap::CaptureFocusedWindow()`, the compiler has only compiled `main.cpp`. It has **no idea** where in RAM that function will live.

### The `.obj` File Symbol Table
In `main.obj`, the compiler emits machine code with a blank placeholder:
```assembly
call 00 00 00 00  ; Placeholder: Linker must fill this in later!
```
It writes an entry into `main.obj`'s **Import Symbol Table**:
> *"I need an external symbol named: `?CaptureFocusedWindow@FocusSnap@@YA?AUCaptureResult@1@XZ`."*

*(This strange string is **C++ Name Mangling**: the compiler encodes the function name, namespace `FocusSnap`, parameters, and return type into a unique text string to support function overloading).*

### What `link.exe` Does
The linker gathers all `.obj` files passed on the command line (`main.obj`, `capture.obj`, `tray.obj`):
1. It inspects the **Export Symbol Table** of `capture.obj`.
2. It sees: *"I have defined `?CaptureFocusedWindow@FocusSnap@@YA...` at offset `0x0400` inside my `.text` section."*
3. It binds the missing call in `main.obj` to the definition in `capture.obj`.

### Common Linker Errors at this Stage:
- **`LNK2019: unresolved external symbol`**: You declared a function in `.hpp` and called it in `main.cpp`, but forgot to compile the `.cpp` file or forgot to write the function body.
- **`LNK2005: symbol already defined`**: Two different `.cpp` files defined a function or variable with the exact same name (violating the One Definition Rule).

---

## 2. Import Libraries (`.lib`) vs. Real DLLs

In [`build.bat`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/build.bat#L27), we passed `user32.lib`, `gdi32.lib`, `dwmapi.lib`.

### What an Import Library Is
`dwmapi.lib` is **NOT** the code for `DwmGetWindowAttribute`. The real code lives inside `C:\Windows\System32\dwmapi.dll`.

An **Import Library** is a tiny lookup catalog:
- It lists every function name exported by that system DLL.
- It contains tiny stub records that tell the linker: *"When this program runs, instruct Windows to dynamically load `dwmapi.dll` and resolve `DwmGetWindowAttribute` from it."*

```
FocusSnap.exe (at build time)       Windows OS (at runtime launch)
+---------------------------+       +-----------------------------+
| Built with:               |       | ntdll!LdrLoadDll:           |
| dwmapi.lib (stub catalog) | ────► | 1. Maps dwmapi.dll to RAM.  |
|                           |       | 2. Patches real addresses   |
+---------------------------+       |    into FocusSnap's IAT.    |
                                    +-----------------------------+
```

Without passing `dwmapi.lib`, the linker would halt with `LNK2019: unresolved external symbol DwmGetWindowAttribute`.

---

## 3. Address Relocation (Patching Machine Code)

When the compiler generates `capture.obj`, it assumes its code starts at offset `0x0000`. When it compiles `main.obj`, it also assumes it starts at `0x0000`.

They cannot both start at `0x0000` in the final executable!

```
Before Linking (Isolated .obj files):
main.obj:    [ main() at 0x0000 ]  --> call [00 00 00 00]
capture.obj: [ CaptureFocusedWindow() at 0x0000 ]

After Linking (Combined contiguous .text section):
Offset 0x1000: main()
Offset 0x1800: CaptureFocusedWindow()
```

### The Relocation Calculation
1. The linker places `main()` at address `0x1000`.
2. It places `CaptureFocusedWindow()` at address `0x1800`.
3. The distance between the `call` instruction (at `0x1050`) and `0x1800` is $+0x7B0$ bytes.
4. **Relocation Patch**: The linker opens the machine code of `main` and overwrites the blank `00 00 00 00` bytes with the calculated offset bytes (`B0 07 00 00`).
5. Now, when the CPU executes the `call` instruction, it lands precisely on the first assembly instruction of `CaptureFocusedWindow()`.

---

## 4. PE Header Generation (Portable Executable)

The final step is packaging the raw machine instructions into the standard Windows binary structure called a **Portable Executable (PE)** file:

```
+------------------------------------------------------------------+
| DOS Header ('MZ') & DOS Stub ("This program cannot be run in DOS")|
+------------------------------------------------------------------+
| PE Signature ('PE\0\0')                                          |
+------------------------------------------------------------------+
| COFF File Header (Machine: x86-64, Number of Sections: 4)        |
+------------------------------------------------------------------+
| Optional Header:                                                 |
| - AddressOfEntryPoint: RVA to wWinMain                           |
| - Subsystem: IMAGE_SUBSYSTEM_WINDOWS_GUI (no console window)     |
| - ImageBase: Preferred virtual memory address (e.g. 0x140000000) |
+------------------------------------------------------------------+
| Section Table & Section Data:                                    |
| - .text   : Compiled CPU instructions (Permissions: Read + Exec) |
| - .rdata  : Constants, strings, Import Address Table (Read Only) |
| - .data   : Global variables (Permissions: Read + Write)         |
+------------------------------------------------------------------+
```

### Why Section Permissions Matter for Security
- **`.text` is marked Read + Execute**: If buggy code tries to write to or modify instructions in `.text`, the CPU hardware throws a page fault / access violation.
- **`.data` is marked Read + Write (No Execute)**: Prevents security exploits. If an attacker injects shellcode into a data buffer, the CPU's Data Execution Prevention (DEP / NX bit) refuses to execute it.
