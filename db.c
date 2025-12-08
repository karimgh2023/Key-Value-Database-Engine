#include "db.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h> // For ftruncate

// Simple hash function for strings
static unsigned int hash(const char* str) {
    unsigned int hash = 5381;
    int c;
    while ((c = *str++)) {
        hash = ((hash << 5) + hash) + c; // hash * 33 + c
    }
    return hash;
}

// Hash table entry (key-value pair)
typedef struct entry_t {
    char* key;
    char* value;
    struct entry_t* next; // For handling collisions
} entry_t;

// Database structure
struct db_t {
    entry_t** table;      // Hash table
    size_t capacity;      // Number of buckets
    size_t size;          // Number of entries
    FILE* file;           // File handle for persistence
};

// Create a new entry
static entry_t* create_entry(const char* key, const char* value) {
    entry_t* entry = malloc(sizeof(entry_t));
    if (!entry) return NULL;
    
    entry->key = strdup(key);
    entry->value = strdup(value);
    entry->next = NULL;
    
    if (!entry->key || !entry->value) {
        free(entry->key);
        free(entry->value);
        free(entry);
        return NULL;
    }
    
    return entry;
}

// Free an entry
static void free_entry(entry_t* entry) {
    if (entry) {
        free(entry->key);
        free(entry->value);
        free(entry);
    }
}

// Initialize hash table
static bool init_table(db_t* db, size_t capacity) {
    db->table = calloc(capacity, sizeof(entry_t*));
    if (!db->table) return false;
    
    db->capacity = capacity;
    db->size = 0;
    return true;
}

// Find an entry in the hash table
static entry_t* find_entry(db_t* db, const char* key) {
    unsigned int index = hash(key) % db->capacity;
    entry_t* entry = db->table[index];
    
    while (entry) {
        if (strcmp(entry->key, key) == 0) {
            return entry;
        }
        entry = entry->next;
    }
    
    return NULL;
}

// Resize the hash table (double the capacity)
static bool resize_table(db_t* db) {
    size_t new_capacity = db->capacity * 2;
    entry_t** new_table = calloc(new_capacity, sizeof(entry_t*));
    if (!new_table) return false;
    
    // Rehash all entries
    for (size_t i = 0; i < db->capacity; i++) {
        entry_t* entry = db->table[i];
        while (entry) {
            entry_t* next = entry->next;
            
            unsigned int new_index = hash(entry->key) % new_capacity;
            entry->next = new_table[new_index];
            new_table[new_index] = entry;
            
            entry = next;
        }
    }
    
    free(db->table);
    db->table = new_table;
    db->capacity = new_capacity;
    return true;
}

// Insert or update an entry
static bool insert_entry(db_t* db, entry_t* new_entry) {
    // Check if we need to resize (load factor > 0.7)
    if ((double)db->size / db->capacity > 0.7) {
        if (!resize_table(db)) {
            return false;
        }
    }
    
    unsigned int index = hash(new_entry->key) % db->capacity;
    entry_t* existing = db->table[index];
    
    // Check if key already exists
    entry_t* prev = NULL;
    entry_t* current = existing;
    while (current) {
        if (strcmp(current->key, new_entry->key) == 0) {
            // Key exists, update value
            free(current->value);
            current->value = strdup(new_entry->value);
            free_entry(new_entry); // We don't need the new entry anymore
            return current->value != NULL;
        }
        prev = current;
        current = current->next;
    }
    
    // Key doesn't exist, insert at beginning of list
    new_entry->next = existing;
    db->table[index] = new_entry;
    db->size++;
    return true;
}

// Save database to file
static bool save_to_file(db_t* db) {
    if (!db->file) return false;
    
    // Rewind to beginning of file
    if (fseek(db->file, 0, SEEK_SET) != 0) return false;
    
    // Write number of entries
    if (fwrite(&db->size, sizeof(size_t), 1, db->file) != 1) return false;
    
    // Write each entry
    for (size_t i = 0; i < db->capacity; i++) {
        entry_t* entry = db->table[i];
        while (entry) {
            size_t key_len = strlen(entry->key) + 1;
            size_t value_len = strlen(entry->value) + 1;
            
            // Write key length, key, value length, value
            if (fwrite(&key_len, sizeof(size_t), 1, db->file) != 1) return false;
            if (fwrite(entry->key, sizeof(char), key_len, db->file) != key_len) return false;
            if (fwrite(&value_len, sizeof(size_t), 1, db->file) != 1) return false;
            if (fwrite(entry->value, sizeof(char), value_len, db->file) != value_len) return false;
            
            entry = entry->next;
        }
    }
    
    // Truncate file to remove any old data
    if (ftruncate(fileno(db->file), ftell(db->file)) != 0) return false;
    
    return true;
}

