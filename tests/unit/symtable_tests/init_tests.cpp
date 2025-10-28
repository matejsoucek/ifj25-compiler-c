#include <gtest/gtest.h>

extern "C" {
#include "parser/symtable.h"
}

TEST(SymtableInit, InitTable) {
    hash_table *htab = hash_table_init(10);
    ASSERT_NE(htab, nullptr);
    EXPECT_EQ(htab->size, 0);
    EXPECT_EQ(htab->arr_size, 10);
    for (size_t i = 0; i < 10; i++) {
        EXPECT_EQ(htab->items[i], nullptr);
    }
    free(htab);
}

