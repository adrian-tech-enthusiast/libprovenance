# libprovenance

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libprovenance/actions/workflows/unit-tests.yml) |

A small, safe C library that writes beside a result what it was made from, and reads it back: the
command line, the version of the code, the files that were read, and the settings. Months later, a
person or a program can tell whether two results came from the same code and the same data, and make
one of them again.

## Features

- **A text that a person can read:** one line for each fact, `name: value`, and the text of the
  settings at the end, byte for byte.
- **The bytes that were used:** `provenance_files_read()` opens a file once, hashes it, lets your
  function read it, and hashes it again. A file that changes meanwhile is refused.
- **Each file once:** a run may read a file twice. When its contents aren't the same the second
  time, the call says so.
- **Whole or not at all:** a record appears under its name only when it is complete. An earlier one
  stays as it was when the disk is full.
- **Nothing that can't be read back:** a line break in an argument or a bracket in a role is refused
  before anything is written. `provenance_check_record()` asks before the work of hours begins.
- **Strict reading:** a file that ends in the middle of a line is refused, and so are settings that
  are cut off or changed. `provenance_error_text()` says in one sentence which line it is, and what
  is missing there.
- **The same facts, the same bytes:** no time is written. A record that was read and is written
  again gives the same file.
- **Nothing hidden:** the library prints nothing, and keeps nothing between two calls. So several
  threads can use it at the same time, each with a record and a list of its own.

## Requirements

You need a C compiler, such as `gcc` or `clang`. These libraries come first:

