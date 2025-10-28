#ifndef IFJ25_COMPILER_SYMTABLE_H
#define IFJ25_COMPILER_SYMTABLE_H

#include <stddef.h>

typedef enum {
    T_NONE,
    T_NUM,
    T_STRING,
    T_NULL,
    T_BOOL,
} DataType;

typedef enum {
    ITEM_VAR,
    ITEM_FUN,
    ITEM_CONST
} ItemType;

typedef struct hash_table_item_data {
} h_item;

struct h_item {
    char *key;
    ItemType i_type;
    DataType d_type;
    bool is_float;
    int argc;
    char **arg_names;
    DataType *arg_types;
};

typedef struct table {
    size_t size;
    h_item *items;
} hash_table;

//hash
size_t hash_table_get_hash(char *key);

//init
hash_table *hash_table_init(size_t);

//find
int hash_table_find(hash_table *htab, char *key);

//insert
int hash_table_insert(hash_table *htab, h_item item);

//free
int hash_table_free(hash_table *htab);


#endif //IFJ25_COMPILER_SYMTABLE_H
