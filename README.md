# custom-vector (`cv::Vector<T>`)

A production-oriented, header-only C++20 dynamic array (`std::vector` equivalent) engineered from scratch to demonstrate low-level memory management, explicit object lifetime control, strong exception safety, Rule of Five move semantics, and standard library compatibility.

---

## Motivation & Engineering Goals

Standard library containers hide critical systems-level mechanics behind high-level abstractions. This project implements `cv::Vector<T>` without relying on `std::vector` or `new T[]` in order to showcase:

* **Decoupled Allocation and Construction:** Managing raw, properly aligned heap bytes independently from C++ object construction and destruction.
* **Exception-Safe Resource Management:** Maintaining class invariants and preventing memory or object leaks when element constructors throw mid-operation.
* **Zero-Overhead Move & Forwarding Semantics:** Supporting move-only types (`std::unique_ptr`, file handles) and in-place variadic construction (`emplace_back`) without unnecessary copies or temporaries.
* **Sanitizer-Verified Correctness:** Compiling under strict warning flags (`-Wall -Wextra -Wpedantic -Werror`) and verifying every execution path under AddressSanitizer (ASan) and UndefinedBehaviorSanitizer (UBSan).

---

## Deep Dive: Key Architectural Decisions

### 1. Separation of Raw Storage and Object Lifetimes
Using `new T[capacity]` forces every slot in the buffer to be default-constructed immediately—which wastes CPU cycles on unused capacity and fails to compile for types without a default constructor (`T() = delete`).

Instead, `cv::Vector<T>` separates memory allocation from object lifetime:
* **Allocation (`allocate` / `deallocate`):** Requests raw, uninitialized bytes via `::operator new(cap * sizeof(T), std::align_val_t{alignof(T)})` and releases them with sized, aligned `::operator delete`, supporting over-aligned types (`alignas(64)`) safely.
* **Construction (`std::construct_at`):** Constructs `T` instances directly into raw slots (`data_ + size_`) on demand during `push_back`, `emplace_back`, and reallocations.
* **Destruction (`std::destroy_at`):** Explicitly invokes destructors on active elements (`0` to `size_ - 1`) during `pop_back()`, `clear()`, `reallocate()`, and `~Vector()` while leaving underlying raw capacity intact until deallocation.

### 2. Strong Exception Safety & `std::move_if_noexcept`
When `size_ == capacity_`, `reallocate(new_cap)` allocates a fresh buffer (doubling capacity geometrically for amortized $O(1)$ growth) and transfers existing elements:
* **Conditional Move vs. Copy:** `std::move_if_noexcept(data_[i])` moves elements when `T` has a `noexcept` move constructor, and falls back to copying when `T`'s move constructor might throw. This prevents half-moved, corrupted source elements if an exception occurs mid-loop.
* **Transactional Rollback:** Element construction inside `reallocate()`, the copy constructor, and the `std::initializer_list` constructor is wrapped in a `try / catch (...)` block. If constructing element $k$ throws, elements `0 .. k-1` in the new buffer are destroyed via `std::destroy_at` and the new buffer is freed before rethrowing—leaving the original vector completely untouched.

### 3. Rule of Five & Unified Copy-and-Swap Assignment
Because `cv::Vector<T>` directly owns a raw heap pointer (`data_`), all five special member functions are explicitly implemented:
* **Destructor (`~Vector() noexcept`):** Destroys live elements first, then deallocates raw storage.
* **Copy Constructor (`Vector(const Vector&)`):** Allocates exact capacity (`other.size_`) and performs an exception-safe deep copy.
* **Move Constructor (`Vector(Vector&&) noexcept`):** Transfers `data_`, `size_`, and `capacity_` in $O(1)$ using `std::exchange`, leaving the moved-from source in a valid empty state (`nullptr`, `0`, `0`).
* **Copy-and-Swap Assignment (`operator=(Vector other) noexcept`):** Accepts `other` by value—invoking the copy constructor for lvalues and the `noexcept` move constructor for rvalues—then swaps internals in $O(1)$ via `swap(other)`. Old resources are deterministically cleaned up when `other` exits scope, and self-assignment (`v = v`) is handled safely without branching.

