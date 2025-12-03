#include <gtest/gtest.h>

extern "C" {
#include "../../../src/symtable.h"
}

class SymtableInsertTest : public ::testing::Test {
protected:
    hash_table *htab;

    void SetUp() override {
        htab = hash_table_init(10);
    }

    void TearDown() override {
        hash_table_free(htab);
    }
};

TEST_F(SymtableInsertTest, InsertSingleItem) {
    h_item *item = hash_table_init_item("key1", true, T_VAR, DT_NUM, false, 0, nullptr, nullptr);
    int result = hash_table_insert(&htab, item);
    EXPECT_NE(result, -1);
    EXPECT_EQ(htab->size, 1);
    h_item *found_item = hash_table_find(htab, "key1", 0);
    EXPECT_EQ(found_item, item);
}

TEST_F(SymtableInsertTest, InsertMultipleItems) {
    h_item *item1 = hash_table_init_item("key1", true, T_VAR, DT_NUM, false, 0, nullptr, nullptr);
    h_item *item2 = hash_table_init_item("key2", true, T_VAR, DT_STRING, false, 0, nullptr, nullptr);
    hash_table_insert(&htab, item1);
    hash_table_insert(&htab, item2);
    EXPECT_EQ(htab->size, 2);
    EXPECT_EQ(hash_table_find(htab, "key1", 0), item1);
    EXPECT_EQ(hash_table_find(htab, "key2", 0), item2);
}

TEST_F(SymtableInsertTest, InsertDuplicateItem) {
    h_item *item1 = hash_table_init_item("key1", true, T_VAR, DT_NUM, false, 0, nullptr, nullptr);
    h_item *item2 = hash_table_init_item("key1", false, T_VAR, DT_NONE, false, 0, nullptr, nullptr);
    hash_table_insert(&htab, item1);
    int result = hash_table_insert(&htab, item2);
    EXPECT_EQ(result, -1);
    EXPECT_EQ(htab->size, 1);
    h_item *found_item = hash_table_find(htab, "key1", 0);
    EXPECT_EQ(found_item, item1);
    free(item2->key);
    free(item2);
}
