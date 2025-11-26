# Garbage Collector

A simple mark-and-sweep garbage collector implementation in C.

## How it works

1. Objects are allocated with `gc_alloc()` and tracked in a linked list
2. Mark phase marks all reachable objects starting from roots
3. Sweep phase frees unmarked objects and collects statistics
4. Cycle repeats as needed

## Building

```bash
clang -g -O0 collector.c
./a.out
```

### Attatch debugger

```bash
lldb a.out

(lldb) b collector.c:120       # Breakpoint at gc_collect
(lldb) r                       # Run
(lldb) p gc.object_count       # Check count
(lldb) p *gc.objects           # Dereference first object in list
(lldb) n                       # Next line
(lldb) p gc                    # Full struct after changes
```


