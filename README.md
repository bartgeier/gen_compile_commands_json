# gen_compile_commands

A single-header C library that writes a JSON compilation database
(`compile_commands.json`). Tools like clangd read this file to learn how each
source file is compiled.

- one header, no dependencies beyond the C standard library
- written in C89 (builds with `-std=c89 -Wall -Wextra -pedantic-errors`)
- strings are JSON-escaped (quotes, backslashes, control characters)
- write errors are reported through the return value

## Usage

Copy `gen_compile_commands.h` into your project. In exactly one `.c` file,
define the implementation macro before including it:

```c
#define GEN_COMPILE_COMMANDS_IMPLEMENTATION
#include "gen_compile_commands.h"

int main(void) {
    const char *commands[] = { "gcc", "-DMACRO_ON", "-I", "inc", "-o", "build/xxx" };
    const char *source_files[] = { "hello.c", "world.c" };

    int error = generate_compile_commands(
        "/home/user/project",                       /* project directory (absolute) */
        commands, sizeof(commands) / sizeof(char*),
        source_files, sizeof(source_files) / sizeof(char*),
        "build"                                     /* where to write the file */
    );
    return error;
}
```

Other files include the header without the macro and only see the declaration.

This writes `/home/user/project/build/compile_commands.json`:

```json
[
  {
    "directory": "/home/user/project",
    "command": "gcc -DMACRO_ON -I inc -o build/xxx",
    "file": "hello.c"
  },
  {
    "directory": "/home/user/project",
    "command": "gcc -DMACRO_ON -I inc -o build/xxx",
    "file": "world.c"
  }
]
```

## API

```c
int generate_compile_commands(
    char const *project_directory_abs_path,
    const char **commands, const size_t number_of_commands,
    const char **source_files, const size_t number_of_files,
    const char *build_path
);
```

| Parameter | Meaning |
|---|---|
| `project_directory_abs_path` | Absolute path of the project. Written to every `directory` field. |
| `commands` | The compiler command split into words. Joined with spaces into `command`. |
| `source_files` | One `file` entry per name. |
| `build_path` | Directory the file is written to. A path starting with `/` is used as is, any other path is relative to `project_directory_abs_path`. The directory must already exist. |

Returns `0` on success. Returns `1` if the file cannot be created or written,
or if a path is too long (limit 4095 characters).

### Notes

- The same `command` is written for every source file, and it does not
  contain the source file name.
- `build_path` starting with `/` is the only absolute-path form recognised.
  Windows drive paths such as `C:\...` are treated as relative.

## Build and test

The repository builds with [nob](https://github.com/tsoding/nob.h) and tests
with [cgtest](https://github.com/bartgeier/cgtest):

```sh
cc -o nob nob.c    # once
./nob              # downloads and builds cgtest, then runs the tests
./nob clean        # removes build/ and tools/
```

The tests are in `tests/test_gen_compile_commands.c`:

| Test | Checks |
|---|---|
| `test_A_generated_compile_commands_json` | the generated file has the expected content |
| `test_B_write_error` | a write error is reported (symlink to `/dev/full`, POSIX only) |
| `test_C_path_length_limit` | the 4096-byte path limit, at the exact boundary |

The tests use the absolute project path
`/home/berni/projects/gen_compile_commands_json`. If you clone the repository
elsewhere, change that path in the test file.
