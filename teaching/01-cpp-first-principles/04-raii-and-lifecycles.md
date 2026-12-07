# 04. RAII & Deterministic Lifecycles

Deterministic resource management, destructors, stack unwinding, and eliminating leaks without a garbage collector.

---

## Why C++ Has No Garbage Collector

In managed runtimes, a background thread periodically halts or scans application memory to mark and sweep unreferenced objects. This introduces:
1. **Non-deterministic cleanup**: You never know the exact millisecond memory or file handles will be released.
2. **CPU and memory overhead**: Continuous background scanning and larger heap requirements.

C++ uses **RAII (Resource Acquisition Is Initialization)**:
- Resources (heap memory, file handles, device contexts, mutexes) are bound to the lifetime of a **stack object**.
- **Acquisition**: Happens in the constructor (`ClassName()`).
- **Release**: Guaranteed in the destructor (`~ClassName()`), called automatically by the CPU the exact moment execution leaves the enclosing `{ ... }` scope.

---

## Mechanics of a Destructor

When a function executes, the CPU moves the stack pointer (`RSP`). When the function returns or leaves a block, the compiler generates instructions to invoke destructors in reverse order of construction:

```cpp
{
    FileResource file("test.txt"); // Constructor opens file handle
    // ... do work ...
} // <-- Destructor called immediately here. File closed.
```

No matter how execution leaves the block (via `return`, `break`, or an exception), the destructor is guaranteed to execute. This is called **stack unwinding**.

---

## The Win32 Resource Problem

Win32 is a C API created before C++ RAII became standard. Win32 functions require manual cleanup pairs:

| Allocation / Acquisition | Required Cleanup | Consequence of Missing Cleanup |
| :--- | :--- | :--- |
| `CreateMutexW` / `CreateFileW` | `CloseHandle(h)` | Kernel handle leak |
| `GetDC(hwnd)` | `ReleaseDC(hwnd, hdc)` | GDI handle exhaustion (crashes system UI) |
| `CreateCompatibleDC(hdc)` | `DeleteDC(hdcMem)` | GDI memory leak |
| `CreateCompatibleBitmap(...)` | `DeleteObject(hbm)` | Video/RAM leak |
| `OpenClipboard(hwnd)` | `CloseClipboard()` | Locks clipboard system-wide |

In [`src/capture.cpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/capture.cpp#L48-L62), notice how every acquired DC and bitmap must be explicitly released:

```cpp
HDC hdcScreen = GetDC(NULL);
HDC hdcMem = CreateCompatibleDC(hdcScreen);
HBITMAP hbm = CreateCompatibleBitmap(hdcScreen, width, height);

// If an early return occurs here without cleanup, resources leak permanently!

DeleteDC(hdcMem);
ReleaseDC(NULL, hdcScreen);
```

---

## RAII Wrappers for Win32 Handles

To guarantee safety, native C++ wraps raw Win32 handles in lightweight RAII classes with zero runtime overhead:

```cpp
class ScopedDC {
public:
    ScopedDC(HWND hwnd) : m_hwnd(hwnd), m_hdc(GetDC(hwnd)) {}
    ~ScopedDC() {
        if (m_hdc) {
            ReleaseDC(m_hwnd, m_hdc);
        }
    }

    HDC get() const { return m_hdc; }

    // Prevent copying to prevent double-free
    ScopedDC(const ScopedDC&) = delete;
    ScopedDC& operator=(const ScopedDC&) = delete;

private:
    HWND m_hwnd;
    HDC  m_hdc;
};
```

When `ScopedDC` is declared on the stack:
```cpp
{
    ScopedDC screenDC(NULL);
    // Use screenDC.get() ...
} // Compiler automatically emits call to ReleaseDC. Leaks are physically impossible.
```

---

## Modern Standard Smart Pointers

For heap memory, the C++ Standard Library provides two built-in RAII templates in `<memory>`:

### 1. `std::unique_ptr<T>` (Zero Overhead)
- Represents **exclusive ownership**. Exactly one pointer owns the heap memory.
- Cannot be copied; can only be moved (`std::move`).
- Destructor automatically invokes `delete`.

### 2. `std::shared_ptr<T>` (Reference Counted)
- Represents **shared ownership**.
- Maintains an atomic reference counter in memory.
- Destructor decrements the counter; frees memory only when counter reaches zero.
