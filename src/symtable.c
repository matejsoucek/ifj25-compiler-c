//author Oleksandr Bondar

#include "symtable.h"

/**
 * @brief Generates djb2a hash for a key.
 * @param key The key to generate hash for.
 * @return The generated djb2a hash.
 */
size_t hash_table_get_index(char *key) {
    uint32_t h = 69;
    const unsigned char *p;
    for (p = (const unsigned char *) key; *p != '\0'; p++)
        h = 65599 * h + *p;
    return h;
}

/**
 * @brief Generates djb2 hash for a key.
 * @param key The key to generate hash for.
 * @return The generated djb2 hash.
 */
size_t hash_table_get_step(char *key) {
    uint32_t h = 420;
    const unsigned char *p;

    for (p = (const unsigned char *) key; *p != '\0'; p++) {
        // h * 33 + *p
        h = ((h << 5) + h) + *p;
    }
    return h;
}

/**
 * @brief Initializes a hash table.
 * @param n The initial size of the hash table.
 * @return A pointer to the initialized hash table.
 */
hash_table *hash_table_init(size_t n) {
    while (!is_prime(n)) {
        n = n % 2 == 0 ? n + 1 : n + 2;
    }

    hash_table *htab = malloc(sizeof(hash_table));
    htab->items = malloc(n * sizeof(h_item *));

    if (htab == NULL)
        return nullptr;

    for (size_t i = 0; i < n; i++) {
        htab->items[i] = nullptr;
    }

    htab->arr_size = n;
    htab->size = 0;

    return htab;
}

/**
 * @brief Initializes a hash table item.
 * if there allocated memory
 * for the arg_names or arg_types,
 * you don't have to free this memory; this will be done
 * after you free the whole hash table
 * @param key The key of the item.
 * @param defined Whether the item is defined.
 * @param i_type The item type.
 * @param d_type The data type.
 * @param is_float Whether the item is a float.
 * @param argc The number of arguments (for functions).
 * @param arg_names The names of the arguments (for functions).
 * @param arg_types The types of the arguments (for functions).
 * @return A pointer to the initialized hash table item.
 */
h_item *hash_table_init_item(char *key,
                             bool defined,
                             ItemType i_type,
                             DataType d_type,
                             bool is_float,
                             int argc,
                             char **arg_names,
                             DataType *arg_types) {
    h_item *item = malloc(sizeof(h_item));

    if (item == nullptr) {
        return nullptr;
    }

    item->key = malloc(strlen(key) + 1);
    if (item->key == NULL) {
        free(item);
        return nullptr;
    }
    strcpy(item->key, key);
    item->defined = defined;
    item->i_type = i_type;
    item->d_type = d_type;
    item->is_float = is_float;
    item->argc = argc;
    item->arg_names = arg_names;
    item->arg_types = arg_types;

    return item;
}

/**
 * @brief Finds an item in a hash table.
 * @param htab The hash table to search in.
 * @param key The key of the item to find.
 * @return A pointer to the found item, or nullptr if not found.
 */
h_item *hash_table_find(hash_table *htab, char *key, int argc) {
    size_t idx = hash_table_get_index(key) % htab->arr_size;

    const size_t step = (hash_table_get_step(key) % (htab->arr_size - 1)) + 1;

    for (; htab->items[idx] != nullptr; idx = (step + idx) % htab->arr_size) {
        if (strcmp(htab->items[idx]->key, key) == 0 && htab->items[idx]->argc == argc) {
            return htab->items[idx];
        }
    }

    return nullptr;
}

/**
 * @brief Inserts an item into a hash table.
 * Expand hash_table if inserting new item will fill table for more than 70%
 * @param htab A pointer to hash table to insert into.
 * @param item The item to insert.
 * @return The index where the item was inserted, or -1 if the item already exists
 * or -2 on expand error or -3 on pointer error.
 */
