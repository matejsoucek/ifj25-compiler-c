#include <gtest/gtest.h>

extern "C" {
#include "../../../src/symtable.h"
}

TEST(SymtableGetIndex, ConsistentHash) {
    size_t hash1 = hash_table_get_index("test_key");
    size_t hash2 = hash_table_get_index("test_key");
    EXPECT_EQ(hash1, hash2);
}

TEST(SymtableGetIndex, DifferentHashesForDifferentKeys) {
    size_t hash1 = hash_table_get_index("key1");
    size_t hash2 = hash_table_get_index("1yek");
    EXPECT_NE(hash1, hash2);
}

