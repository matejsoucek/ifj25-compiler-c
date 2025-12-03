#include <gtest/gtest.h>

extern "C" {
#include "../../../src/symtable.h"
}

TEST(SymtableNewPrimeSize, GetNewPrimeSizeFromSmallPrime) {
    EXPECT_EQ(get_new_prime_size(5), 11);
}

TEST(SymtableNewPrimeSize, GetNewPrimeSizeFromSmallNonPrime) {
    EXPECT_EQ(get_new_prime_size(7), 17);
}

TEST(SymtableNewPrimeSize, GetNewPrimeSizeFromLargerNumber) {
    EXPECT_EQ(get_new_prime_size(53), 107);
}

TEST(SymtableNewPrimeSize, GetNewPrimeSizeFromAnotherLargerNumber) {
    EXPECT_EQ(get_new_prime_size(181), 367);
}

