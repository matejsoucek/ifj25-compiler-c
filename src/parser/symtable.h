// author Oleksandr Bondar

#ifndef IFJ25_COMPILER_SYMTABLE_H
#define IFJ25_COMPILER_SYMTABLE_H

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>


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
    T_NONE,
    T_SETTER,
    T_GETTER
} ItemType;

typedef struct hash_table_item_data {
    char *key;
    bool defined;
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
size_t hash_table_get_index(char *key);

size_t hash_table_get_step(char *key);

//init
hash_table *hash_table_init(size_t);

//init_item
h_item *hash_table_init_item(char *key,
                             bool defined,
                             ItemType i_type,
                             DataType d_type,
                             bool is_float,
                             int argc,
                             char **arg_names,
                             DataType *arg_types);

//find
h_item *hash_table_find(hash_table *htab, char *key, int argc);

//insert
int hash_table_insert(hash_table **htab, h_item *item);

//free
int hash_table_free(hash_table *htab);

//expand
hash_table *hash_table_expand(hash_table *htab);

//get_new_size
size_t get_new_prime_size(size_t size);

//is_prime
bool is_prime(size_t num);

// set values in existing item
// return 0 on success
int hash_table_set_value(hash_table *htab, char *key,
                         bool defined,
                         ItemType i_type,
                         DataType d_type,
                         bool is_float,
                         int argc);


void hash_table_free_item(h_item *item);

#endif //IFJ25_COMPILER_SYMTABLE_H
