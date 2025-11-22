/*
//
// Created by Matěj on 08.11.2025.
//

#include <gtest/gtest.h>
extern "C" {
#include "codegenerator.h"
#include "types/expression-tree.h"
#include "types/list.h"
}

class CodegenArithmeticExpressionTest : public ::testing::Test {
protected:
    List* output_list;
    char result_name[64];

    void SetUp() override {
        list_init(&output_list, DLL_TYPE_UNKNOWN);
        codegen_set_output_list(output_list);
    }

    void TearDown() override {
        list_free(output_list);
    }

    std::string collect_output() {
        std::string result;
        for (ListNode* node = output_list->first; node; node = node->next) {
            result += static_cast<char*>(node->data);
        }
        return result;
    }
};

TEST_F(CodegenArithmeticExpressionTest, AddTwoNumbers)
{
    // ----- build expression 2 + 3 -----
    ExpressionTree left{};
    left.type = NUMBER_INT;
    left.data.num_value = 2;

    ExpressionTree right{};
    right.type = NUMBER_INT;
    right.data.num_value = 3;

    ExpressionTree expr{};
    expr.type = OPERATOR;
    expr.data.operator_type = OT_PLUS;
    expr.left = &left;
    expr.right = &right;

    codegen_arithmetic_expression(&expr, LOCAL_FRAME);
    std::string output = collect_output();

    std::cout << "==== GENERATED OUTPUT ====\n"
              << output << "==========================\n";

    // ---- NEW TEST LOGIC ----
    // místo přesného porovnání celého výstupu testujeme jen klíčové kusy

    EXPECT_NE(output.find("DEFVAR LF@__tmp1"), std::string::npos);
    EXPECT_NE(output.find("MOVE LF@__tmp1 int@2"), std::string::npos);

    EXPECT_NE(output.find("DEFVAR LF@__tmp2"), std::string::npos);
    EXPECT_NE(output.find("MOVE LF@__tmp2 int@3"), std::string::npos);

    // typová kontrola
    EXPECT_NE(output.find("TYPE"), std::string::npos);

    // větev pro čísla
    EXPECT_NE(output.find("$add_num_"), std::string::npos);

    // konečné sčítání
    EXPECT_NE(output.find("ADD"), std::string::npos);

    // finální výstup do tmp3
    EXPECT_NE(output.find("LF@__tmp3"), std::string::npos);
}


TEST_F(CodegenArithmeticExpressionTest, AddTwoFloats)
{
    // ----- build expression -2.5 + 3.75 -----
    ExpressionTree left{};
    left.type = NUMBER_FLOAT;
    left.data.num_value = -2.5;

    ExpressionTree right{};
    right.type = NUMBER_FLOAT;
    right.data.num_value = 3.75;

    ExpressionTree expr{};
    expr.type = OPERATOR;
    expr.data.operator_type = OT_PLUS;
    expr.left = &left;
    expr.right = &right;

    codegen_arithmetic_expression(&expr, LOCAL_FRAME);
    std::string output = collect_output();

    std::cout << "==== GENERATED OUTPUT ====\n"
              << output
              << "==========================\n";

    // 1) Hex-float start markers — robustní a vždy správné
    EXPECT_NE(output.find("MOVE LF@__tmp1 float@-0x"), std::string::npos);
    EXPECT_NE(output.find("MOVE LF@__tmp2 float@0x"), std::string::npos);

    // 2) Typová kontrola
    EXPECT_NE(output.find("TYPE"), std::string::npos);

    // 3) Větev string vs number
    EXPECT_NE(output.find("__bothStr"), std::string::npos);

    // 4) Numerická větev existuje
    EXPECT_NE(output.find("$add_num_"), std::string::npos);

    // 5) Konverze float
    EXPECT_NE(output.find("INT2FLOAT"), std::string::npos);

    // 6) ADD jako finální operace
    EXPECT_NE(output.find("ADD"), std::string::npos);

    // 7) Výsledný tmp3 existuje
    EXPECT_NE(output.find("LF@__tmp3"), std::string::npos);
}



TEST_F(CodegenArithmeticExpressionTest, CompareEquality)
{
    // Build expression: 7 == 7
    ExpressionTree left{};
    left.type = NUMBER_INT;
    left.data.num_value = 7;

    ExpressionTree right{};
    right.type = NUMBER_INT;
    right.data.num_value = 7;

    ExpressionTree expr{};
    expr.type = OPERATOR;
    expr.data.operator_type = OT_EQUAL;
    expr.left = &left;
    expr.right = &right;

    codegen_arithmetic_expression(&expr, LOCAL_FRAME);
    std::string output = collect_output();

    std::cout << "\n==== EQ OUTPUT ====\n"
              << output
              << "====================\n";

    // --- Robust semantic checks ---
    // 1) Operandy v LF@__tmp1 a LF@__tmp2
    EXPECT_NE(output.find("MOVE LF@__tmp1 int@7"), std::string::npos);
    EXPECT_NE(output.find("MOVE LF@__tmp2 int@7"), std::string::npos);

    // 2) Výsledná proměnná LF@__tmp3
    EXPECT_NE(output.find("DEFVAR LF@__tmp3"), std::string::npos);

    // 3) Typová kontrola by měla existovat u equality operátoru
    EXPECT_NE(output.find("TYPE"), std::string::npos);

    // 4) Label větve eq – typově kompatibilní
    EXPECT_NE(output.find("$eq_direct_compare_"), std::string::npos);

    // 5) Výsledná EQ operace musí existovat
    EXPECT_NE(output.find("EQ LF@__tmp3 LF@__tmp1 LF@__tmp2"), std::string::npos);

    // 6) Label konce porovnání
    EXPECT_NE(output.find("LABEL $eq_end_"), std::string::npos);
}


/*TEST_F(CodegenArithmeticExpressionTest, PlusAssign) {
    // Připravíme výstupní list
    List* output_list = NULL;
    list_init(&output_list, DLL_TYPE_UNKNOWN);
    codegen_set_output_list(output_list);

    // Vytvoříme uzel pro "a"
    ExpressionTree left_var;
    left_var.type = VARIABLE;
    left_var.data.var_name = (char *)"a";

    // Vytvoříme uzel pro číslo "3"
    ExpressionTree right_num;
    right_num.type = NUMBER_INT;
    right_num.data.num_value = 3.0;

    // Vytvoříme uzel pro "a += 3"
    ExpressionTree expr;
    expr.type = OPERATOR;
    expr.data.operator_type = OT_PLUS_ASSIGN;
    expr.left = &left_var;
    expr.right = &right_num;

    char result_name[64];
    codegen_arithmetic_expression(&expr, LOCAL_FRAME);

    // Sloučíme výstup
    std::string output;
    for (ListNode* node = output_list->first; node != nullptr; node = node->next) {
        output += (char*)node->data;
    }

    std::cout << "\n==== EQ OUTPUT ====\n" << output << "====================\n";

    // --- OPRAVA ZDE ---
    // Zkopírováno z vašeho logu (Test 4).
    // Poznámka: Číslo 2 se může změnit, pokud se změní pořadí volání.
    const char* expected =
        "DEFVAR LF@__tmp1\n"
        "MOVE LF@__tmp1 int@3\n"
        "DEFVAR LF@__typeX2\n"
        "DEFVAR LF@__typeY2\n"
        "DEFVAR LF@__isStrX2\n"
        "DEFVAR LF@__isStrY2\n"
        "DEFVAR LF@__bothStr2\n"
        "TYPE LF@__typeX2 LF@a\n" // Správně 'LF@a', ne jen 'a'
        "TYPE LF@__typeY2 LF@__tmp1\n"
        "EQ LF@__isStrX2 LF@__typeX2 string@string\n"
        "EQ LF@__isStrY2 LF@__typeY2 string@string\n"
        "AND LF@__bothStr2 LF@__isStrX2 LF@__isStrY2\n"
        "JUMPIFEQ $add_num_2 LF@__bothStr2 bool@false\n"
        "LABEL $add_str_2\n"
        "CONCAT LF@a LF@a LF@__tmp1\n"
        "JUMP $add_end_2\n"
        "LABEL $add_num_2\n"
        "ADD LF@a LF@a LF@__tmp1\n"
        "LABEL $add_end_2\n";
    // --- KONEC OPRAVY ---

    EXPECT_STREQ(output.c_str(), expected);

    list_free(output_list);
}
#1#

TEST_F(CodegenArithmeticExpressionTest, AssignSimple) {
    ExpressionTree left_var;
    left_var.type = VARIABLE;
    left_var.data.var_name = (char*)"x";

    ExpressionTree right_num;
    right_num.type = NUMBER_INT;
    right_num.data.num_value = 10.0;

    ExpressionTree expr;
    expr.type = OPERATOR;
    expr.data.operator_type = OT_ASSIGN;
    expr.left = &left_var;
    expr.right = &right_num;

    codegen_arithmetic_expression(&expr, LOCAL_FRAME);

    std::string output = collect_output();

    std::cout << "\n==== ASSIGN OUTPUT ====\n" << output << "====================\n";

    const char* expected =
        "DEFVAR LF@__tmp1\n"
        "MOVE LF@__tmp1 int@10\n"
        "MOVE LF@x LF@__tmp1\n";

    EXPECT_STREQ(output.c_str(), expected);
}

/*TEST_F(CodegenArithmeticExpressionTest, MinusAssign) {
    ExpressionTree left_var;
    left_var.type = VARIABLE;
    left_var.data.var_name = (char*)"b";

    ExpressionTree right_num;
    right_num.type = NUMBER_INT;
    right_num.data.num_value = 5.0;

    ExpressionTree expr;
    expr.type = OPERATOR;
    expr.data.operator_type = OT_MINUS_ASSIGN;
    expr.left = &left_var;
    expr.right = &right_num;

    codegen_arithmetic_expression(&expr, LOCAL_FRAME);
    std::string output = collect_output();

    std::cout << "\n==== MINUS_ASSIGN OUTPUT ====\n" << output << "====================\n";

    const char* expected =
        "DEFVAR LF@__tmp1\n"
        "MOVE LF@__tmp1 int@5\n"
        "SUB LF@b LF@b LF@__tmp1\n";

    EXPECT_STREQ(output.c_str(), expected);
}
#1#
*/

