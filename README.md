*This project has been created as part of the 42 curriculum by ammomen.*

# Get Next Line

## Description

**Get Next Line (GNL)** is a C project that implements a function capable of reading a file descriptor line by line, regardless of the length of each line or the configured reading buffer size.

```c
char *get_next_line(int fd);
```

Each call returns the next available line, including its terminating newline character (`\n`) when present. If the final line does not contain a newline, it is still returned. The function returns `NULL` when no data remains or an error occurs.

Beyond line extraction, the project explores fundamental concepts in C and Unix systems programming:

- File descriptors and Unix I/O.
- Static storage duration and persistent state.
- Dynamic memory allocation and ownership.
- Buffer management and pointer manipulation.
- Algorithmic efficiency and error handling.

The **mandatory implementation** maintains a dynamically resizable buffer for sequential reading.

The **bonus implementation** extends this architecture to support interleaved reads from multiple file descriptors using a dynamically allocated linked list and a single static variable.

## Instructions

### Project Structure

```text
get_next_line/
├── get_next_line.c
├── get_next_line.h
├── get_next_line_utils.c
├── get_next_line_bonus.c
├── get_next_line_bonus.h
├── get_next_line_utils_bonus.c
└── README.md
```

### Compilation

Get Next Line is a standalone function intended to be integrated into another C program.

Compile the mandatory implementation:

```sh
cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 -c \
    get_next_line.c get_next_line_utils.c
```

Compile the bonus implementation:

```sh
cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 -c \
    get_next_line_bonus.c get_next_line_utils_bonus.c
```

The mandatory and bonus implementations must be compiled and linked separately.

### BUFFER_SIZE

`BUFFER_SIZE` defines the maximum number of bytes requested during an individual `read()` call.

It can be configured at compilation time:

```sh
-D BUFFER_SIZE=1
-D BUFFER_SIZE=42
-D BUFFER_SIZE=1024
-D BUFFER_SIZE=10000000
```

If no value is specified, the default buffer size is `42`.

The buffer size does not impose a maximum line length.

### Usage

The following example demonstrates how to read an entire text file using `get_next_line()`:

```c
#include "get_next_line.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    int     fd;
    char    *line;

    if (argc != 2)
        return (1);
    fd = open(argv[1], O_RDONLY);
    if (fd < 0)
        return (1);
    while ((line = get_next_line(fd)) != NULL)
    {
        fputs(line, stdout);
        free(line);
    }
    close(fd);
    return (0);
}
```

Save this example as `main.c` in a temporary testing directory or alongside the project files for local testing.

```sh
cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 \
    main.c get_next_line.c get_next_line_utils.c -o gnl

./gnl file.txt
```

For the bonus implementation, include `get_next_line_bonus.h` and link the corresponding bonus source files.

**Memory ownership:** Each successfully returned line is independently allocated. The caller is responsible for releasing it using `free()`.

## Algorithm and Design Choices

### Mandatory — Dynamically Resizable Buffer

Rather than repeatedly concatenating strings after each `read()` operation, the implementation uses a dynamically resizable byte array.

The buffer is represented by the following structure:

```c
typedef struct s_buffer
{
    char    *data;
    size_t  capacity;
    size_t  start;
    size_t  end;
}   t_buffer;
```

| Field | Responsibility |
| --- | --- |
| `data` | Pointer to the dynamically allocated memory region. |
| `capacity` | Total allocated capacity in bytes. |
| `start` | Index of the first unreturned byte. |
| `end` | Index immediately after the last buffered byte. |

The buffer maintains the following invariant:

```text
0 <= start <= end <= capacity
```

Its memory layout can be represented as:

```text
+----------------+----------------+----------------+
| Consumed bytes | Unreturned data| Available space|
+----------------+----------------+----------------+
0              start             end          capacity
```

The valid unreturned data occupies the half-open interval `[start, end)`.

### Execution Flow