int hash_table_insert(hash_table **htab, h_item *item) {
    if (htab == nullptr || item == nullptr) {
        return -3;
    }

    if (((((*htab)->size + 1) * 100) / (*htab)->arr_size) >= 70) {
        *htab = hash_table_expand((*htab));
        if (*htab == nullptr) {
            return -2;
        }
    }


    size_t idx = hash_table_get_index(item->key) % (*htab)->arr_size;

    const size_t step = (hash_table_get_step(item->key) % ((*htab)->arr_size - 1)) + 1;


    h_item *found_item = hash_table_find((*htab), item->key, item->argc);
    bool found = false;

    if (found_item != nullptr) {
        found = true;
        if ((found_item->i_type == T_NONE || found_item->i_type == T_GETTER
             || found_item->i_type == T_SETTER || found_item->i_type == T_FUN) &&
            found_item->defined == false) {

            for (; strcmp(((h_item *) (*htab)->items[idx])->key, found_item->key);
                   idx = (step + idx) % (*htab)->arr_size) {
            }

            if (found_item->key != nullptr) {
                free(found_item->key);
                found_item->key = nullptr;
            }
            if (found_item->arg_names != nullptr) {
                for (int j = 0; j < found_item->argc; j++) {
                    if (found_item->arg_names[j] != nullptr) {
                        free(found_item->arg_names[j]);
                        found_item->arg_names[j] = nullptr;
                    }
                }
                free(found_item->arg_names);
                found_item->arg_names = nullptr;
            }
            if (found_item->arg_types != nullptr) {
                free(found_item->arg_types);
                found_item->arg_types = nullptr;
            }
            free(found_item);
            found_item = nullptr;
            (*htab)->size--;
        } else if (item->i_type == found_item->i_type) {
            return -1;
        }
    }

    if (found == false) {
        for (; (*htab)->items[idx] != nullptr; idx = (step + idx) % (*htab)->arr_size) {
        }
    }

    (*htab)->items[idx] = item;

    (*htab)->size++;

    return (int) idx;
}

/**
 * @brief Frees a hash table.
 * @param htab The hash table to free.
 * @return 1 on success, -1 on failure.
 */
int hash_table_free(hash_table *htab) {
    if (htab == nullptr) {
        return 1;
    }

    for (size_t i = 0; i < htab->arr_size; i++) {
        hash_table_free_item(htab->items[i]);
    }
    free(htab->items);
    free(htab);
    htab = nullptr;
    return 1;
}

void hash_table_free_item(h_item *item) {
    if (item != nullptr) {
        if (item->key != nullptr) {
            free(item->key);
            item->key = nullptr;
        }
        if (item->arg_names != nullptr) {
            for (int j = 0; j < item->argc; j++) {
                if (item->arg_names[j] != nullptr) {
                    free(item->arg_names[j]);
                    item->arg_names[j] = nullptr;
                }
            }
            free(item->arg_names);
            item->arg_names = nullptr;
        }
        if (item->arg_types != nullptr) {
            free(item->arg_types);
            item->arg_types = nullptr;
        }
        free(item);
        item = nullptr;
    }
}

/**
 * @brief Expands a hash table.
 * @param htab The hash table to expand.
 * @return A pointer to the new, expanded hash table.
 */
hash_table *hash_table_expand(hash_table *htab) {
    hash_table *new_table = hash_table_init(get_new_prime_size(htab->arr_size));

    if (new_table == nullptr) {
        return nullptr;
    }

    for (size_t idx = 0; idx < htab->arr_size; idx++) {
        if (htab->items[idx] != nullptr) {
            hash_table_insert(&new_table, htab->items[idx]);
        }
    }

    free(htab->items);
    free(htab);

    return new_table;
}

/**
 * @brief Gets a new prime size for a hash table.
 * @param size The current size of the hash table.
 * @return The new prime size.
 */
size_t get_new_prime_size(size_t size) {
    size_t new_size = size * 2;
    for (; !is_prime(new_size); new_size++) {
    }
    return new_size;
}

/**
 * @brief Checks if a number is prime.
 * @param num The number to check.
 * @return True if the number is prime, false otherwise.
 */
bool is_prime(size_t num) {
    if (num <= 1) return false;
    if (num <= 3) return true;
    if (num % 2 == 0 || num % 3 == 0) return false;

    for (size_t i = 5; i * i <= num; i = i + 6) {
        if (num % i == 0 || num % (i + 2) == 0) {
            return false;
        }
    }
    return true;
}

int hash_table_set_value(hash_table *htab, char *key,
                         bool defined,
                         ItemType i_type,
                         DataType d_type,
                         bool is_float,
                         int argc) {
    h_item *item = hash_table_find(htab, key, argc);

    if (item == nullptr) { return 1; }

    item->defined = defined;
    item->i_type = i_type;
    item->d_type = d_type;
    item->is_float = is_float;

    return 0;
}
