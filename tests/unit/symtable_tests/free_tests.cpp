#include <gtest/gtest.h>

extern "C" {
#include "parser/symtable.h"
}

class SymtableFreeTest : public ::testing::Test {
protected:
    hash_table *htab;

    void SetUp() override {
        htab = hash_table_init(10);
        h_item *item1 = hash_table_init_item("key1", true, T_VAR, DT_NUM, false, 0, nullptr, nullptr);
        h_item *item2 = hash_table_init_item("key2", true, T_VAR, DT_STRING, false, 0, nullptr, nullptr);
        hash_table_insert(&htab, item1);
        hash_table_insert(&htab, item2);
    }
};

TEST_F(SymtableFreeTest, FreeTable) {
    int result = hash_table_free(htab);
    EXPECT_EQ(result, 1);
}

TEST_F(SymtableFreeTest, FreeNullTable) {
    int result = hash_table_free(nullptr);
    EXPECT_EQ(result, -1);
}

TEST_F(SymtableFreeTest, FreeTableWithFunctionItem) {
    int argc = 2;
    char **arg_names = (char **) malloc(sizeof(char *) * argc);
    arg_names[0] = (char *) malloc(5);
    strcpy(arg_names[0], "arg1");
    arg_names[1] = (char *) malloc(5);
    strcpy(arg_names[1], "arg2");

    DataType *arg_types = (DataType *) malloc(sizeof(DataType) * argc);
    arg_types[0] = DT_NUM;
    arg_types[1] = DT_STRING;

    h_item *item = hash_table_init_item("my_func", true, T_FUN, DT_NONE, false, argc, arg_names, arg_types);
    hash_table_insert(&htab, item);

    int result = hash_table_free(htab);
    EXPECT_EQ(result, 1);
    // The test passes if free runs without memory errors.
}
