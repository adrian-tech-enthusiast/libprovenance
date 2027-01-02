# Upgrading libprovenance

What a program has to change for each new major version of libprovenance, with the newest first.

## From version 1 to version 2

Records stay as they are: version 2 writes the same bytes, and reads each file of version 1.

The compiler finds nothing here:

- **A list that is NULL is refused** by `provenance_files_read()`, `provenance_files_add()` and
  `provenance_files_add_text()`. They give `PROVENANCE_BAD_ARGUMENT`, with the new part
  `PROVENANCE_PART_LIST`, and the function that reads the file isn't called. Version 1 took NULL for
  "nobody asks for the list". So a program that overlooked that `provenance_files_create()` had no
  memory wrote a record without its files. Look at each place that gives NULL on purpose, and make a
  list for it:

  | | Code |
  |---|---|
  | Version 1 | `status = provenance_files_read(NULL, &request, &error);` |
  | Version 2 | `struct provenance_files *files = provenance_files_create();`<br>`status = provenance_files_read(files, &request, &error);`<br>`provenance_files_destroy(&files);` |

  There is nothing to check after the first line: without memory, the second one refuses the list.
  `provenance_files_count()`, `provenance_files_entries()` and `provenance_files_destroy()` still
  take NULL for an empty list.

- **The sentence of an error begins with a small letter,** because a program has words of its own in
  front of it. The point at the end stays. Look at a program that compares such a sentence, or that
  writes it at the start of a line:

  | | Sentence |
  |---|---|
  | Version 1 | `Error: prices.csv: There is no such file or folder.` |
  | Version 2 | `Error: prices.csv: there is no such file or folder.` |

  `provenance_status_text()` gives the same sentences as before, with a capital letter.
