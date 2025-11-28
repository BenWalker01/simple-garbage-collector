# Garbage Collector

A simple mark-and-sweep garbage collector implementation in C.

## Features

- **Mark phase**: Recursively marks all reachable objects from root references
- **Sweep phase**: Frees unmarked objects and reclaims memory
- **Object tracking**: Maintains linked list of all allocated objects
- **Memory statistics**: Tracks allocation counts and memory usage
- **Type support**: Integers, strings, and object references

## Example: Linked Lists

The demo shows GC behavior with linked lists:

```c
// Create list: 1 -> 2 -> 3
Object *node3 = gc_int(3);
Object *node2 = gc_int(2);
Object *node1 = gc_int(1);
Object *head = gc_ref(node2);  // Link nodes

// Drop reference - list becomes garbage
head = NULL;

// Run GC - unreachable nodes are freed
gc_collect(roots, root_count);
```

## Memory Layout

Linked list nodes in memory:

```
Heap Memory:
┌──────────────────────────────────────────────────────┐
│  GC Object List (tracks ALL allocations)             │
│                                                      │
│  ┌─────────────┐    ┌─────────────┐    ┌───────────┐ │
│  │   Node 1    │    │   Node 2    │    │  Node 3   │ │
│  │  type: INT  │    │  type: INT  │    │ type: INT │ │
│  │  marked: 0  │    │  marked: 0  │    │ marked: 0 │ │
│  │  data: 1    │    │  data: 2    │    │ data: 3   │ │
│  │  next: ─────┼─>  │  next: ─────┼─>  │ next: NULL| │
│  └─────────────┘    └─────────────┘    └───────────┘ │
│       ^                                              │
│       │                                              │
│  ┌────┴──────┐    ┌─────────────┐    ┌───────────┐   │
│  │  Ref to   │    │  Ref to     │    │  Ref to   │   │
│  │  Node 2   │    │  Node 3     │    │   NULL    │   │
│  │ type: REF │    │ type: REF   │    │ type: REF │   │
│  │ marked: 0 │    │ marked: 0   │    │ marked: 0 │   │
│  └───────────┘    └─────────────┘    └───────────┘   │
│                                                      │
│  Root variable "head" points to first REF object     │
└──────────────────────────────────────────────────────┘
 
Stack: 
┌──────────────┐
│  head ───────┼──> Points to Ref object
└──────────────┘
```

When `head = NULL`, all 6 objects (3 INTs + 3 REFs) become unreachable and are collected during the next GC cycle.

## Building

```bash
clang -g -O0 collector.c
./a.out
```

## Debugging with LLDB

```bash
lldb a.out

(lldb) b collector.c:120       # Breakpoint at gc_collect
(lldb) r                       # Run
(lldb) p gc                    # Print GC state
(lldb) p gc.object_count       # Check count
(lldb) p *gc.objects           # First object in GC list
(lldb) p gc.objects->marked    # Check mark bit
(lldb) p gc.objects->next      # Next in chain
(lldb) n                       # Next line
(lldb) c                       # Continue
```

## How Mark-and-Sweep Works

1. **Allocation**: Objects allocated via `gc_alloc()` are added to GC's tracking list
2. **Mark Phase**: Starting from roots (stack variables), recursively mark all reachable objects
3. **Sweep Phase**: Traverse GC list, free unmarked objects, reset marks on survivors
4. **Result**: Only reachable objects remain; garbage is reclaimed


