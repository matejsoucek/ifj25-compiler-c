#include <gtest/gtest.h>

extern "C" {
#include "../../../src/symtable.h"
}

class SymtableFindTest : public ::testing::Test {
protected:
    hash_table *htab;

    void SetUp() override {
        htab = hash_table_init(10);
        h_item *item1 = hash_table_init_item("key1", true, T_VAR, DT_NUM, false, 0, nullptr, nullptr);
        h_item *item2 = hash_table_init_item("key2", true, T_VAR, DT_STRING, false, 0, nullptr, nullptr);
        hash_table_insert(&htab, item1);
        hash_table_insert(&htab, item2);
    }

    void TearDown() override {
        hash_table_free(htab);
    }
};

TEST_F(SymtableFindTest, FindExistingItem) {
    h_item *found_item = hash_table_find(htab, "key1", 0);
    ASSERT_NE(found_item, nullptr);
    EXPECT_STREQ(found_item->key, "key1");
}

TEST_F(SymtableFindTest, FindAnotherExistingItem) {
    h_item *found_item = hash_table_find(htab, "key2", 0);
    ASSERT_NE(found_item, nullptr);
    EXPECT_STREQ(found_item->key, "key2");
}

TEST_F(SymtableFindTest, FindNonExistingItem) {
    h_item *found_item = hash_table_find(htab, "key3", 0);
    EXPECT_EQ(found_item, nullptr);
}

