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
   stored from a previous call.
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
