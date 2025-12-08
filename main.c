#include "db.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

void print_usage() {
    printf("Key-Value Database CLI\n");
    printf("Usage: %s <database_file> [command] [args...]\n", "kvdb");
    printf("\nCommands:\n");
    printf("  put <key> <value>    - Store a key-value pair\n");
    printf("  get <key>           - Retrieve a value by key\n");
    printf("  delete <key>        - Delete a key-value pair\n");
    printf("  list                - List all key-value pairs\n");
    printf("  help                - Show this help message\n");
}

void list_database(db_t* db) {
    printf("Database contents:\n");
    printf("----------------\n");
    
    int count = 0;
    for (size_t i = 0; i < db->capacity; i++) {
        entry_t* entry = db->table[i];
        while (entry) {
            printf("%s: %s\n", entry->key, entry->value);
            count++;
            entry = entry->next;
        }
    }
    
    if (count == 0) {
        printf("Database is empty\n");
    } else {
        printf("----------------\n");
        printf("Total: %d entries\n", count);
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        print_usage();
        return 1;
    }
    
    const char* db_file = argv[1];
    db_t* db = db_open(db_file);
    if (!db) {
        fprintf(stderr, "Error: Could not open database file '%s'\n", db_file);
        return 1;
    }
    
    if (argc == 2) {
        // No command, just list database contents
        list_database(db);
        db_close(db);
        return 0;
    }
    
    const char* command = argv[2];
    
    if (strcmp(command, "put") == 0) {
        if (argc != 5) {
            fprintf(stderr, "Usage: %s put <key> <value>\n", argv[0]);
            db_close(db);
            return 1;
        }
        
        const char* key = argv[3];
        const char* value = argv[4];
        
        db_error_t result = db_put(db, key, value);
        if (result == DB_SUCCESS) {
            printf("Successfully stored: %s = %s\n", key, value);
        } else {
            fprintf(stderr, "Error: Could not store key-value pair (code: %d)\n", result);
        }
    } 
    else if (strcmp(command, "get") == 0) {
        if (argc != 4) {
            fprintf(stderr, "Usage: %s get <key>\n", argv[0]);
            db_close(db);
            return 1;
        }
        
        const char* key = argv[3];
        char* value = db_get(db, key);
        
        if (value) {
            printf("%s\n", value);
            free(value);
        } else {
            printf("Key not found: %s\n", key);
        }
    } 
    else if (strcmp(command, "delete") == 0) {
        if (argc != 4) {
            fprintf(stderr, "Usage: %s delete <key>\n", argv[0]);
            db_close(db);
            return 1;
        }
        
        const char* key = argv[3];
        db_error_t result = db_delete(db, key);
        
        if (result == DB_SUCCESS) {
            printf("Successfully deleted: %s\n", key);
        } else if (result == DB_KEY_NOT_FOUND) {
            printf("Key not found: %s\n", key);
        } else {
            fprintf(stderr, "Error deleting key (code: %d)\n", result);
        }
    } 
    else if (strcmp(command, "list") == 0) {
        list_database(db);
    } 
    else if (strcmp(command, "help") == 0) {
        print_usage();
    } 
    else {
        fprintf(stderr, "Unknown command: %s\n", command);
        print_usage();
    }
    
    db_close(db);
    return 0;
}