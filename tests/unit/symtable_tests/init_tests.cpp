#include <gtest/gtest.h>

extern "C" {
#include "../../../src/symtable.h"
}

TEST(SymtableInit, InitTable_NoPrimeSize) {
    hash_table *htab = hash_table_init(24);
    ASSERT_NE(htab, nullptr);
    EXPECT_EQ(htab->size, 0);
    EXPECT_EQ(htab->arr_size, 29);
    for (size_t i = 0; i < 29; i++) {
        EXPECT_EQ(htab->items[i], nullptr);
    }
    free(htab);
}

TEST(SymtableInit, InitTable_PrimeSize) {
    hash_table *htab = hash_table_init(13);
    ASSERT_NE(htab, nullptr);
    EXPECT_EQ(htab->size, 0);
    EXPECT_EQ(htab->arr_size, 13);
    for (size_t i = 0; i < 13; i++) {
        EXPECT_EQ(htab->items[i], nullptr);
    }
    free(htab);
}

