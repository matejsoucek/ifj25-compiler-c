#include <gtest/gtest.h>

extern "C" {
#include "../../../src/symtable.h"
}

TEST(SymtableInitItem, InitSimpleItem) {
    char key[] = "test_key";
    h_item *item = hash_table_init_item(key, true, T_VAR, DT_NUM, false, 0, nullptr, nullptr);
    ASSERT_NE(item, nullptr);
    EXPECT_STREQ(item->key, key);
    EXPECT_TRUE(item->defined);
    EXPECT_EQ(item->i_type, T_VAR);
    EXPECT_EQ(item->d_type, DT_NUM);
    EXPECT_FALSE(item->is_float);
    EXPECT_EQ(item->argc, 0);
    EXPECT_EQ(item->arg_names, nullptr);
    EXPECT_EQ(item->arg_types, nullptr);
    free(item->key);
    free(item);
}
