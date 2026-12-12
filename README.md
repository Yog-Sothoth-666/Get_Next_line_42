*This project has been created as part of the 42 curriculum by ykhaldou.*

# get_next_line

## Description

**get_next_line** is a C function that returns one line at a time from a file
descriptor, each time it is called.

```c
char *get_next_line(int fd);
```

**Goal:** Build a reusable function that reads from any file descriptor
(regular file, standard input, pipe...) and hands back the text line by line,
while teaching two important C concepts: **static variables** and **heap
memory management**.

### Behaviour

- Each call returns the next line, **including its terminating `\n`**, except
  for the last line of a file that does not end with a `\n`.
- The returned line is allocated with `malloc`; the **caller must `free` it**.
- It returns `NULL` when there is nothing left to read, or when an error
  occurs (invalid file descriptor, descriptor closed between two calls,
  `read` failure, allocation failure).
- Calling it again after `NULL` (end of file) keeps returning `NULL` without
  leaking.
- It works for any positive `BUFFER_SIZE`, set with `-D BUFFER_SIZE=n`. A
  default value (42) is defined in the header so the project also compiles
  without the flag. `BUFFER_SIZE <= 0` makes it return `NULL`.

### Files

| Part      | Files                                                                           |
|-----------|---------------------------------------------------------------------------------|
| Mandatory | `get_next_line.c`, `get_next_line_utils.c`, `get_next_line.h`                   |
| Bonus     | `get_next_line_bonus.c`, `get_next_line_utils_bonus.c`, `get_next_line_bonus.h` |

Only `read`, `malloc` and `free` are used.

### Bonus

The bonus version uses a **single static variable** and can manage several
file descriptors at the same time. You can read from fd 3, then fd 4, then
fd 3 again, and each descriptor keeps its own reading state.

---

## Instructions

### Requirements

- A C compiler (`cc`, `gcc` or `clang`) on Linux or macOS
- `git`, to clone the repository

### Installation

1. **Clone the repository:**

   ```sh
   git clone <repository-url> get_next_line
   cd get_next_line
   ```

2. **Add your own `main.c`** next to the source files. The project is a
   function, not a program, so it is compiled together with a test `main`.

3. **Compile** (see below), then run the resulting binary.

### Compilation

The buffer size is chosen at compile time.

**Mandatory part**

```sh
cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 get_next_line.c get_next_line_utils.c main.c -o gnl
```

**Without the flag** (uses the default defined in `get_next_line.h`)

```sh
cc -Wall -Wextra -Werror get_next_line.c get_next_line_utils.c main.c -o gnl
```

**Bonus part**

```sh
cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 get_next_line_bonus.c get_next_line_utils_bonus.c main_bonus.c -o gnl_bonus
```

### Usage

Example `main.c`:

```c
#include <fcntl.h>
#include <stdio.h>
#include "get_next_line.h"

int	main(int ac, char **av)
{
	int		fd;
	char	*line;

	if (ac != 2)
		return (1);
	fd = open(av[1], O_RDONLY);
	if (fd < 0)
		return (1);
	line = get_next_line(fd);
	while (line)
	{
		printf("%s", line);
		free(line);
		line = get_next_line(fd);
	}
	close(fd);
	return (0);
}
```

Run it:

```sh
./gnl file.txt          # read a file
./gnl /dev/stdin        # read standard input (Ctrl-D to end)
cat file.txt | ./gnl /dev/stdin   # read from a pipe
```

---

## Algorithm

### The core problem

`read(fd, buf, n)` is **stateful and destructive**: the kernel advances the
file offset by the number of bytes it returns, and those bytes will never be
given again. A single `read` of `BUFFER_SIZE` bytes can contain:

- **only part of a line** (small `BUFFER_SIZE`), or
- **a whole line plus the beginning of the next ones** (large `BUFFER_SIZE`).

Everything read after the first `\n` has already been consumed from the file,
so it must be remembered between two calls. This is exactly what a **static
variable** provides: it lives for the whole program but is visible only inside
the function.

### The stash

A `static char *stash` holds the characters that were **read but not yet
returned**. Between two calls it is either `NULL` (nothing pending) or a
non-empty string that contains the unreturned remainder of the file.

### The steps

