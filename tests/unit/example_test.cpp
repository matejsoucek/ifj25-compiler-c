#include <gtest/gtest.h>

extern "C" {
    #include "example.h"
}

class ExampleTest : public ::testing::Test {
protected:
    void SetUp() override {
        printf("before \n");
    }

    void TearDown() override {
        printf("after \n");
    }
};

TEST_F(ExampleTest, test1) {
    printf("during \n");

    auto val = true;
    EXPECT_TRUE(val);
}

TEST_F(ExampleTest, test2) {
    EXPECT_TRUE(true);
}
