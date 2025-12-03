#include <gtest/gtest.h>

extern "C" {
#include "../../../src/symtable.h"
}

class SymtableExpandTest : public ::testing::Test {
protected:
    hash_table *htab;

    void SetUp() override {
        htab = hash_table_init(5);
        h_item *item1 = hash_table_init_item("key1", true, T_VAR, DT_NUM, false, 0, nullptr, nullptr);
        h_item *item2 = hash_table_init_item("key2", true, T_VAR, DT_STRING, false, 0, nullptr, nullptr);
        h_item *item3 = hash_table_init_item("key3", true, T_VAR, DT_BOOL, false, 0, nullptr, nullptr);
        hash_table_insert(&htab, item1);
        hash_table_insert(&htab, item2);
        hash_table_insert(&htab, item3);
    }

    void TearDown() override {
        hash_table_free(htab);
    }
};

TEST_F(SymtableExpandTest, ExpandTable) {
    EXPECT_EQ(htab->size, 3);
    EXPECT_EQ(htab->arr_size, 5);
    h_item *item4 = hash_table_init_item("key4", true, T_VAR, DT_NULL, false, 0, nullptr, nullptr);
    hash_table_insert(&htab, item4);
    EXPECT_EQ(htab->size, 4);
    EXPECT_EQ(htab->arr_size, 11);
    EXPECT_NE(hash_table_find(htab, "key1", 0), nullptr);
    EXPECT_NE(hash_table_find(htab, "key2", 0), nullptr);
    EXPECT_NE(hash_table_find(htab, "key3", 0), nullptr);
    EXPECT_NE(hash_table_find(htab, "key4", 0), nullptr);
}
