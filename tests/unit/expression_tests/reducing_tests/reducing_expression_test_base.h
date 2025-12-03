//
// Created by filipv on 10.11.25.
//

#ifndef IFJ25_COMPILER_REDUCINGEXPRESSIONTESTBASE_H
#define IFJ25_COMPILER_REDUCINGEXPRESSIONTESTBASE_H

#include <gtest/gtest.h>

extern "C" {
    #include "../../../../src/list.h"
}

/**
 * @brief Base fixture for tests that require a pre-populated parser stack.
 *
 * this fixture initializes a 'stack' (ListPtr) and populates it with
 * a BOTTOM token and a HANDLE token before each test.
 * It automatically cleans up the stack after each test.
 */
class ReducingExpressionTestBase : public ::testing::Test {
protected:
    ListPtr stack = nullptr;

    /**
     * @brief Sets up the stack for each test.
     */
    void SetUp() override;

    /**
     * @brief Frees the stack after each test.
     */
    void TearDown() override;
};


#endif //IFJ25_COMPILER_REDUCINGEXPRESSIONTESTBASE_H