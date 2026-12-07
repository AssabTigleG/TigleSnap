# 02. Memory Architecture & Pointers

Hardware memory architecture, virtual address spaces, stack frames, heap allocation, and the physical reality of pointers.

---

## The Physical Reality of Memory

At the hardware level, RAM is a contiguous linear array of 8-bit bytes. Each byte has a physical numeric index called a **memory address**.

In a 64-bit architecture (x86-64):
- Memory addresses are 64 bits wide ($8\text{ bytes}$, e.g. `0x00007FF7B123A000`).
- A program does not interact with physical RAM directly; the OS kernel and CPU Memory Management Unit (MMU) provide a **Virtual Address Space** ($128\text{ TB}$ on user-mode 64-bit Windows) split into $4\text{ KB}$ pages.

---

## Process Memory Layout

When Windows runs an executable, its virtual address space is organized into distinct segments:

```
+------------------------------------+ High Address (0x7FFFFFFFFFFF)
| Kernel Space (Inaccessible to User)|
+------------------------------------+
| Stack (Grows Downward ↓)           | Local function variables, return addresses
|                                    |
|              ...                   |
|                                    |
| Heap (Grows Upward ↑)              | Dynamic allocations (malloc, new)
+------------------------------------+
| .bss / .data                       | Uninitialized and initialized global variables
+------------------------------------+
| .rdata                             | Read-only constants, string literals (L"FocusSnap")
+------------------------------------+
| .text                              | Machine code instructions (compiled functions)
+------------------------------------+ Low Address (0x000000000000)
```

---

## The Stack vs. The Heap

### 1. The Stack
- **Mechanism**: Controlled directly by CPU registers (`RSP` = Stack Pointer, `RBP` = Base Pointer). Allocating memory is a single CPU subtraction instruction (`sub rsp, 32`).
- **Lifetime**: Strictly bounded by the lexical scope (`{ ... }`). When execution leaves the scope, `rsp` is restored (`add rsp, 32`).
- **Performance**: Extremely fast (instant pointer adjustment; cache-local in CPU L1/L2 caches).
- **Size Limit**: Default is $1\text{ MB}$ on Windows. Exceeding this causes a stack overflow.

Example from [`src/main.cpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/main.cpp#L99):
```cpp
MSG msg; // Allocated on the stack. Destroyed automatically when wWinMain exits.
```

### 2. The Heap
- **Mechanism**: Dynamic memory managed by the OS Heap Allocator (`ntdll!RtlAllocateHeap`).
- **Lifetime**: Manual. Memory remains allocated until explicitly freed.
- **Performance**: Slower. Requires searching the free-list, acquiring heap locks, and potential fragmentation.
- **Size Limit**: Bounded only by available system virtual memory.

---

## Pointers from First Principles

A **pointer** is simply a variable whose stored value is a numeric memory address pointing to another byte in memory.

### Address-Of Operator (`&`)
Retrieves the memory address of a variable:
```cpp
int x = 42;
int* ptr = &x; // ptr holds the 64-bit address where x resides
```

Memory visualization:
```
Variable Name:   x                     ptr
Address:         0x00000078A1          0x00000078B0
Stored Value:    [ 42 ]                [ 0x00000078A1 ]
Type:            int (4 bytes)         int* (8 bytes)
```

### Dereference Operator (`*`)
Instructs the CPU to read or write the value at the address held by the pointer:
```cpp
*ptr = 99; // CPU writes 99 to address 0x00000078A1 -> x is now 99
```

---

## References (`&`) vs. Pointers (`*`)

In C++, a reference is an alias that is syntactically enforced by the compiler:
1. **Cannot be NULL**: A reference must always bind to valid storage upon initialization.
2. **Cannot be reseated**: Once bound to variable `A`, it cannot be pointed to variable `B`.
3. **No syntax dereferencing**: Accessed directly without `*` or `->`.

```cpp
void ProcessByPointer(CaptureResult* res) {
    if (res != nullptr) { // Must check for null
        res->rect.left = 0;
    }
}

void ProcessByReference(CaptureResult& res) {
    res.rect.left = 0; // Guaranteed non-null by language rules
}
```

---

## Pointer Arithmetic & Memory Alignment

Pointers advance by the byte-size of their underlying type, not by single bytes:
```cpp
int* pInt = (int*)0x1000;
pInt = pInt + 1; // Evaluates to 0x1004 (adds sizeof(int) = 4 bytes)

double* pDbl = (double*)0x1000;
pDbl = pDbl + 1; // Evaluates to 0x1008 (adds sizeof(double) = 8 bytes)
```

### Memory Alignment
CPUs read memory most efficiently at addresses that are multiples of the data size (e.g. 4-byte integers at 4-byte boundaries, 8-byte pointers at 8-byte boundaries).
The compiler inserts **padding bytes** inside structs to maintain this hardware alignment:

```cpp
struct Example {
    char a;      // 1 byte
    // 3 bytes padding inserted by compiler
    int b;       // 4 bytes (aligned to 4-byte boundary)
    double c;    // 8 bytes (aligned to 8-byte boundary)
}; // Total size: 16 bytes (not 1 + 4 + 8 = 13 bytes)
```