### 4. Variadic Perfect Forwarding (`emplace_back`)
`emplace_back(Args&&... args)` forwards arbitrary constructor arguments directly into `std::construct_at(data_ + size_, std::forward<Args>(args)...)` and returns `T&` (matching C++17 `std::vector::emplace_back`), eliminating temporary stack objects and supporting non-copyable, non-movable types.

### 5. Contiguous Iterators & STL Interoperability
Because elements reside in contiguous memory, `iterator` (`T*`) and `const_iterator` (`const T*`) satisfy C++20 `std::contiguous_iterator` requirements. Exposing `begin()`, `end()`, `cbegin()`, and `cend()` allows `cv::Vector<T>` to work out of the box with range-based `for` loops, `std::span`, and `<algorithm>` functions (`std::sort`, `std::accumulate`, `std::equal`).

---

## API Overview

| Category | Methods |
| :--- | :--- |
| **Constructors & Assignment** | `Vector()`, `Vector(std::initializer_list<T>)`, `Vector(const Vector&)`, `Vector(Vector&&) noexcept`, `operator=(Vector) noexcept`, `~Vector() noexcept` |
| **Element Access** | `operator[]`, `at()` (bounds-checked), `front()`, `back()`, `data()` |
| **Modifiers** | `push_back(const T&)`, `push_back(T&&)`, `emplace_back(Args&&...)`, `pop_back()`, `clear()`, `swap()` |
| **Capacity** | `size()`, `capacity()`, `empty()`, `reserve()`, `shrink_to_fit()` |
| **Iterators & Comparison** | `begin()`, `end()`, `cbegin()`, `cend()`, `operator==`, `operator!=` (C++20 defaulted/rewritten) |

---

## Complexity & Exception Guarantees

| Operation | Time Complexity | Exception Guarantee |
| :--- | :--- | :--- |
| `push_back` / `emplace_back` | Amortized $O(1)$ | Strong (when `T` is copyable or nothrow-movable) |
| `pop_back` / `clear` | $O(1)$ / $O(N)$ | No-throw (`noexcept`) |
| `operator[]` / `front` / `back` / `data` | $O(1)$ | No-throw (`noexcept`) |
| `at(index)` | $O(1)$ | Strong (throws `std::out_of_range`) |
| `reserve` / `shrink_to_fit` | $O(N)$ | Strong (when `T` is copyable or nothrow-movable) |
| Move constructor / `swap` | $O(1)$ | No-throw (`noexcept`) |
| Copy constructor / `initializer_list` | $O(N)$ | Strong (rolls back partial constructions on throw) |

---

## Project Structure

```text
custom-vector/
├── .devcontainer/
│   └── devcontainer.json       # C++20 / CMake / Ninja Codespaces container config
├── include/
│   └── custom_vector/
│       └── vector.hpp          # Header-only cv::Vector<T> implementation
├── tests/
│   └── vector_test.cpp         # GoogleTest unit suite (lifetimes, move-only, bounds, STL)
├── CMakeLists.txt              # CMake 3.20+ with -Werror and ASan/UBSan in Debug builds
└── README.md                   # Architectural documentation and build guide
```

---

## Build & Run Tests

Debug builds enable strict compiler diagnostics (`-Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow`) alongside `-fsanitize=address,undefined` to verify zero memory leaks, zero out-of-bounds reads/writes, and zero undefined behavior across the GoogleTest suite.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

---

## Usage Example

```cpp
#include <algorithm>
#include <string>
#include "custom_vector/vector.hpp"

struct Task {
    int priority;
    std::string label;
    Task(int p, std::string l) : priority(p), label(std::move(l)) {}
};

int main() {
    cv::Vector<Task> tasks;
    tasks.reserve(4);
    tasks.emplace_back(2, "Write unit tests");
    tasks.emplace_back(1, "Implement Rule of Five");

    std::sort(tasks.begin(), tasks.end(), [](const Task& a, const Task& b) {
        return a.priority < b.priority;
    });

    return tasks.at(0).priority; // 1
}
```