```text
get_next_line(fd)
        |
        v
Search existing buffered data
        |
        +-- Newline found -----------+
        |                            |
        v                            |
Reserve available space              |
        |                            |
        v                            |
Append data using read()             |
        |                            |
        +-- Error --> Cleanup --> NULL
        |                            |
        +-- No newline --> Continue  |
        |                            |
        +-- Newline or EOF ----------+
                                     |
                                     v
                               Extract line
                                     |
                                     v
                               Advance start
                                     |
                                     v
                          Cleanup if necessary
                                     |
                                     v
                               Return result
```

At EOF, any remaining unterminated line is returned before subsequent calls return `NULL`.

### Buffer Compaction

Consumed bytes are not immediately removed from the buffer. Instead, the `start` index advances after each successful line extraction.

When insufficient contiguous space remains at the end of the allocation, unreturned bytes are moved to the beginning whenever the existing capacity is sufficient.

```text
Before compaction:

[ A B C \n D E F _ ]
          ^     ^
        start  end

After compaction:

[ D E F _ _ _ _ _ ]
  ^     ^
start  end
```

This avoids unnecessary memory allocations and prevents shifting the buffer after every extracted line.

### Geometric Growth

If compaction cannot provide sufficient space, a larger memory region is allocated. Capacity normally grows geometrically by doubling:

```text
1 -> 2 -> 4 -> 8 -> 16 -> 32 -> 64 -> ...
```

Only unreturned bytes are copied into the new allocation, and the previous allocation is released.

Geometric growth provides amortized constant-time resizing cost per appended byte and avoids the quadratic copying behavior associated with repeatedly reallocating and concatenating an increasingly large string.

Arithmetic overflow checks protect capacity calculations and line allocation sizes.

### Incremental Newline Search

After searching the existing unreturned bytes, subsequent newline searches begin at the position where newly read data was appended.

This prevents repeatedly scanning previously examined bytes while accumulating a long line.

### Why This Algorithm?

The resizable-buffer architecture was selected because it provides:

- Support for lines of arbitrary length, subject to available memory.
- Reduced allocation and copying overhead.
- Efficient reuse of existing allocated memory.
- Incremental newline detection.
- Explicit memory ownership and predictable cleanup.

The principal trade-off is that geometric growth may temporarily reserve more memory than is strictly necessary.

### Complexity Analysis

For a line containing **N** bytes:

| Operation | Time Complexity |
| --- | --- |
| Newline scanning | O(N) |
| Geometric growth and copying | O(N) amortized total |
| Line extraction | O(N) |
| Buffer compaction | O(R), where R is the number of unreturned bytes |

Processing a long line has linear time complexity under normal buffered reading conditions, excluding system call and allocator overhead.

Memory consumption depends on the current buffer capacity, the configured `BUFFER_SIZE`, and the size of the independently allocated returned line.

## Bonus — Multiple File Descriptors

The bonus implementation maintains independent reading state for multiple file descriptors using a singly linked list.

```c
typedef struct s_gnl_node
{
    int                 fd;
    t_buffer            buffer;
    struct s_gnl_node   *next;
}   t_gnl_node;
```

A single static pointer preserves access to the list between successive calls:

```c
static t_gnl_node *head;
```

```text
               head
                 |
                 v
        +----------------+
        | fd: 5          |
        | buffer: state  |
        | next           |
        +-------+--------+
                |
                v
        +----------------+
        | fd: 4          |
        | buffer: state  |
        | next           |
        +-------+--------+
                |
                v
        +----------------+
        | fd: 3          |
        | buffer: state  |
        | next: NULL     |
        +----------------+
```

For each call, the implementation searches for the node associated with the requested descriptor. If no corresponding node exists, a new initialized node is allocated.

Each descriptor maintains its own buffer, allowing calls to alternate between different files without mixing their contents.

When a node's buffered data is fully consumed or an error occurs, its internal allocation and the node itself are released.

Node removal uses a pointer-to-pointer technique, allowing the same procedure to handle removal from the head, middle, or end of the list.

### Linked List vs. Fixed-Size Array

| Property | Fixed-Size Array | Linked List |
| --- | --- | --- |
| Descriptor lookup | O(1) | O(F) |
| Metadata allocation | Fixed | On demand |
| Descriptor range | Predetermined | No hardcoded array limit |
| Cache locality | Better | Generally lower |
| Allocation overhead | Lower | Higher per node |

