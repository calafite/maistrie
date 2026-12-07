# maistrie

`maistrie` is a header-only C++17/20 library of data structures, algorithms, arena allocation, and syscall-backed I/O for competitive programming.

## Overview & Usage

The library requires C++17 for basic features, while C++20 is necessary for features using range pipelines and bit manipulation utilities. To compile a program using the library, add the include directory to the compiler flags:

```bash
g++ -std=c++20 -O2 -Iinclude main.cpp -o main
```

Including the umbrella header `<maistrie/maistrie.hpp>` provides access to the entire library. It also supplies optional setup macros for common type aliases, infinity constants, shorthand loops, input and output bindings, and global arena routing. Standalone headers can also be included individually.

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

Compile-time dispatch relies on type traits, conditional expressions, and tag dispatching to select optimal algorithms, alongside stateless curried functors for functional composition. Error handling uses assertion preconditions rather than exceptions to minimize binary footprint and avoid runtime overhead; these assertions are disabled by default for zero release overhead and can be enabled by defining `MAISTRIE_DEBUG`. Constructors accept arbitrary container types through range traits and endpoint extractors, while range queries adhere to consistent 0-indexed closed intervals.

## Style & Naming Conventions

Directories map directly to `maistrie::<folder>`, except `maths/` (`maistrie::mathematics`), `utils/` (`maistrie::utility`), `core/arena.hpp` (`maistrie::arena`), and `core/ops.hpp` (`maistrie::core::operations`). Header filenames use `camelCase.hpp` (capitalizing proper nouns). Types and template parameters use full-word `PascalCase` rather than single letters (such as `Type` or `WeightType`), while functions and variables use `camelCase`. Private backing fields append `Value` so they do not collide with public accessors. All project types, including SFINAE traits, are declared as `class` with an explicit leading access section rather than `struct`. Configuration macros use the `MAISTRIE_` prefix, while contest loop and debug shorthands in `maistrie.hpp` use a leading `_`. Formatting is defined in `include/.clang-format` (LLVM base, 4-space indentation including inside namespaces, preprocessor directives indented before `#`, 100-column limit, and trailing `//` comments when preserving vertical parameter alignment).

## Arena Allocator & Fast I/O

### Arena Allocator
The arena allocator manages memory through a linked list of heap memory chunks starting at 1 MiB and doubling geometrically. The hot allocation path performs inline 16-byte aligned bump pointer arithmetic, while chunk traversal and allocation are pushed out of line to keep the fast path compact. Scoped lifetime management rewinds the bump pointer to the first chunk on scope exit so allocated chunks are reused across scopes without freeing individual allocations. Scopes nest through a depth counter so only the outermost scope activates and resets the arena, and `mark`/`rewind` (or `ScopedCheckpoint`) restore the bump pointer to a saved position in constant time without freeing chunks. 

Global memory allocation redirection overrides standard new and delete operators. While the arena is active, delete operations are immediate no-ops. Once inactive, delete checks a tracked address span to reject normal heap pointers in O(1) time before traversing chunks, preventing invalid deallocations when static or outer-scope objects destroy arena-backed buffers after scope exit. Additionally, the custom vector detects when its storage sits at the active tip of the arena and extends capacity in place without reallocating or copying.

### Fast I/O
The I/O subsystem bypasses standard streams using zero-copy `mmap` input when standard input is a regular file, falling back to direct operating system file-descriptor reads and writes backed by 128 KiB input and output buffers on pipes and terminals. Tight loops cache buffer pointers in local variables to avoid aliasing reloads. Pending output is automatically flushed before refilling the input buffer so interactive problems work without manual flushes. Integers are parsed in an unguarded fast path using 8-digit SWAR groups plus a variable-length SWAR tail whenever enough bytes remain in the buffer, strings are scanned in contiguous slices (or returned as zero-copy views through `readToken`), and floating-point input and output are supported natively. 64-bit integers are formatted by peeling 9-digit (10⁹) blocks so inner digit extraction uses 32-bit unsigned division paired with a 200-byte two-digit lookup table.

## Implementation Index

### Core (`maistrie::core`, `maistrie::arena`, `maistrie::core::operations`)
| Header | Description |
| :--- | :--- |
| `maistrie.hpp` | Umbrella header pulling in standard library modules, type aliases, setup macros, and I/O bindings |
| `core/arena.hpp` | Linear bump memory allocator with nested scopes, constant-time mark and rewind checkpoints, and global new/delete operator overrides |
| `core/arenaPool.hpp` | Stable 32-bit handle pool over fixed-size arena blocks, retained across clear and always drawn from the arena even outside a scope (O(1) access and allocation) |
| `core/assert.hpp` | Opt-in debug assertion macro compiling to an unevaluated no-op by default |
| `core/fastVector.hpp` | Contiguous vector container with uninitialized trivial storage, arena in-place growth, and a 32-byte first allocation for small element types (O(1) amortized push). Provides an explicit 32/64-bit integer `radixSort` (O(n)); see `core/smallVector.hpp` for inline storage |
| `core/iterator.hpp` | Lazy collection view adapters and eager consumers |
| `core/ops.hpp` | Stateless curried functional operators, 32-bit Barrett modular reduction, and epsilon comparison helpers |
| `core/smallVector.hpp` | Inline-storage vector avoiding heap allocation for short sequences until it spills to aligned heap storage (O(1) amortized push) |
| `core/staticVector.hpp` | Fixed-capacity inline vector with no allocation or spill overhead (O(1) push) |

