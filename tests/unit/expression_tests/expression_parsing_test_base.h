//
// Created by filipv on 10.11.25.
//

#ifndef IFJ25_COMPILER_EXPRESSIONPARSINGTESTBASE_H
#define IFJ25_COMPILER_EXPRESSIONPARSINGTESTBASE_H

#include <gtest/gtest.h>

extern "C" {
    #include "../../../src/parser.h"
#include "../../../src/precedence_analysis.h"
}

class ExpressionParsingTestBase : public ::testing::Test {
protected:
    ParserPtr parser = nullptr;
    ListPtr tokens = nullptr;

    /**
     * @brief Sets up the parser for each test.
     */
    void SetUp() override;

    /**
     * @brief Frees the parser after each test.
     */
    void TearDown() override;
};


#endif //IFJ25_COMPILER_EXPRESSIONPARSINGTESTBASE_H