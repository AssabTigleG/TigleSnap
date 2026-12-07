# 03. Data Representation & Types

How the CPU and Windows OS represent bits, integers, characters, and memory structures under the x86-64 LLP64 model.

---

## The Windows LLP64 Data Model

Unlike Linux/macOS (which use LP64 where `long` is 64-bit), 64-bit Windows uses the **LLP64 model** for backwards compatibility with 32-bit Win32 APIs:

| C++ Type | Bytes | Bits | Value Range / Representation |
| :--- | :--- | :--- | :--- |
| `bool` | 1 | 8 | `0` (false) or `1` (true) |
| `char` | 1 | 8 | $-128$ to $127$ (ASCII / UTF-8 code unit) |
| `short` | 2 | 16 | $-32,768$ to $32,767$ |
| `int` | 4 | 32 | $-2,147,483,648$ to $2,147,483,647$ |
| `long` | **4** | **32** | Identical to `int` on 64-bit Windows |
| `long long` | 8 | 64 | $-9 \times 10^{18}$ to $9 \times 10^{18}$ |
| `float` | 4 | 32 | IEEE 754 single precision floating point |
| `double` | 8 | 64 | IEEE 754 double precision floating point |
| **All Pointers** (`T*`) | **8** | **64** | Direct 64-bit virtual memory address |

---

## Two's Complement Integer Representation

CPUs represent signed integers using **Two's Complement**:
- The most significant bit (MSB) acts as the sign bit (`0` = positive, `1` = negative).
- To negate a number: invert all bits (`~x`) and add `1`.
- Avoids negative zero (`-0`) and allows the same hardware ALU adder circuitry to perform both addition and subtraction.

---

## Character Encodings: `char` vs. `wchar_t`

Windows internally uses **UTF-16** for all native system APIs, filenames, registry keys, and window titles.

```
ASCII / UTF-8:   'A' -> 0x41                         (1 byte in char)
UTF-16 Little:   L'A' -> 0x41 0x00                   (2 bytes in wchar_t)
Wide String:     L"FocusSnap" -> 0x46 0x00 0x6F 0x00 ...
```

### Why FocusSnap Uses `wchar_t` & `std::wstring`
In [`src/main.cpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/main.cpp#L12):
```cpp
constexpr wchar_t CLASS_NAME[] = L"FocusSnapMessageWindowClass";
```
- The `L` prefix indicates a 16-bit wide character string literal.
- Win32 functions ending in `W` (e.g., `CreateWindowExW`, `RegisterHotKey`, `Shell_NotifyIconW`) accept `wchar_t*` directly, avoiding runtime ASCII-to-UTF16 conversions.
- Functions ending in `A` (e.g. `CreateWindowExA`) are legacy wrappers that allocate memory, convert ASCII to UTF-16, call the `W` version, and convert results back. Always use `W` APIs.

---

## Win32 Type Definitions Demystified

Windows headers define dozens of historical type aliases in `<windows.h>`. They are simple typedefs mapping to standard primitives:

| Win32 Type | Underlying C++ Type | Size | Meaning |
| :--- | :--- | :--- | :--- |
| `BOOL` | `int` | 4 bytes | Win32 boolean (`TRUE` = 1, `FALSE` = 0). Not C++ `bool`! |
| `BYTE` | `unsigned char` | 1 byte | Single 8-bit octet |
| `WORD` | `unsigned short` | 2 bytes | 16-bit word |
| `DWORD` | `unsigned long` | 4 bytes | 32-bit double word |
| `UINT` | `unsigned int` | 4 bytes | Unsigned 32-bit integer |
| `LONG_PTR` | `__int64` | 8 bytes | Signed integer that scales with pointer size |
| `UINT_PTR` | `unsigned __int64` | 8 bytes | Unsigned integer that scales with pointer size |
| `WPARAM` | `UINT_PTR` | 8 bytes | Word Parameter passed in window message loop |
| `LPARAM` | `LONG_PTR` | 8 bytes | Long Parameter passed in window message loop |
| `LPWSTR` | `wchar_t*` | 8 bytes | Long Pointer to Wide String (mutable) |
| `LPCWSTR` | `const wchar_t*` | 8 bytes | Long Pointer to Constant Wide String (immutable) |
