# maistrie

`maistrie` is a header-only C++17/20 library of data structures, algorithms, arena allocation, and syscall-backed I/O for competitive programming.

## Overview & Usage

The library requires C++17 for basic features, while C++20 is necessary for features using range pipelines and bit manipulation utilities. To compile a program using the library, add the include directory to the compiler flags:

```bash
g++ -std=c++20 -O2 -Iinclude main.cpp -o main
```

Including the umbrella header `<maistrie/maistrie.hpp>` provides access to the entire library. It also supplies optional setup macros for common type aliases, infinity constants, shorthand loops, input and output bindings, and global arena routing. Standalone headers can also be included individually. Note that `maths/bits.hpp`, `maths/ntt.hpp`, and `string/rollingHash.hpp` are standalone files not included by the umbrella header.

```cpp
#include <maistrie/maistrie.hpp>

MAISTRIE_SETUP
MAISTRIE_MAKE_ARENA_GLOBAL

int main() {
    maistrie::arena::ScopedArena _arena;

    int n;
    read(n);

    vll vec(n);
    read(vec);
    vec.sort();
    println(vec);
}
```

## Design Philosophy

Standard library containers zero-initialize memory during allocation and resizing even for trivial types, resulting in wasted cycles when elements are immediately overwritten. The custom vector container avoids this overhead by skipping initialization on trivial types, copying bulk memory when safe, eliding unnecessary destructor loops, and expanding in place when positioned at the active arena tip. Data structures use contiguous layouts such as adjacency structures, row-major matrices, flat prefix trees, iterative segment trees, and 64-byte aligned geometry blocks to maximize cache locality and avoid pointer chasing.

Compile-time dispatch relies on type traits, conditional expressions, and tag dispatching to select optimal algorithms, alongside stateless curried functors for functional composition. Error handling uses assertion preconditions rather than exceptions to minimize binary footprint and avoid runtime overhead. Constructors accept arbitrary container types through range traits and endpoint extractors, while range queries adhere to consistent 0-indexed closed intervals.

## Style & Naming Conventions

Directories map directly to `maistrie::<folder>`, except `maths/` (`maistrie::mathematics`), `utils/` (`maistrie::utility`), `core/arena.hpp` (`maistrie::arena`), and `core/ops.hpp` (`maistrie::core::operations`). Header filenames use `camelCase.hpp` (capitalizing proper nouns). Types and template parameters use full-word `PascalCase` rather than single letters (such as `Type` or `WeightType`), while functions and variables use `camelCase`. Private backing fields append `Value` so they do not collide with public accessors. Types are declared as `class` with explicit `public:` and `private:` sections rather than `struct` (aside from SFINAE traits). Configuration macros use the `MAISTRIE_` prefix, while contest loop and debug shorthands in `maistrie.hpp` use a leading `_`. Formatting is defined in `include/.clang-format` (LLVM base, 4-space indentation including inside namespaces, preprocessor directives indented before `#`, 100-column limit, and trailing `//` comments when preserving vertical parameter alignment).

## Arena Allocator & Fast I/O

### Arena Allocator
The arena allocator manages memory through a linked list of heap memory chunks starting at 1 MiB and doubling geometrically. The hot allocation path performs inline 16-byte aligned bump pointer arithmetic, while chunk traversal and allocation are pushed out of line to keep the fast path compact. Scoped lifetime management rewinds the bump pointer to the first chunk on scope exit so allocated chunks are reused across scopes without freeing individual allocations. 

Global memory allocation redirection overrides standard new and delete operators. While the arena is active, delete operations are immediate no-ops. Once inactive, delete checks a tracked address span to reject normal heap pointers in O(1) time before traversing chunks, preventing invalid deallocations when static or outer-scope objects destroy arena-backed buffers after scope exit. Additionally, the custom vector detects when its storage sits at the active tip of the arena and extends capacity in place without reallocating or copying.

### Fast I/O
The I/O subsystem bypasses standard streams using direct operating system file-descriptor reads and writes backed by 128 KiB input and output buffers. Tight loops cache buffer pointers in local variables to avoid aliasing reloads. Pending output is automatically flushed before refilling the input buffer so interactive problems work without manual flushes. Integers are parsed in an unguarded loop whenever at least 32 bytes remain in the buffer, and strings are scanned in contiguous slices. 64-bit integers are formatted by peeling 9-digit (10⁹) blocks so inner digit extraction uses 32-bit unsigned division paired with a 200-byte two-digit lookup table.

## Implementation Index

### Core (`maistrie::core`, `maistrie::arena`, `maistrie::core::operations`)
| Header | Description |
| :--- | :--- |
| `maistrie.hpp` | Umbrella header pulling in standard library modules, type aliases, setup macros, and I/O bindings |
| `core/arena.hpp` | Linear bump memory allocator and global new/delete operator overrides |
| `core/fastVector.hpp` | Contiguous vector container with uninitialized trivial storage and arena in-place growth (O(1) amortized push) |
| `core/iterator.hpp` | Lazy collection view adapters and eager consumers |
| `core/ops.hpp` | Stateless curried functional operators, 32-bit Barrett modular reduction, and epsilon comparison helpers |