// Load database from file
static bool load_from_file(db_t* db) {
    if (!db->file) return false;
    
    // Get file size
    if (fseek(db->file, 0, SEEK_END) != 0) return false;
    long file_size = ftell(db->file);
    if (file_size <= 0) return true; // Empty file
    
    // Rewind to beginning
    if (fseek(db->file, 0, SEEK_SET) != 0) return false;
    
    // Read number of entries
    size_t num_entries;
    if (fread(&num_entries, sizeof(size_t), 1, db->file) != 1) return false;
    
    // Read each entry
    for (size_t i = 0; i < num_entries; i++) {
        size_t key_len, value_len;
        
        // Read key length
        if (fread(&key_len, sizeof(size_t), 1, db->file) != 1) return false;
        char* key = malloc(key_len);
        if (!key) return false;
        
        // Read key
        if (fread(key, sizeof(char), key_len, db->file) != key_len) {
            free(key);
            return false;
        }
        
        // Read value length
        if (fread(&value_len, sizeof(size_t), 1, db->file) != 1) {
            free(key);
            return false;
        }
        char* value = malloc(value_len);
        if (!value) {
            free(key);
            return false;
        }
        
        // Read value
        if (fread(value, sizeof(char), value_len, db->file) != value_len) {
            free(key);
            free(value);
            return false;
        }
        
        // Insert into database
        entry_t* entry = create_entry(key, value);
        if (!entry) {
            free(key);
            free(value);
            return false;
        }
        
        if (!insert_entry(db, entry)) {
            free_entry(entry);
            return false;
        }
        
        free(key);
        free(value);
    }
    
    return true;
}

// Public API functions
db_t* db_open(const char* filename) {
    db_t* db = malloc(sizeof(db_t));
    if (!db) return NULL;
    
    // Initialize with default capacity
    if (!init_table(db, 1024)) {
        free(db);
        return NULL;
    }
    
    // Open file for persistence
    db->file = fopen(filename, "rb+");
    if (!db->file) {
        // File doesn't exist, create it
        db->file = fopen(filename, "wb+");
        if (!db->file) {
            free(db->table);
            free(db);
            return NULL;
        }
    } else {
        // Load existing data from file
        if (!load_from_file(db)) {
            // If loading fails, clear the database
            for (size_t i = 0; i < db->capacity; i++) {
                entry_t* entry = db->table[i];
                while (entry) {
                    entry_t* next = entry->next;
                    free_entry(entry);
                    entry = next;
                }
            }
            db->size = 0;
        }
    }
    
    return db;
}

void db_close(db_t* db) {
    if (!db) return;
    
    // Save database to file before closing
    if (db->file) {
        save_to_file(db);
    }
    
    // Free all entries
    for (size_t i = 0; i < db->capacity; i++) {
        entry_t* entry = db->table[i];
        while (entry) {
            entry_t* next = entry->next;
            free_entry(entry);
            entry = next;
        }
    }
    
    free(db->table);
    if (db->file) fclose(db->file);
    free(db);
}

db_error_t db_put(db_t* db, const char* key, const char* value) {
    if (!db || !key || !value) return DB_ERROR;
    
    entry_t* entry = create_entry(key, value);
    if (!entry) return DB_MEMORY_ERROR;
    
    if (!insert_entry(db, entry)) {
        free_entry(entry);
        return DB_MEMORY_ERROR;
    }
    
    // Save changes to file
    if (db->file && !save_to_file(db)) {
        // If save fails, remove the entry
        db_delete(db, key);
        return DB_FILE_ERROR;
    }
    
    return DB_SUCCESS;
}

char* db_get(db_t* db, const char* key) {
    if (!db || !key) return NULL;
    
    entry_t* entry = find_entry(db, key);
    if (!entry) return NULL;
    
    return strdup(entry->value); // Caller must free this
}

db_error_t db_delete(db_t* db, const char* key) {
    if (!db || !key) return DB_ERROR;
    
    unsigned int index = hash(key) % db->capacity;
    entry_t* entry = db->table[index];
    entry_t* prev = NULL;
    
    while (entry) {
        if (strcmp(entry->key, key) == 0) {
            // Found the entry
            if (prev) {
                prev->next = entry->next;
            } else {
                db->table[index] = entry->next;
            }
            
            free_entry(entry);
            db->size--;
            
            // Save changes to file
            if (db->file && !save_to_file(db)) {
                return DB_FILE_ERROR;
            }
            
            return DB_SUCCESS;
        }
        prev = entry;
        entry = entry->next;
    }
    
    return DB_KEY_NOT_FOUND; // Key not found
}