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
while teaching two important C concepts: **static variables** and **heap memory management**.

### Behaviour

- Each call returns the next line, **including its terminating `\n`**, except
  for the last line of a file that does not end with a `\n`.
- It returns `NULL` when there is nothing left to read, or when an error
  occurs (invalid file descriptor, `read` failure, allocation failure).
- It works for a custom `BUFFER_SIZE`, set  with `-D BUFFER_SIZE=n`. A default value (42) is defined in the
  header so the project also compiles without the flag.

### Files

| Part      | Files                                                                           |
|-----------|---------------------------------------------------------------------------------|
| Mandatory | `get_next_line.c`, `get_next_line_utils.c`, `get_next_line.h`                   |
| Bonus     | `get_next_line_bonus.c`, `get_next_line_utils_bonus.c`, `get_next_line_bonus.h` |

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

2. **Add your own `main.c`** next to them. The project is a function, not a
   program, so it is compiled together with a test `main` (an example is in
   [Usage](#usage)).

3. **Compile** (see below), then run the resulting binary.

### Compilation

The buffer size is chosen at compile time.

**Mandatory part**

```sh
cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 \
   get_next_line.c get_next_line_utils.c main.c -o gnl
```

**Without the flag** (uses the default defined in `get_next_line.h`)

```sh
cc -Wall -Wextra -Werror \
   get_next_line.c get_next_line_utils.c main.c -o gnl
```

**Bonus part**

```sh
cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 \
   get_next_line_bonus.c get_next_line_utils_bonus.c main_bonus.c -o gnl_bonus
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
./gnl /dev/stdin        # read standard input (Ctrl-J for newline, Ctrl-D to end)
```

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
the function (global variables are forbidden).

### The stash

A `static char *stash` holds the characters that were **read but not yet
returned**. Between two calls it is either `NULL` (nothing pending) or a
non-empty string that contains the unreturned remainder of the file.

### One call, three steps

```text
get_next_line(fd)
  1. FILL : read_line()     while the stash has no '\n' and EOF is not reached:
                            read(fd, buff, BUFFER_SIZE), then append buff to stash
  2. CUT  : extract_line()  copy the stash up to and including the first '\n'
                            (or the whole stash if there is none) -> the line
  3. KEEP : update_stash()  keep only what follows that '\n' (free the old stash)
```

1. **Fill (`read_line`).** A temporary buffer of `BUFFER_SIZE + 1` bytes is
   allocated (`+ 1` for the `'\0'` that `read` does not write; the size is
   computed in `size_t` to avoid an `int` overflow when `BUFFER_SIZE` is
   `INT_MAX`). The loop stops as soon as the stash contains a `\n` or `read`
   returns `0` (EOF). If a `\n` is already in the stash from a previous call,
   no `read` is performed at all. `read` returning `-1` frees everything and
   returns `NULL`, and a partial line is never returned.
2. **Cut (`extract_line`).** Returns a freshly allocated copy of the first
   line. An **empty** stash means EOF, so it returns `NULL` (never `""`).
3. **Keep (`update_stash`).** Copies the text after the first `\n` into a new
   block and frees the old stash. If there is no `\n`, or nothing after it,
   the stash is freed and becomes `NULL`.

### Bonus: several file descriptors

The same three functions are reused. Only the storage changes: the single
static variable becomes an array of stashes indexed by file descriptor.

```c
static char	*stash[MAX_FD];     /* MAX_FD is 1024 */
stash[fd] = read_line(fd, stash[fd]);
```

Each descriptor owns an independent stash, so alternating reads on fd 3, 4 and
5 never mix data. A descriptor outside `0 <= fd < MAX_FD` returns `NULL` (this
also protects against an out-of-bounds access). Each slot is freed when its
own descriptor reaches EOF or fails.

## Resources

### References

- `man 2 read`, `man 3 malloc`, `man 3 free`: system call and allocation
  documentation.
- [Handling a file by its descriptor in C (codequoi)](https://www.codequoi.com/en/handling-a-file-by-its-descriptor-in-c/)

### Use of AI

AI was used as a **learning and review assistant**. Specifically:

- **Understanding concepts:** explanations of file descriptors, the `read`
  system call, static variables, etc.
- **Planning:** discussing how to split the logic into small functions that
  fit the Norm.
- **Code review and debugging:** reviewing my code to locate bugs and
  explaining why they caused the failures I observed.
- **Testing:** suggestions for test files, a `BUFFER_SIZE` test matrix and
  Valgrind usage, and help interpreting timeouts and an integer overflow
  concern in the `malloc` size.
- **Documentation:** help drafting this README.
