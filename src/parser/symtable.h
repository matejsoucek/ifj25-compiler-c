#ifndef IFJ25_COMPILER_SYMTABLE_H
#define IFJ25_COMPILER_SYMTABLE_H

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

typedef enum {
    DT_NONE,
    DT_NUM,
    DT_STRING,
    DT_NULL,
    DT_BOOL,
} DataType;

typedef enum {
    T_VAR,
    T_FUN,
    T_CONST,
    T_NONE
} ItemType;

typedef struct hash_table_item_data {
    char *key;
    bool declared;
    ItemType i_type;
    DataType d_type;
    bool is_float;
    int argc;
    char **arg_names;
    DataType *arg_types;
} h_item;

typedef struct table {
    size_t size;
    size_t arr_size;
    h_item *items[];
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
