#ifndef DB_H
#define DB_H

#include <stddef.h>

// Database error codes
typedef enum {
    DB_SUCCESS = 0,
    DB_ERROR = -1,
    DB_KEY_NOT_FOUND = -2,
    DB_MEMORY_ERROR = -3,
    DB_FILE_ERROR = -4
} db_error_t;

// Forward declaration of the database structure
typedef struct db_t db_t;

// Public API functions
db_t* db_open(const char* filename);
void db_close(db_t* db);
db_error_t db_put(db_t* db, const char* key, const char* value);
char* db_get(db_t* db, const char* key);
db_error_t db_delete(db_t* db, const char* key);

#endif // DB_H