Here, **F** represents the number of currently tracked file descriptors.

The linked list was selected to allocate state only when necessary and avoid imposing an arbitrary descriptor limit, accepting linear lookup time as a trade-off.

## Testing and Validation

The mandatory and bonus implementations were subjected to functional, boundary, randomized, and stress testing.

The testing process covered:

- Empty files and single-character files.
- Consecutive newlines and unterminated final lines.
- Lines crossing reading-buffer boundaries.
- Extremely long lines and large files.
- Multiple `BUFFER_SIZE` configurations.
- Standard input, pipes, and sockets.
- Invalid file descriptors and reading errors.
- Simulated memory allocation failures.
- Integer overflow protection.
- Interleaved reads from multiple file descriptors.
- Memory ownership and allocation cleanup.

Memory safety was evaluated using AddressSanitizer, UndefinedBehaviorSanitizer, LeakSanitizer, and allocation tracking.

### Stress Test Results

| Metric | Result |
| --- | ---: |
| Test case executions in the main suite | 5,284 |
| Passed test case executions | 5,284 |
| Verified lines | 4,349,503 |
| Injected allocation and reading failures | 255 |
| Instrumented build configurations | 34 |
| Sanitizer-reported memory errors in the main suite | 0 |
| Outstanding tracked allocations after completed tests | 0 |

These results were obtained using a custom testing suite and do not constitute official 42 evaluation results.

## Known Limitations

- The implementation targets sequential text reading rather than arbitrary binary streams.
- Closing a descriptor before consuming its buffered data may leave persistent internal state.
- File descriptor reuse can cause stale buffered data to be associated with a newly opened file.
- An externally closed descriptor may not be detected immediately if a complete line already exists in its internal buffer.
- Negative `BUFFER_SIZE` values may produce compilation diagnostics with certain compilers, despite runtime validation.

Applications should consume a descriptor's remaining lines before closing it.

## Resources

### Documentation and References

- [`read(2)` — Linux manual page](https://man7.org/linux/man-pages/man2/read.2.html): system call semantics, partial reads, EOF, and error handling.
- [`open(2)` — Linux manual page](https://man7.org/linux/man-pages/man2/open.2.html): file descriptors and open file descriptions.
- [`close(2)` — Linux manual page](https://man7.org/linux/man-pages/man2/close.2.html): descriptor lifetime and resource management.
- [`dup(2)` — Linux manual page](https://man7.org/linux/man-pages/man2/dup.2.html): descriptor duplication and shared file offsets.
- [`malloc(3)` — Linux manual page](https://man7.org/linux/man-pages/man3/malloc.3.html): dynamic memory allocation and deallocation.
- *The C Programming Language*, 2nd Edition — Brian W. Kernighan and Dennis M. Ritchie.
- *The Linux Programming Interface* — Michael Kerrisk, recommended further reading on Unix systems programming.
- 42 Get Next Line subject, version 14.3.

### Use of Artificial Intelligence

ChatGPT was used as a learning and technical assistance tool throughout the project, particularly to develop a deeper understanding of the underlying C and Unix systems programming concepts.

Its usage covered the following areas:

- **Systems programming:** Understanding file descriptors, open file descriptions, file offsets, system calls, partial reads, EOF behavior, and Linux I/O architecture.
- **C programming:** Exploring static storage duration, pointer arithmetic, double pointers, dynamic allocation, memory ownership, and object lifetime.
- **Algorithm design:** Comparing buffer-management strategies, geometric growth, compaction, incremental scanning, and their computational trade-offs.
- **Implementation assistance and review:** Discussing implementation details, reviewing memory management and error-handling logic, and assisting with bonus descriptor-state management.
- **Testing and validation:** Designing test scenarios, investigating edge cases, performing stress tests, and evaluating memory safety.
- **Documentation:** Improving the structure, clarity, and technical accuracy of this README.

The emphasis throughout the project was on understanding the underlying mechanisms, evaluating engineering decisions, and validating the implementation through practical experimentation and testing.