```text
get_next_line(fd)
  0. GUARD : fd < 0 or BUFFER_SIZE <= 0           -> return NULL
  1. FILL  : read_line()     read(fd, buff, BUFFER_SIZE) and append buff to
                             the stash, at least once, then again until the
                             stash contains a '\n' or read returns 0 (EOF)
  2. CUT   : extract_line()  copy the stash up to and including the first '\n'
                             (or the whole stash if there is none) -> the line
  3. KEEP  : update_stash()  keep only what follows that '\n' (free the old stash);
                             if that copy fails, free the line too -> NULL
```

1. **Fill (`read_line`).** A temporary buffer of `BUFFER_SIZE + 1` bytes is
   allocated (`+ 1` for the `'\0'`). Each call
   performs **at least one `read`**, even when a complete line is already
   stored from a previous call (see [Design choices](#design-choices-and-justification)).
   After each `read`, the bytes are terminated with `'\0'` and appended to the
   stash; the loop stops as soon as the stash contains a `\n` or `read`
   returns `0` (EOF). If `read` returns `-1`, the buffer and the stash are
   freed and `NULL` is returned.
2. **Cut (`extract_line`).** Returns a freshly allocated copy of the first
   line. An **empty** stash means EOF, so it returns `NULL`.
3. **Keep (`update_stash`).** Copies the text after the first `\n` into a new
   block and frees the old stash. If there is no `\n`, or nothing after it,
   the stash is freed and becomes `NULL`. If allocating the remainder fails,
   the line extracted in step 2 is freed as well (through the `char **line`
   parameter), so the call returns `NULL` instead of a line followed by
   silently lost data.

### Bonus: several file descriptors

The same functions are reused unchanged. Only the storage changes: the single
static variable becomes an array of stashes indexed by file descriptor.

```c
static char	*stash[MAX_FD];     /* 1024 */
stash[fd] = read_line(fd, stash[fd]);
```

Each descriptor owns an independent stash, so alternating reads on fd 3, 4 and
5 never mix data. A descriptor outside `0 <= fd < MAX_FD` returns `NULL` (this
also protects against an out-of-bounds access). Each slot is freed when its
own descriptor reaches EOF or fails.

---

## Design choices and justification

### Why a `static` variable

`read` consumes data, so what was read past the first `\n` must survive until
the next call. A local variable dies when the function returns, and a global
variable is forbidden. A `static` local variable has the lifetime of the
program but is only visible inside `get_next_line`, and it is automatically
initialised to `NULL` before `main` starts. Only the **pointer** is static:
the text it points to lives on the heap and is replaced (new block allocated,
old block freed) as the stash grows and shrinks.

### Data types

| Type / declaration | Where | Why this type |
|--------------------|-------|---------------|
| `ssize_t ret` | `read_line` | `read` returns `ssize_t`, a **signed** type, so it can report `-1` for an error. Stored in `size_t`, `-1` would become a huge positive number: `ret < 0` would never be true and `buff[ret]` would write out of bounds. |
| `size_t i`, `j`, `len`, `start` | utils, `extract_line` | Lengths and indexes are never negative, and `size_t` is the type `malloc` takes and the type able to represent any object size. |
| `char *stash` | static | A heap-allocated, `'\0'`-terminated string: it can be any length, and the standard string logic (search, copy) applies to it. |
| `static char *stash[MAX_FD]` | bonus | One single static variable (an array of 1024 pointers, 8 KiB, all `NULL` at start). Indexing by `fd` gives each descriptor its own stash with direct access. |
| `char *buff` (heap) | `read_line` | `BUFFER_SIZE` can be very large (e.g. 10000000): a 10 MB local array could overflow the stack (often limited to 8 MB), so the buffer is allocated with `malloc` and freed before returning. |
| `(size_t)BUFFER_SIZE + 1` | `read_line` | `BUFFER_SIZE` is pasted as an `int` literal. With `BUFFER_SIZE=2147483647`, `BUFFER_SIZE + 1` would overflow `int` (undefined behaviour). The cast is applied **before** the addition, so the sum is computed in `size_t`. |

### Why at least one `read` per call

A descriptor can be closed (or become invalid) between two calls while lines
are still stored in the stash. The only way to find out is to ask the kernel,
and the only allowed call is `read(fd, buff, BUFFER_SIZE)`. So every call
performs one `read` before using the stash:

- if `read` returns `-1`, the descriptor is no longer usable: the stash is
  freed and `NULL` is returned, instead of returning lines from a descriptor
  that was closed;
- otherwise the bytes are kept in the stash and the line is returned as usual.

The subject asks to *try* to read as little as possible: the function never
reads the whole file in advance, it stops as soon as a `\n` is available, and
reads at most one chunk more than strictly needed per call. That one extra
`read` is the cost of detecting a closed descriptor.

### Why an array for the bonus

An array indexed by `fd` needs no search and no extra functions, and it is a
single static variable as the subject requires. `MAX_FD` is
1024, the usual default limit of open files per process (`ulimit -n`); it can
be changed with `-D MAX_FD=n`. `OPEN_MAX` is not used because it is not
defined on every system.

---

## Error handling and memory

Every `malloc` is checked, and every path that returns frees what it owns:

| Situation | Returned | Memory |
|-----------|----------|--------|
| `fd < 0` or `BUFFER_SIZE <= 0` | `NULL` | nothing allocated, stash untouched |
| `malloc` of the read buffer fails | `NULL` | stash freed |
| `read` returns `-1` (invalid fd, fd closed between calls, directory...) | `NULL` | buffer and stash freed |
| `malloc` fails while joining (`ft_strjoin`) | `NULL` | buffer and stash freed |
| `malloc` fails while copying the line (`extract_line`) | `NULL` | stash freed |
| `malloc` fails while copying the remainder (`update_stash`) | `NULL` | line and stash freed |
| End of file with nothing left | `NULL` | stash freed |
| Last line without `\n` | the line | stash freed |
| Normal line | the line | old stash freed, remainder kept |

After reading a file to the end, Valgrind reports no memory in use. If the
caller stops before the end, the static stash still holds the unread text
("still reachable"): this is expected, since only the caller knows it stopped.

### Edge cases

| Input | Result |
|-------|--------|
| Empty file | `NULL` on the first call |
| File containing only `\n` | `"\n"`, then `NULL` |
| Last line without `\n` | that line without `\n`, then `NULL` |
| Several empty lines (`"\n\n\n"`) | `"\n"` three times, then `NULL` |
| `BUFFER_SIZE` = 1 | correct, one `read` per byte |
| `BUFFER_SIZE` larger than the file | correct, the remaining lines come from the stash |
| Standard input / pipe | correct (`./gnl /dev/stdin`) |
| Invalid fd (`-1`, never opened, write-only, directory) | `NULL`, no leak |
| fd closed between two calls | `NULL`, stash freed, no leak |
| Binary file | undefined behaviour (allowed by the subject) |

### Limitations

- Each call copies the remainder of the stash, and performs one `read` even
  when a line is already stored. With very short lines and a very large
  `BUFFER_SIZE`, this makes reading big files slower.
- Bonus: descriptors `>= 1024` are rejected. If a descriptor is closed while
  its stash still holds text and `open` gives the same number to another file
  before the next call, `read` succeeds on the new file, so the old leftover
  text is returned in front of the new file's first line. Reading to the end
  before closing avoids this.

## Resources

### References

- `man 2 read`, `man 2 open`, `man 2 close`, `man 3 malloc`, `man 3 free`:
  system call and allocation documentation.
- [Handling a file by its descriptor in C (codequoi)](https://www.codequoi.com/en/handling-a-file-by-its-descriptor-in-c/)
- [Valgrind Quick Start Guide](https://valgrind.org/docs/manual/quick-start.html)

### Use of AI

AI was used as a **learning and review assistant**. Specifically:

- **Understanding concepts:** explanations of file descriptors, the `read`
  system call, static variables, etc.
- **Code review and debugging:** reviewing my code to locate bugs and
  explaining why they caused the failures I observed.
- **Testing:** suggestions for test files, a `BUFFER_SIZE` test matrix and
  Valgrind usage, help interpreting timeouts and an integer overflow
  concern in the `malloc` size, and measuring the cost of reading at least
  once per call to detect a closed descriptor.
- **Documentation:** help drafting this README.