### I/O (`maistrie::io`)
| Header | Description |
| :--- | :--- |
| `io/io.hpp` | Zero-copy mmap and 128 KiB syscall-buffered input/output streams with variable-length SWAR integer parsing, zero-copy token views, and floating-point support |

### Containers (`maistrie::container`)
| Header | Description |
| :--- | :--- |
| `container/circularBuffer.hpp` | Dynamically resizing ring buffer supporting radix sorting, with arena-retained storage whose old buffers are not freed individually (O(1) amortized push/pop) |
| `container/dynamicBitset.hpp` | 64-bit word-packed dynamic bitset with cross-word shifts, popcount, and bit-scanning queries (O(n / 64)) |
| `container/hashMap.hpp` | Robin Hood flat hash map with packed epoch and probe-distance tags, direct mixed-hash bucket selection, backward-shift deletion, and O(1) epoch resets |
| `container/priorityQueue.hpp` | Four-ary heap priority queue (O(log n) push and pop) |
| `container/radixHeap.hpp` | Monotone unsigned-key radix heap with O(1) amortized push and O(w) amortized pop |
| `container/sparseMap.hpp` | Dense-iterable bounded integer map with O(1) insert, erase, lookup, and trivial-value clear |
| `container/sparseSet.hpp` | Dense-iterable bounded integer set with O(1) insert, erase, lookup, and clear |
| `container/swissHashMap.hpp` | Metadata-split flat hash map optimized for large tables, values, and miss-heavy probes; slower on very small maps, and erased keys and values stay resident until overwritten or rehashed |

### Data Structures (`maistrie::ds`)
| Header | Description |
| :--- | :--- |
| `ds/cartesianTree.hpp` | Cartesian tree constructed in O(n) time using a monotonic stack |
| `ds/compressedSparseRow.hpp` | Compressed sparse row static graph adjacency structure with an optional 32-bit endpoint alias, `CompactCSRGraph` (O(v + e) space) |
| `ds/compressor.hpp` | Coordinate compression utility for discrete index mapping with a radix-sort build for 32/64-bit integers (O(n log n) generic, O(n) integral build) |
| `ds/disjointSetUnion.hpp` | Single-array signed 32-bit disjoint set union with iterative path compression and union by size (O(α(n))) |
| `ds/disjointSparseTable.hpp` | Flat disjoint sparse table for general associative monoids without idempotence (O(n log n) build, 1-instruction clz O(1) query) |
| `ds/fenwickTree.hpp` | Binary indexed tree supporting O(n) range construction, prefix queries, set updates, and O(log n) binary lifting search |
| `ds/heavyLightDecomposition.hpp` | Iterative heavy-light decomposition mapping paths and subtrees to contiguous flat intervals (O(v) build, O(log n) path decomposition); `CompactHeavyLightDecomposition` stores 32-bit indices |
| `ds/lazySegmentTree.hpp` | Iterative bottom-up lazy segment tree with range updates, range queries, and O(log n) tree-walk search |
| `ds/liChaoTree.hpp` | Dynamic sparse Li Chao segment tree supporting full-domain line and bounded segment insertions over arbitrary integer coordinates (O(log C)) |
| `ds/monotonicStack.hpp` | Run-length encoded monotonic stack maintaining running sums (O(1) amortized push) |
| `ds/range.hpp` | Container range trait helper |
| `ds/segmentTree.hpp` | Iterative bottom-up segment tree for non-commutative monoids with O(log n) tree-walk search |
| `ds/sparseTable.hpp` | Flat 1D static range query table for idempotent operations (O(n log n) build, 1-instruction clz O(1) query) |
| `ds/trie.hpp` | Flat prefix tree tracking word and prefix occurrence counts with optional node capacity reservation and state count (O(length)) |

### Dynamic Programming (`maistrie::dp`)
| Header | Description |
| :--- | :--- |
| `dp/convexHullTrick.hpp` | Monotonic lower and upper envelope convex hull trick with exact 128-bit integer intersection checks and amortized O(1) sweep or O(log n) binary-search queries |
| `dp/knapsack.hpp` | Knapsack solvers including zero-one, unbounded, and binary-split bounded variations |
| `dp/lcs.hpp` | Longest common subsequence algorithms with O(m) rolling space optimization and path reconstruction |
| `dp/lis.hpp` | Longest increasing subsequence algorithm with custom comparators (O(n log n)) |
| `dp/sos.hpp` | Fast sum over subsets and supersets zeta transforms (O(b · 2ᵇ)) |

