#include <gtest/gtest.h>

extern "C" {
#include "../../../src/symtable.h"
}

TEST(SymtableIsPrime, TestPrimeNumbers) {
    EXPECT_TRUE(is_prime(2));
    EXPECT_TRUE(is_prime(3));
    EXPECT_TRUE(is_prime(5));
    EXPECT_TRUE(is_prime(7));
    EXPECT_TRUE(is_prime(11));
    EXPECT_TRUE(is_prime(13));
    EXPECT_TRUE(is_prime(97));
}

TEST(SymtableIsPrime, TestNonPrimeNumbers) {
    EXPECT_FALSE(is_prime(0));
    EXPECT_FALSE(is_prime(1));
    EXPECT_FALSE(is_prime(4));
    EXPECT_FALSE(is_prime(6));
    EXPECT_FALSE(is_prime(8));
    EXPECT_FALSE(is_prime(9));
    EXPECT_FALSE(is_prime(10));
    EXPECT_FALSE(is_prime(100));
}

