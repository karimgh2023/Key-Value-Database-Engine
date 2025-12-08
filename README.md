Key-Value Database Engine
===========================
A simple, file-backed key-value database implemented in C.

Features
--------
Persistent storage: Data is saved to disk and loaded on startup
Hash table implementation: Efficient key-value storage with collision handling
Automatic resizing: Hash table resizes when load factor exceeds 0.7
Command-line interface: Easy to use CLI for database operations
Error handling: Comprehensive error codes and messages
Memory management: Proper allocation and freeing of resources

Build Instructions
------------------
# Clone the repositorygit clone <repository-url>cd keyvalue-db# Build the projectmake# Run the database./kvdb mydatabase.db

Usage
-----
# Store data
./kvdb mydatabase.db put name "John Doe"

# Retrieve data
./kvdb mydatabase.db get name

# Delete data
./kvdb mydatabase.db delete name

# Show help
./kvdb mydatabase.db help

API 
-----
Database Operations : 


db_t* db_open(const char* filename);
void db_close(db_t* db);
db_error_t db_put(db_t* db, const char* key, const char* value);
char* db_get(db_t* db, const char* key);
db_error_t db_delete(db_t* db, const char* key);

Error Codes
---------
DB_SUCCESS: Operation completed successfully
DB_ERROR: General error
DB_KEY_NOT_FOUND: Key not found in database
DB_MEMORY_ERROR: Memory allocation failed
DB_FILE_ERROR: File operation failed

Project Structure
------------------ 
keyvalue-db/
├── db.h          # Header file with function declarations
├── db.c          # Implementation with hash table and persistence
├── main.c        # Command-line interface
├── Makefile      # Build configuration
└── README.md     # Project documentation

Contributing   
---------------
Contributions are welcome! Please fork the repository and submit a pull request with your changes.