### Mathematics (`maistrie::mathematics`)
| Header | Description |
| :--- | :--- |
| `maths/bits.hpp` | Bit manipulation utilities and bitmask operations |
| `maths/combinatorics.hpp` | Lazy-expanding factorial and inverse factorial tables for O(1) binomial, permutation, multichoose, and Catalan queries |
| `maths/fft.hpp` | Fast Fourier transform for polynomial multiplication (O(n log n)) |
| `maths/linearSieve.hpp` | O(n) odd-only prime sieve with O(log n) prime factorization |
| `maths/matrix.hpp` | Row-major matrix operations, linear equation solving, and Bareiss determinants (O(n³) operations) |
| `maths/mint.hpp` | Standard and division-free Montgomery modular arithmetic wrappers with branchless reduction |
| `maths/ntt.hpp` | Bit-reversal-free radix-4 DIF/DIT number theoretic transform over raw Montgomery residues with a naive small-product cutoff (O(n log n)) |
| `maths/primality.hpp` | Deterministic 64-bit Montgomery Miller-Rabin primality testing and Brent Pollard-Rho factorization with batched binary GCD |
| `maths/sieve.hpp` | 64-bit word-packed odd prime sieve with cache-blocked marking for large limits and bit-scanning prime extraction |

### Geometry (`maistrie::geometry`)
| Header | Description |
| :--- | :--- |
| `geometry/aosoa.hpp` | Cache-aligned 64-byte array-of-structures-of-arrays layout for SIMD processing |
| `geometry/halfPlane.hpp` | Trig-free cyclic-sorted half-plane intersection in O(n log n) |
| `geometry/line.hpp` | Implicit 2D line primitives (ax + by + c = 0) |
| `geometry/point.hpp` | 2D point vector arithmetic and distance calculations |
| `geometry/polygon.hpp` | Integer-exact monotone-chain convex hull, segment intersection, O(log n) convex polygon containment, and rotating calipers |

### Search & Graphs (`maistrie::search`)
| Header | Description |
| :--- | :--- |
| `search/biconnected.hpp` | Single-pass iterative multigraph bridge, articulation point, and 2-edge-connected component decomposition (O(v + e)) |
| `search/dijkstra.hpp` | Single and multi-source shortest paths using a flat 4-ary min-heap, or a monotone radix heap for unsigned weights (O((v + e) log v), or O((v + e) w) with the radix heap) |
| `search/dinic.hpp` | Flat CSR Dinic maximum flow and minimum cut solver with iterative explicit-stack blocking-flow search (O(v²e), O(e √v) on unit networks) |
| `search/edgeEndpoint.hpp` | Graph edge endpoint lookup helper |
| `search/graphBFS.hpp` | Graph breadth-first search traversal with path recording (O(v + e)) |
| `search/graphDFS.hpp` | Iterative graph depth-first search traversal with timing and path recording (O(v + e)) |
| `search/lowestCommonAncestor.hpp` | Branchless O(1) lowest common ancestor via half-size packed RMQ paired with O(n)-space skew-binary jump pointers; `CompactLowestCommonAncestor` stores 32-bit indices |
| `search/minCostMaxFlow.hpp` | Primal-dual minimum-cost maximum flow and piecewise-linear cost slope solver with SPFA potential initialization and a flat 4-ary heap |
| `search/stronglyConnected.hpp` | Iterative Tarjan strongly connected components and condensation graph construction (O(v + e)) |
| `search/topologicalSort.hpp` | Kahn topological sorting algorithm for directed acyclic graphs (O(v + e)) |
| `search/treeBFS.hpp` | Tree breadth-first search traversal (O(v)) |
| `search/treeDFS.hpp` | Iterative tree depth-first search with Euler tour times and ancestor queries (O(v)) |
| `search/twoSat.hpp` | CSR-backed 2-satisfiability solver with iterative Tarjan SCC and linear at-most-one clauses (O(v + e)) |

### Strings (`maistrie::string`)
| Header | Description |
| :--- | :--- |
| `string/ahoCorasick.hpp` | Flat deterministic Aho-Corasick multi-pattern automaton with failure and exit links, offline reverse-BFS frequency aggregation, and optional BFS state compaction that invalidates earlier state IDs (O(n + ∑\|p\|)) |
| `string/KnuthMorrisPratt.hpp` | Knuth-Morris-Pratt pattern matching with stateful streaming support (O(n + m)) |
| `string/manacher.hpp` | Sentinel-free linear Manacher algorithm computing odd and even palindrome radii over arbitrary sequences (O(n)) |
| `string/rollingHash.hpp` | Division-free randomized polynomial rolling hash modulo 2⁶¹ - 1 (O(1) query) |
| `string/suffixArray.hpp` | Linear-time induced-sorting (SA-IS) suffix array with Kasai LCP array and O(1) substring LCP and lexicographical comparison through an optional LCP RMQ that can be skipped at construction and built later |
| `string/zAlgorithm.hpp` | Z-algorithm linear string matching (O(n + m)) |

### Utilities (`maistrie::utility`)
| Header | Description |
| :--- | :--- |
| `utils/fixPoint.hpp` | Y-combinator utility for recursive lambdas |
| `utils/utils.hpp` | Binary search lower and upper bound index helpers |
