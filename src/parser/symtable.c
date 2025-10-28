#include "symtable.h"

//hash
size_t hash_table_get_hash(char *key) {
    uint32_t h = 0;
    const unsigned char *p;
    for (p = (const unsigned char *) key; *p != '\0'; p++)
        h = 65599 * h + *p;
    return h;
}

//init
hash_table *hash_table_init(size_t n) {
    hash_table *htab = malloc(sizeof(hash_table) + n * sizeof(h_item *));

    if (htab == NULL)
        return nullptr;

    for (size_t i = 0; i < n; i++) {
        htab->items[i] = nullptr;
    }

    htab->arr_size = n;
    htab->size = 0;

    return htab;
}

//find
int hash_table_find(hash_table *htab, char *key) {
}

//insert
int hash_table_insert(hash_table *htab, h_item item) {
}

//free
int hash_table_free(hash_table *htab) {
}
