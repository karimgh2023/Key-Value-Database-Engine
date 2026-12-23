# Key-Value Database Engine

A small key-value store written from scratch in C. Data lives in a hash table in memory and is saved to a binary file, so it survives between runs.

```console
$ ./kvdb mydata.db put name "John Doe"
Successfully stored: name = John Doe
$ ./kvdb mydata.db get name
John Doe
$ ./kvdb mydata.db delete name
Successfully deleted: name
```

## How it works

| Concern | Approach |
|---|---|
| Hashing | djb2 string hash, 1,024 buckets at start |
| Collisions | Separate chaining (linked list per bucket) |
| Growth | Table doubles and rehashes when the load factor exceeds 0.7 |
| Persistence | Entry count, then length-prefixed keys and values; loaded on open, rewritten on each change |
| Errors | Typed error codes (`db_error_t`) returned by the API |

## Build and run

Requires `gcc` and `make` on Linux, macOS or WSL.

```bash
git clone https://github.com/karimgh2023/Key-Value-Database-Engine.git
cd Key-Value-Database-Engine
make
./kvdb mydata.db help
```

## C API

```c
db_t*      db_open(const char* filename);
db_error_t db_put(db_t* db, const char* key, const char* value);
char*      db_get(db_t* db, const char* key);   /* caller frees the result */
db_error_t db_delete(db_t* db, const char* key);
void       db_close(db_t* db);
```

## Limitations

- The whole file is rewritten on every change, so writes slow down as the data grows. An append-only log would fix this.
- Single process only: there is no file locking.
- The file format depends on the machine's word size and byte order.

## Structure

```
db.h      Public API and error codes
db.c      Hash table and persistence
main.c    Command-line interface
```
