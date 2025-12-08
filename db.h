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

// Database handle structure (opaque to users)
typedef struct db_t db_t;

// Create or open a database file
// Returns NULL on failure
db_t* db_open(const char* filename);

// Close the database and free resources
void db_close(db_t* db);

// Store a key-value pair
// Returns DB_SUCCESS on success, error code on failure
db_error_t db_put(db_t* db, const char* key, const char* value);

// Retrieve a value by key
// Returns NULL if key not found or on error
// Caller is responsible for freeing the returned string
char* db_get(db_t* db, const char* key);

// Delete a key-value pair
// Returns DB_SUCCESS on success, error code on failure
db_error_t db_delete(db_t* db, const char* key);

#endif // DB_H