| Library | Version | What it does here |
|---|---|---|
| [liballocator](https://github.com/adrian-tech-enthusiast/liballocator#installation) | [4.2.2](https://github.com/adrian-tech-enthusiast/liballocator/releases/tag/v4.2.2) or later | gives the memory, and lets your program replace where it comes from |
| [libstr](https://github.com/adrian-tech-enthusiast/libstr#installation) | [6.7.0](https://github.com/adrian-tech-enthusiast/libstr/releases/tag/v6.7.0) or later | takes the text of a record apart, and joins the texts of a file |
| [libsha256](https://github.com/adrian-tech-enthusiast/libsha256#installation) | [4.0.1](https://github.com/adrian-tech-enthusiast/libsha256/releases/tag/v4.0.1) or later | calculates the SHA-256 of a file and of the settings |
| [libfile](https://github.com/adrian-tech-enthusiast/libfile#installation) | [4.4.0](https://github.com/adrian-tech-enthusiast/libfile/releases/tag/v4.4.0) or later | writes a record so that it appears whole, and reads files |

The build also needs these two, which are only headers. `.github/build.sh` fetches them. A program
that uses libprovenance doesn't need them:

| Library | Version | What it does here |
|---|---|---|
| [libnum](https://github.com/adrian-tech-enthusiast/libnum#installation) | [2.2.0](https://github.com/adrian-tech-enthusiast/libnum/releases/tag/v2.2.0) or later | the libraries above need it |
| [libutf8](https://github.com/adrian-tech-enthusiast/libutf8#installation) | [1.1.1](https://github.com/adrian-tech-enthusiast/libutf8/releases/tag/v1.1.1) or later | the libraries above need it |

Only the tests need [libtest](https://github.com/adrian-tech-enthusiast/libtest) and
[libprng](https://github.com/adrian-tech-enthusiast/libprng), and `.github/build.sh` fetches them.

## Installation

The newest version is on the [releases
page](https://github.com/adrian-tech-enthusiast/libprovenance/releases). After the four libraries
above, these commands install version 2.0.0:

1. Download the library and its headers:

   ```bash
   VERSION=v2.0.0
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libprovenance/releases/download/$VERSION/libprovenance.so.2 -o /usr/local/lib/libprovenance.so.2
   sudo ln -sf libprovenance.so.2 /usr/local/lib/libprovenance.so
   for header in provenance provenance_build provenance_files provenance_record provenance_status_codes; do
     sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/libprovenance/$VERSION/include/$header.h -o /usr/local/include/$header.h
   done
   ```

2. Tell the system where it is. The second command prints the path when it is found:

   ```bash
   sudo ldconfig
   ldconfig -p | grep libprovenance.so
   ```

To put the library into your program instead, link `libprovenance.a` from the same release, and the
other four after it, in this order:

```bash
gcc -o my_program my_program.c libprovenance.a libfile.a libsha256.a libstr.a liballocator.a
```

To build the library yourself, clone the repository, run `.github/build.sh`, and then `sudo
.github/build.sh install`, which writes to `/usr/local`, or to the folder in `PREFIX`.

## Usage

### Example 1: write a record beside a result

This program counts the prices of a file. `provenance_files_read()` lets its function read the file,
and keeps the SHA-256 of what was read. At the end, the record goes beside the result:

```c
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <provenance.h>

#define RECORD_PATH "prices.provenance.txt"

// The build of a program gives these two, such as with gcc -DCOMMIT="...".
#define COMMIT "3f2a91c0+v1.2.0"
#define CODE_VERSION "875ef5661da43aa8b22a8a8c9b7eafe62e59d7ddcc7314879235900d41ab79d1"

// Each line has a price. The last one counts also without a line break at its end.
static enum provenance_status count_lines(FILE *stream, void *context) {
  size_t *count = context;
  int last_byte = '\n';
  int byte = fgetc(stream);
  while (byte != EOF) {
    *count += (last_byte == '\n');
    last_byte = byte;
    byte = fgetc(stream);
  }
  return PROVENANCE_OK;
}

// An error has no path, so the program writes it in front. With PROVENANCE_NAME_NOT_SYNCED the
// record is there: that is a warning, and the program goes on.
static bool has_worked(const struct provenance_error *error, const char *path) {
  if (error->status == PROVENANCE_OK) {
    return true;
  }
  bool is_written = (error->status == PROVENANCE_NAME_NOT_SYNCED);
  char reason[PROVENANCE_ERROR_TEXT_SIZE];
  provenance_error_text(error, reason);
  fprintf(stderr, "%s: %s: %s\n", is_written ? "Warning" : "Error", path, reason);
  return is_written;
}

static bool run(struct provenance_files *files, int argc, char **argv) {
  size_t count = 0;
  const struct provenance_request request = {.path = "prices.csv", .role = "training", .reader = count_lines, .context = &count};
  struct provenance_error error;
  provenance_files_read(files, &request, &error);
  if (!has_worked(&error, request.path)) {
    return false;
  }
  printf("The file has %zu prices.\n", count);

  const struct provenance_line seed = {.name = "seed", .value = "7"};
  const struct provenance_record record = {
    .arguments = (const char *const *)argv,
    .argument_count = (size_t)argc,
    .commit = COMMIT,
    .code_version = CODE_VERSION,
    .lines = &seed,
    .line_count = 1,
    .files = provenance_files_entries(files),
    .file_count = provenance_files_count(files),
    .settings = "{ \"window\": 3 }\n",
  };
  provenance_write(&record, RECORD_PATH, FILE_SYNCED, &error);
  return has_worked(&error, RECORD_PATH);
}

int main(int argc, char **argv) {
  struct provenance_files *files = provenance_files_create();
  if (files == NULL) {
    fprintf(stderr, "Error: there is no memory for the list of files.\n");
    return EXIT_FAILURE;
  }
  bool is_done = run(files, argc, argv);
  provenance_files_destroy(&files);
  if (!is_done) {
    return EXIT_FAILURE;
  }
  printf("The record is in %s.\n", RECORD_PATH);
  return EXIT_SUCCESS;
}
```

With this `prices.csv`:

```text
12.5
13.0
12.75
```

it prints:

```text
The file has 3 prices.
The record is in prices.provenance.txt.
```

### Example 2: read a record

A later program wants to know whether a result came from the release, and with which seed:

```c
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <provenance.h>

int main(void) {
  struct provenance_reading *reading;
  struct provenance_error error;
  enum provenance_status status = provenance_read("prices.provenance.txt", 1000000, &reading, &error);
  if (status != PROVENANCE_OK) {
    char reason[PROVENANCE_ERROR_TEXT_SIZE];
    provenance_error_text(&error, reason);
    fprintf(stderr, "Error: prices.provenance.txt: %s\n", reason);
    return EXIT_FAILURE;
  }
  const struct provenance_record *record = provenance_reading_record(reading);
  bool is_release = provenance_is_built_from(record->commit, "v1.2.0");
  const char *seed = provenance_find_value(record, "seed");
  bool is_same_seed = seed != NULL && strcmp(seed, "7") == 0;
  printf("Made by version 1.2.0: %s\n", is_release ? "yes" : "no");
  printf("Made with the seed 7: %s\n", is_same_seed ? "yes" : "no");
  printf("Files that it has read: %zu\n", record->file_count);
  provenance_reading_destroy(&reading);
  return EXIT_SUCCESS;
}
```

This is the `prices.provenance.txt` of the first example:

```text
command: ./my_program
commit: 3f2a91c0+v1.2.0
code_version: 875ef5661da43aa8b22a8a8c9b7eafe62e59d7ddcc7314879235900d41ab79d1
config_sha256: 831e64a2dedfa0102222c098ab54129b0a12680afcc605c1573b1a6d9968bdae
seed: 7
input: prices.csv (training) sha256 00c9802f1053aac90781b8fe5f3afdd607f5465fba0a23b852c9c1c03f455a6b
config:
{ "window": 3 }
```

and the program prints:

```text
Made by version 1.2.0: yes
Made with the seed 7: yes
Files that it has read: 1
```

A record is a file, so anybody can have written its texts. A program that prints one of them
replaces the control characters first, such as with `utf8_replace_controls()` of libutf8.

### Compiling

Save the example as `my_program.c`, and link it with the library:

```bash
gcc -o my_program my_program.c -lprovenance -lfile -lsha256 -lstr -lallocator
```

## The file of a record

| Line | What it has | When |
|---|---|---|
| `command: ` | the arguments, with one space between them | always |
| `commit: ` | what the build knows about the commit, such as `3f2a91c0+v1.2.0` | always |
| `code_version: ` | a SHA-256 over the sources, which the build calculates | always |
| `config_sha256: ` | the SHA-256 of the settings | with settings |
| `a name: ` | a line of your own, such as the seed | as many as you give |
| `input: ` | a file: `path (role) sha256 digits`, and your note behind it | one for each file |
| `config:` | nothing. The text of the settings follows, byte for byte | with settings |

A record can't tell everything. Nobody can take the arguments apart again, because only one space
stands between them. And only the settings are protected by a SHA-256: a seed or a path that
somebody has changed by hand is read as it stands there, and nobody sees that a record without
settings has lost its last lines.

## API

Each function is described in its header. These ones write and read a record:

| Function | What it does |
|---|---|
| `enum provenance_status provenance_check_record(const struct provenance_record *record, struct provenance_error *error)` | tells whether a record can be written, before the work begins |
| `enum provenance_status provenance_write(const struct provenance_record *record, const char *path, enum file_sync sync, struct provenance_error *error)` | writes a record to a file, which appears whole or not at all |
| `enum provenance_status provenance_write_text(const struct provenance_record *record, FILE *stream, struct provenance_error *error)` | writes the same bytes to an open stream, and says when the stream didn't take them |
| `enum provenance_status provenance_read(const char *path, size_t max_length, struct provenance_reading **reading_out, struct provenance_error *error)` | reads a record |
| `const struct provenance_record* provenance_reading_record(const struct provenance_reading *reading)` | gives the record that was read |
| `const char* provenance_find_value(const struct provenance_record *record, const char *name)` | gives the value of a line of your own |
| `void provenance_reading_destroy(struct provenance_reading **reading)` | frees what was read |

These ones keep the list of the files that a run reads:

| Function | What it does |
|---|---|
| `struct provenance_files* provenance_files_create(void)` | makes an empty list |
| `enum provenance_status provenance_files_read(struct provenance_files *files, const struct provenance_request *request, struct provenance_error *error)` | reads a file with your function, and puts it into the list |
| `enum provenance_status provenance_files_add(struct provenance_files *files, const struct provenance_file *file, struct provenance_error *error)` | puts a file with a known SHA-256 into the list |
| `enum provenance_status provenance_files_add_text(struct provenance_files *files, const struct provenance_file *file, const char *text, struct provenance_error *error)` | does it for a file whose text you have |
| `size_t provenance_files_count(const struct provenance_files *files)` | tells how many files there are |
| `const struct provenance_file* provenance_files_entries(const struct provenance_files *files)` | gives the files, for the record |
| `void provenance_files_destroy(struct provenance_files **files)` | frees the list |

The three calls that put a file into a list need one. When it is NULL, such as after
`provenance_files_create()` had no memory, they refuse it and read nothing. Otherwise a program
could write a record without its files and never notice. To have a file read and checked without a
record, make a list for it and throw it away.

And these ones answer questions:

| Function | What it does |
|---|---|
| `bool provenance_is_built_from(const char *commit, const char *tag)` | tells whether a program was built from a tag, with no file changed |
| `const char* provenance_status_text(enum provenance_status status)` | gives the sentence for a status |
| `void provenance_error_text(const struct provenance_error *error, char text_out[static PROVENANCE_ERROR_TEXT_SIZE])` | writes the whole sentence of an error: what is wrong, and where |

Each call that can fail gives an `enum provenance_status`, and fills a `struct provenance_error`
when it gets one: the part of the record, which one of several it is, the line of the file, and the
number of the system. [`include/provenance_status_codes.h`](include/provenance_status_codes.h) has
all of them. The sentence of `provenance_error_text()` begins with a small letter, so that your
program can write `Error: ` and the path in front of it. It ends with a point.

[UPGRADING.md](UPGRADING.md) says what a program has to change for each new major version.

## How it is built

Each file of `src/` is one part, and each one calls only those above it:

| File | What it does |
|---|---|
| `status_codes.c` | has the sentence of each status |
| `error_text.c` | writes the whole sentence of an error |
| `build.c` | looks for a tag in the text of a commit |
| `error.c` | fills the error of a call, says what an answer of libfile means here, and refuses a path that leads to no file |
| `form.c` | knows what each text of a record may hold |
| `check.c` | checks a whole record, and calculates the SHA-256 of its settings |
| `write.c` | writes a record that was checked |
| `reading.c` | keeps the memory of a record that was read |
| `read.c` | takes the text of a file apart, line by line |
| `files.c` | keeps the list of files, and hashes each one before and after it is read |

So `provenance_write()` in `write.c` lets `check.c` look at every text first. Then libfile opens a
draft beside the path, the lines go into it, and the draft gets the name of the record only when
every write has worked. `provenance_read()` in `read.c` lets libfile read the whole text, and cuts
it into lines where it stands, so the facts of the record are places in this one text. Each line has
to pass the same check of `form.c` that it passed when it was written. The rest behind `config:` is
the settings, and `check.c` calculates their SHA-256 once more.

## Contributing

Bug reports and pull requests are welcome.

1. Fork the repository, and create a branch for your change.
2. Make the change with a test for it, and run `.github/build.sh`, which builds the library and runs
   the tests.
3. Open a pull request that says what you changed and why.

What you send in comes under Apache-2.0 too, as section 5 of the license says.

## License

[Apache License 2.0](LICENSE). You may use, change and pass on the library, also in a program that
is closed or sold. The license, the copyright lines and [NOTICE](NOTICE) have to stay with it, and a
file that you change has to say so.

To credit the library, name it with its author and its address:

> libprovenance by Adrián Morelos,
> https://github.com/adrian-tech-enthusiast/libprovenance

[CITATION.cff](CITATION.cff) has the same for a program that writes a list of references.

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>