### I/O (`maistrie::io`)
| Header | Description |
| :--- | :--- |
| `io/io.hpp` | Buffered operating system syscall input and output streams with 128 KiB buffers |

### Containers (`maistrie::container`)
| Header | Description |
| :--- | :--- |
| `container/circularBuffer.hpp` | Dynamically resizing ring buffer supporting radix sorting (O(1) amortized push/pop) |
| `container/hashMap.hpp` | Open-addressed linear probing hash map using randomized hashing (O(1) average lookup) |
| `container/priorityQueue.hpp` | Binary heap priority queue (O(log n) push and pop) |

### Data Structures (`maistrie::ds`)
| Header | Description |
| :--- | :--- |
| `ds/cartesianTree.hpp` | Cartesian tree constructed in O(n) time using a monotonic stack |
| `ds/compressedSparseRow.hpp` | Compressed sparse row static graph adjacency structure (O(v + e) space) |
| `ds/compressor.hpp` | Coordinate compression utility for discrete index mapping (O(n log n)) |
| `ds/disjointSetUnion.hpp` | Disjoint set union structure with path compression and size-based union (O(α(n)) per operation) |
| `ds/fenwickTree.hpp` | Binary indexed tree supporting O(n) range construction, prefix queries, set updates, and O(log n) binary lifting search |
| `ds/lazySegmentTree.hpp` | Range update and range query segment tree with lazy propagation (O(log n)) |
| `ds/monotonicStack.hpp` | Run-length encoded monotonic stack maintaining running sums (O(1) amortized push) |
| `ds/range.hpp` | Container range trait helper |
| `ds/segmentTree.hpp` | Iterative bottom-up segment tree for non-commutative monoids (O(log n)) |
| `ds/sparseTable.hpp` | Static range query structure for idempotent operations (O(n log n) build, O(1) query) |
| `ds/trie.hpp` | Flat prefix tree tracking word and prefix occurrence counts (O(length)) |

### Dynamic Programming (`maistrie::dp`)
| Header | Description |
| :--- | :--- |
| `dp/knapsack.hpp` | Knapsack solvers including zero-one, unbounded, and binary-split bounded variations |
| `dp/lcs.hpp` | Longest common subsequence algorithms with O(m) rolling space optimization and path reconstruction |
| `dp/lis.hpp` | Longest increasing subsequence algorithm with custom comparators (O(n log n)) |
| `dp/sos.hpp` | Fast sum over subsets and supersets zeta transforms (O(b · 2ᵇ)) |

### Mathematics (`maistrie::mathematics`)
| Header | Description |
| :--- | :--- |
| `maths/bits.hpp` | Bit manipulation utilities and bitmask operations |
| `maths/fft.hpp` | Fast Fourier transform for polynomial multiplication (O(n log n)) |
| `maths/linearSieve.hpp` | O(n) odd-only prime sieve with O(log n) prime factorization |
| `maths/matrix.hpp` | Row-major matrix operations, linear equation solving, and Bareiss determinants (O(n³) operations) |
| `maths/mint.hpp` | Modular arithmetic wrapper with branchless reduction |
| `maths/ntt.hpp` | Number theoretic transform for modular polynomial arithmetic (O(n log n)) |
| `maths/sieve.hpp` | Sieve of Eratosthenes prime generation |

### Geometry (`maistrie::geometry`)
| Header | Description |
| :--- | :--- |
| `geometry/aosoa.hpp` | Cache-aligned 64-byte array-of-structures-of-arrays layout for SIMD processing |
| `geometry/line.hpp` | Implicit 2D line primitives (ax + by + c = 0) |
| `geometry/point.hpp` | 2D point vector arithmetic and distance calculations |

### Search & Graphs (`maistrie::search`)
| Header | Description |
| :--- | :--- |
| `search/dijkstra.hpp` | Single and multi-source shortest path algorithms with path reconstruction (O((v + e) log v)) |
| `search/edgeEndpoint.hpp` | Graph edge endpoint lookup helper |
| `search/graphBFS.hpp` | Graph breadth-first search traversal with path recording (O(v + e)) |
| `search/graphDFS.hpp` | Graph depth-first search traversal with timing and path recording (O(v + e)) |
| `search/stronglyConnected.hpp` | Tarjan strongly connected components and condensation graph construction (O(v + e)) |
| `search/topologicalSort.hpp` | Kahn topological sorting algorithm for directed acyclic graphs (O(v + e)) |
| `search/treeBFS.hpp` | Tree breadth-first search traversal (O(v)) |
| `search/treeDFS.hpp` | Tree depth-first search with Euler tour times and ancestor queries (O(v)) |

### Strings (`maistrie::string`)
| Header | Description |
| :--- | :--- |
| `string/KnuthMorrisPratt.hpp` | Knuth-Morris-Pratt pattern matching with stateful streaming support (O(n + m)) |
| `string/rollingHash.hpp` | Randomized double polynomial rolling hash (O(1) query) |
| `string/zAlgorithm.hpp` | Z-algorithm linear string matching (O(n + m)) |

### Utilities (`maistrie::utility`)
| Header | Description |
| :--- | :--- |
| `utils/fixPoint.hpp` | Y-combinator utility for recursive lambdas |
| `utils/utils.hpp` | Binary search lower and upper bound index helpers |
