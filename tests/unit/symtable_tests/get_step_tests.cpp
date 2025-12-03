#include <gtest/gtest.h>

extern "C" {
#include "../../../src/symtable.h"
}

TEST(SymtableGetStep, ConsistentStep) {
    size_t step1 = hash_table_get_step("test_key");
    size_t step2 = hash_table_get_step("test_key");
    EXPECT_EQ(step1, step2);
}

TEST(SymtableGetStep, DifferentStepsForDifferentKeys) {
    size_t step1 = hash_table_get_step("key1");
    size_t step2 = hash_table_get_step("1yek");
    EXPECT_NE(step1, step2);
}

