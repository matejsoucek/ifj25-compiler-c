/*
//
// Created by Matěj on 08.11.2025.
//

#include <gtest/gtest.h>
extern "C" {
#include "codegenerator.h"
#include "types/statement.h"
#include "types/expression-tree.h"
#include "types/list.h"
}

#include <gtest/gtest.h>
extern "C" {
#include "codegenerator.h"
#include "types/statement.h"
#include "types/expression-tree.h"
#include "types/list.h"
}

// Společný test fixture
class CodegenStatementTest : public ::testing::Test {
protected:
    List* output_list;

    void SetUp() override {
        list_init(&output_list, DLL_TYPE_UNKNOWN);
        codegen_set_output_list(output_list);
        codegen_reset_counters();   // reset id pro if/while kvůli konzistenci testů
    }

    void TearDown() override {
        list_free(output_list);
    }

    std::string collect_output() {
        std::string result;
        for (ListNode* node = output_list->first; node; node = node->next)
            result += static_cast<char*>(node->data);
        return result;
    }
};


//
// ===== IF bez ELSE =====
//
TEST_F(CodegenStatementTest, SimpleIfWithoutElse) {
    // ---- Build condition 5 == 5 ----
    ExpressionTree left{};
    left.type = NUMBER_INT;
    left.data.num_value = 5;

    ExpressionTree right{};
    right.type = NUMBER_INT;
    right.data.num_value = 5;

    ExpressionTree cond{};
    cond.type = OPERATOR;
    cond.data.operator_type = OT_EQUAL;
    cond.left = &left;
    cond.right = &right;

    // ---- Body: x = 10 ----
    ExpressionTree rhs{};
    rhs.type = NUMBER_INT;
    rhs.data.num_value = 10;

    AssignStatement assign_stmt{};
    assign_stmt.var_name = (char*)"x";
    assign_stmt.value = &rhs;

    Statement body_stmt{};
    body_stmt.type = ST_ASSIGN;
    body_stmt.data = &assign_stmt;

    List* body_list = nullptr;
    list_init(&body_list, DLL_TYPE_STATEMENT);
    list_append(body_list, &body_stmt);

    // ---- Entire IF ----
    IfStatement ifs{};
    ifs.condition = &cond;
    ifs.statements = body_list;
    ifs.else_statements = nullptr;

    Statement stmt{};
    stmt.type = ST_COND_IF;
    stmt.data = &ifs;

    codegen_statement(&stmt, LOCAL_FRAME);

    std::string out = collect_output();

    std::cout << "\n==== IF OUTPUT (no else, UPDATED TEST) ====\n"
              << out
              << "===========================================\n";

    // --------------------------
    //  ✔ Modern expectations
    // --------------------------

    // 1) MUST generate integer loads
    EXPECT_NE(out.find("MOVE LF@__tmp1 int@5"), std::string::npos);
    EXPECT_NE(out.find("MOVE LF@__tmp2 int@5"), std::string::npos);

    // 2) MUST generate type checking
    EXPECT_NE(out.find("TYPE LF@__type_x4"), std::string::npos);
    EXPECT_NE(out.find("TYPE LF@__type_y4"), std::string::npos);

    // 3) MUST produce the EQ logic
    EXPECT_NE(out.find("EQ LF@__tmp3"), std::string::npos);

    // 4) MUST include jump to else
    EXPECT_NE(out.find("JUMPIFEQ $else_1"), std::string::npos);

    // 5) MUST assign x = 10
    EXPECT_NE(out.find("MOVE LF@x"), std::string::npos);
    EXPECT_NE(out.find("int@10"), std::string::npos);

    // 6) Labels
    EXPECT_NE(out.find("LABEL $else_1"), std::string::npos);
    EXPECT_NE(out.find("LABEL $ifend_1"), std::string::npos);
}


//
// ===== IF s ELSE =====
//
TEST_F(CodegenStatementTest, SimpleIfWithElse) {
    // Podmínka 1 < 2
    ExpressionTree left{};
    left.type = NUMBER_INT;
    left.data.num_value = 1;

    ExpressionTree right{};
    right.type = NUMBER_INT;
    right.data.num_value = 2;

    ExpressionTree cond{};
    cond.type = OPERATOR;
    cond.data.operator_type = OT_LESS;
    cond.left = &left;
    cond.right = &right;

    // IF větev: y = 100
    ExpressionTree rhs_if{};
    rhs_if.type = NUMBER_INT;
    rhs_if.data.num_value = 100;

    AssignStatement st_if{};
    st_if.var_name = (char*)"y";
    st_if.value = &rhs_if;

    Statement stmt_if{};
    stmt_if.type = ST_ASSIGN;
    stmt_if.data = &st_if;

    List* if_list = nullptr;
    list_init(&if_list, DLL_TYPE_STATEMENT);
    list_append(if_list, &stmt_if);

    // ELSE větev: y = 200
    ExpressionTree rhs_else{};
    rhs_else.type = NUMBER_INT;
    rhs_else.data.num_value = 200;

    AssignStatement st_else{};
    st_else.var_name = (char*)"y";
    st_else.value = &rhs_else;

    Statement stmt_else{};
    stmt_else.type = ST_ASSIGN;
    stmt_else.data = &st_else;

    List* else_list = nullptr;
    list_init(&else_list, DLL_TYPE_STATEMENT);
    list_append(else_list, &stmt_else);

    // IF statement
    IfStatement ifs{};
    ifs.condition = &cond;
    ifs.statements = if_list;
    ifs.else_statements = else_list;

    Statement stmt{};
    stmt.type = ST_COND_IF;
    stmt.data = &ifs;

    codegen_statement(&stmt, LOCAL_FRAME);

    std::string out = collect_output();

    std::cout << "\n===== UPDATED IF/ELSE OUTPUT =====\n"
              << out
              << "==================================\n";

    // ------------------------------
    //      MODERN TEST CHECKS
    // ------------------------------

    // Premises (load)
    EXPECT_NE(out.find("MOVE LF@__tmp1 int@1"), std::string::npos);
    EXPECT_NE(out.find("MOVE LF@__tmp2 int@2"), std::string::npos);

    // Type checking required for < operator
    EXPECT_NE(out.find("TYPE LF@__type_x4"), std::string::npos);
    EXPECT_NE(out.find("TYPE LF@__type_y4"), std::string::npos);

    // Numeric comparison branch
    EXPECT_NE(out.find("LABEL $lt_num_4"), std::string::npos);

    // Must produce a final LT
    EXPECT_NE(out.find("LT LF@__tmp3"), std::string::npos);

    // IF → y = 100
    EXPECT_NE(out.find("MOVE LF@y"), std::string::npos);
    EXPECT_NE(out.find("int@100"), std::string::npos);

    // ELSE → y = 200
    EXPECT_NE(out.find("int@200"), std::string::npos);

    // Label structure
    EXPECT_NE(out.find("LABEL $else_1"), std::string::npos);
    EXPECT_NE(out.find("LABEL $ifend_1"), std::string::npos);
}


TEST_F(CodegenStatementTest, SimpleWhileLoop_Modern)
{
    // while (a == 0) { a = a - 1; }

    // Condition a == 0
    ExpressionTree left{};
    left.type = VARIABLE;
    left.data.var_name = (char*)"a";

    ExpressionTree right{};
    right.type = NUMBER_INT;
    right.data.num_value = 0.0;

    ExpressionTree cond{};
    cond.type = OPERATOR;
    cond.data.operator_type = OT_EQUAL;
    cond.left = &left;
    cond.right = &right;

    // Body: a = a - 1
    ExpressionTree mleft{};
    mleft.type = VARIABLE;
    mleft.data.var_name = (char*)"a";

    ExpressionTree mright{};
    mright.type = NUMBER_INT;
    mright.data.num_value = 1.0;

    ExpressionTree minus{};
    minus.type = OPERATOR;
    minus.data.operator_type = OT_MINUS;
    minus.left = &mleft;
    minus.right = &mright;

    AssignStatement asg{};
    asg.var_name = (char*)"a";
    asg.value = &minus;

    Statement body{};
    body.type = ST_ASSIGN;
    body.data = &asg;

    List* body_list = nullptr;
    list_init(&body_list, DLL_TYPE_STATEMENT);
    list_append(body_list, &body);

    WhileStatement ws{};
    ws.condition = &cond;
    ws.statements = body_list;

    Statement stmt{};
    stmt.type = ST_LOOP_WHILE;
    stmt.data = &ws;

    codegen_statement(&stmt, LOCAL_FRAME);
    std::string out = collect_output();

    std::cout << "\n===== GENERATED WHILE =====\n"
              << out
              << "===========================\n";

    // --- MODERN CHECKS ---
    EXPECT_NE(out.find("LABEL $while_start_1"), std::string::npos);
    EXPECT_NE(out.find("LABEL $while_end_1"), std::string::npos);

    // Condition variable load + zero literal
    EXPECT_NE(out.find("MOVE LF@__tmp1 LF@a"), std::string::npos);
    EXPECT_NE(out.find("MOVE LF@__tmp2 int@0"), std::string::npos);

    // Must use EQ logic
    EXPECT_NE(out.find("EQ"), std::string::npos);

    // Must jump to while_end when false
    EXPECT_NE(out.find("JUMPIFEQ $while_end_1"), std::string::npos);

    // SUB must appear in body
    EXPECT_NE(out.find("SUB"), std::string::npos);

    // Assignment back to a
    EXPECT_NE(out.find("MOVE LF@a"), std::string::npos);

    // Must loop
    EXPECT_NE(out.find("JUMP $while_start_1"), std::string::npos);
}


TEST_F(CodegenStatementTest, FunctionCallAssign) {
    // foo(5, 10)
    ExpressionTree arg1{};
    arg1.type = NUMBER_INT;
    arg1.data.num_value = 5.0;

    ExpressionTree arg2{};
    arg2.type = NUMBER_INT;
    arg2.data.num_value = 10.0;

    // Seznam argumentů
    List* args = nullptr;
    list_init(&args, DLL_TYPE_EXPRESSION_TREE);
    list_append(args, &arg1);
    list_append(args, &arg2);

    // Samotné volání funkce
    FunctionCall call{};
    call.function_name = (char*)"foo";
    call.arguments = args;

    ExpressionTree func_call{};
    func_call.type = FUNCALL;
    func_call.data.function_ptr = &call;

    // Přiřazení výsledku funkce do proměnné x
    AssignStatement stmt_assign{};
    stmt_assign.var_name = (char*)"x";
    stmt_assign.value = &func_call;

    Statement stmt{};
    stmt.type = ST_ASSIGN;
    stmt.data = &stmt_assign;

    // --- Generování ---
    codegen_statement(&stmt, LOCAL_FRAME);
    std::string output = collect_output();

    std::cout << "\n==== FUNCALL ASSIGN OUTPUT ====\n" << output << "====================\n";

    const char* expected =
        // Vyhodnocení argumentů
        "DEFVAR LF@__tmp1\n"
        "MOVE LF@__tmp1 int@5\n"
        "DEFVAR LF@__tmp2\n"
        "MOVE LF@__tmp2 int@10\n"
        // Návratová proměnná
        "DEFVAR LF@__tmp3\n"
        // Volání funkce
        "CREATEFRAME\n"
        "DEFVAR TF@%1\n"
        "MOVE TF@%1 LF@__tmp1\n"
        "DEFVAR TF@%2\n"
        "MOVE TF@%2 LF@__tmp2\n"
        "CALL $foo\n"
        "MOVE LF@__tmp3 TF@%retval1\n"
        // Uložení návratové hodnoty do x
        "MOVE LF@x LF@__tmp3\n";

    EXPECT_STREQ(output.c_str(), expected);
}


//
// ===== Simple Variable Declaration =====
//
TEST_F(CodegenStatementTest, SimpleVarDeclaration) {
    AssignStatement decl{};
    decl.var_name = (char*)"x";
    decl.value = nullptr; // pouze deklarace bez hodnoty

    Statement stmt{};
    stmt.type = ST_VAR_DECL;
    stmt.data = &decl;

    codegen_statement(&stmt, LOCAL_FRAME);
    std::string output = collect_output();

    std::cout << "\n==== VAR DECL OUTPUT ====\n" << output << "====================\n";

    const char* expected =
        "DEFVAR LF@x\nMOVE LF@x nil@nil\n";

    EXPECT_STREQ(output.c_str(), expected);
}

//
// ===== Variable Declaration with Assignment =====
//
TEST_F(CodegenStatementTest, VarDeclarationAndAssign) {
    // x = 10 při deklaraci
    ExpressionTree val{};
    val.type = NUMBER_INT;
    val.data.num_value = 10.0;

    AssignStatement decl_assign{};
    decl_assign.var_name = (char*)"x";
    decl_assign.value = &val;

    Statement stmt{};
    stmt.type = ST_VAR_DECL_ASSIGN;
    stmt.data = &decl_assign;

    codegen_statement(&stmt, LOCAL_FRAME);
    std::string output = collect_output();

    std::cout << "\n==== VAR DECL+ASSIGN OUTPUT ====\n" << output << "====================\n";

    const char* expected =
        "DEFVAR LF@x\n"
        "DEFVAR LF@__tmp1\n"
        "MOVE LF@__tmp1 int@10\n"
        "MOVE LF@x LF@__tmp1\n";

    EXPECT_STREQ(output.c_str(), expected);
}

//
// ===== Simple Assignment =====
//
TEST_F(CodegenStatementTest, SimpleAssign) {
    // y = 5
    ExpressionTree val{};
    val.type = NUMBER_INT;
    val.data.num_value = 5.0;

    AssignStatement assign{};
    assign.var_name = (char*)"y";
    assign.value = &val;

    Statement stmt{};
    stmt.type = ST_ASSIGN;
    stmt.data = &assign;

    codegen_statement(&stmt, LOCAL_FRAME);
    std::string output = collect_output();

    std::cout << "\n==== SIMPLE ASSIGN OUTPUT ====\n" << output << "====================\n";

    const char* expected =
        "DEFVAR LF@__tmp1\n"
        "MOVE LF@__tmp1 int@5\n"
        "MOVE LF@y LF@__tmp1\n";

    EXPECT_STREQ(output.c_str(), expected);
}

TEST_F(CodegenStatementTest, SimpleReturnWithValue_Modern)
{
    // return 5 + 2
    ExpressionTree left{};
    left.type = NUMBER_INT;
    left.data.num_value = 5;

    ExpressionTree right{};
    right.type = NUMBER_INT;
    right.data.num_value = 2;

    ExpressionTree expr{};
    expr.type = OPERATOR;
    expr.data.operator_type = OT_PLUS;
    expr.left = &left;
    expr.right = &right;

    ReturnStatement ret{};
    ret.value = &expr;

    Statement stmt{};
    stmt.type = ST_RETURN;
    stmt.data = &ret;

    codegen_statement(&stmt, LOCAL_FRAME);
    std::string out = collect_output();

    std::cout << "\n===== GENERATED RETURN =====\n"
              << out
              << "============================\n";

    // --- robustní kontroly ---
    EXPECT_NE(out.find("DEFVAR LF@__tmp1"), std::string::npos);
    EXPECT_NE(out.find("MOVE LF@__tmp1 int@5"), std::string::npos);

    EXPECT_NE(out.find("DEFVAR LF@__tmp2"), std::string::npos);
    EXPECT_NE(out.find("MOVE LF@__tmp2 int@2"), std::string::npos);

    // Musí existovat ADD (protože 5+2 jsou int/int)
    EXPECT_NE(out.find("ADD"), std::string::npos);

    // Výsledek musí být uložen do návratové hodnoty
    EXPECT_NE(out.find("MOVE LF@%retval1"), std::string::npos);

    // Musí být POPFRAME a RETURN
    EXPECT_NE(out.find("POPFRAME"), std::string::npos);
    EXPECT_NE(out.find("RETURN"), std::string::npos);
}

//
// ===== Combination of multiple statements =====
//

TEST_F(CodegenStatementTest, MultipleStatementsInList_Modern) {
    // (1) a = 1   --- deklarace + přiřazení
    ExpressionTree val1{};
    val1.type = NUMBER_INT;
    val1.data.num_value = 1.0;

    AssignStatement decl_assign{};
    decl_assign.var_name = (char*)"a";
    decl_assign.value = &val1;

    Statement stmt1{};
    stmt1.type = ST_VAR_DECL_ASSIGN;
    stmt1.data = &decl_assign;

    // (2) a = a + 2
    ExpressionTree left{};
    left.type = VARIABLE;
    left.data.var_name = (char*)"a";

    ExpressionTree right{};
    right.type = NUMBER_INT;
    right.data.num_value = 2.0;

    ExpressionTree plus_expr{};
    plus_expr.type = OPERATOR;
    plus_expr.data.operator_type = OT_PLUS;
    plus_expr.left = &left;
    plus_expr.right = &right;

    AssignStatement assign{};
    assign.var_name = (char*)"a";
    assign.value = &plus_expr;

    Statement stmt2{};
    stmt2.type = ST_ASSIGN;
    stmt2.data = &assign;

    // (3) return a
    ExpressionTree ret_val{};
    ret_val.type = VARIABLE;
    ret_val.data.var_name = (char*)"a";

    ReturnStatement ret_stmt{};
    ret_stmt.value = &ret_val;

    Statement stmt3{};
    stmt3.type = ST_RETURN;
    stmt3.data = &ret_stmt;

    // >>> TADY DEFINUJEME stmts <<<
    List* stmts = nullptr;
    list_init(&stmts, DLL_TYPE_STATEMENT);
    list_append(stmts, &stmt1);
    list_append(stmts, &stmt2);
    list_append(stmts, &stmt3);

    // --- Generování ---
    for (ListNode* n = stmts->first; n; n = n->next) {
        codegen_statement((StatementPtr)n->data, LOCAL_FRAME);
    }

    std::string out = collect_output();

    std::cout << "\n===== MULTI STMT GENERATED =====\n"
              << out
              << "================================\n";

    // === Kontroly minimalní správnosti ===

    // 1) deklarace a
    EXPECT_NE(out.find("DEFVAR LF@a"), std::string::npos);

    // 2) a = 1
    EXPECT_NE(out.find("MOVE LF@__tmp1 int@1"), std::string::npos);
    EXPECT_NE(out.find("MOVE LF@a LF@__tmp1"), std::string::npos);

    // 3) a = a + 2 (alespoň částečně)
    EXPECT_NE(out.find("MOVE LF@__tmp2 LF@a"), std::string::npos);
    EXPECT_NE(out.find("MOVE LF@__tmp3 int@2"), std::string::npos);

    // musí existovat aspoň jedna z variant ADD/CONCAT
    EXPECT_TRUE(
        out.find("ADD ") != std::string::npos ||
        out.find("CONCAT ") != std::string::npos
    );

    // 4) return a
    EXPECT_NE(out.find("MOVE LF@%retval1"), std::string::npos);
    EXPECT_NE(out.find("POPFRAME"), std::string::npos);
    EXPECT_NE(out.find("RETURN"), std::string::npos);
}



TEST_F(CodegenStatementTest, FunctionWithIfAndReturn_Modern)
{

    // === Vytvoření condition (a > 0) ===
    ExpressionTree left_cond{};
    left_cond.type = VARIABLE;
    left_cond.data.var_name = (char*)"a";

    ExpressionTree right_cond{};
    right_cond.type = NUMBER_INT;
    right_cond.data.num_value = 0;

    ExpressionTree condition{};
    condition.type = OPERATOR;
    condition.data.operator_type = OT_GREATER;
    condition.left = &left_cond;
    condition.right = &right_cond;

    // === IF větev: return a ===
    ExpressionTree ret_if_expr{};
    ret_if_expr.type = VARIABLE;
    ret_if_expr.data.var_name = (char*)"a";

    ReturnStatement ret_if{};
    ret_if.value = &ret_if_expr;

    Statement stmt_if{};
    stmt_if.type = ST_RETURN;
    stmt_if.data = &ret_if;

    List* if_list = nullptr;
    list_init(&if_list, DLL_TYPE_STATEMENT);
    list_append(if_list, &stmt_if);

    // === ELSE větev: return 0 ===
    ExpressionTree ret_else_expr{};
    ret_else_expr.type = NUMBER_INT;
    ret_else_expr.data.num_value = 0;

    ReturnStatement ret_else{};
    ret_else.value = &ret_else_expr;

    Statement stmt_else{};
    stmt_else.type = ST_RETURN;
    stmt_else.data = &ret_else;

    List* else_list = nullptr;
    list_init(&else_list, DLL_TYPE_STATEMENT);
    list_append(else_list, &stmt_else);

    // === IF statement ===
    IfStatement if_stmt{};
    if_stmt.condition = &condition;
    if_stmt.statements = if_list;
    if_stmt.else_statements = else_list;

    Statement func_body_stmt{};
    func_body_stmt.type = ST_COND_IF;
    func_body_stmt.data = &if_stmt;

    List* func_body = nullptr;
    list_init(&func_body, DLL_TYPE_STATEMENT);
    list_append(func_body, &func_body_stmt);

    // === Funkce foo ===
    codegen_function_start("foo");

    for (ListNode* n = func_body->first; n; n = n->next)
        codegen_statement((StatementPtr)n->data, LOCAL_FRAME);

    codegen_function_end("foo");

    // === MAIN ===
    codegen_function_start("main");

    ExpressionTree arg_expr{};
    arg_expr.type = NUMBER_INT;
    arg_expr.data.num_value = 5;

    List* args = nullptr;
    list_init(&args, DLL_TYPE_EXPRESSION_TREE);
    list_append(args, &arg_expr);

    FunctionCall fc{};
    fc.function_name = (char*)"foo";
    fc.arguments = args;

    ExpressionTree call_expr{};
    call_expr.type = FUNCALL;
    call_expr.data.function_ptr = &fc;

    AssignStatement asg{};
    asg.var_name = (char*)"y";
    asg.value = &call_expr;

    Statement stmt{};
    stmt.type = ST_ASSIGN;
    stmt.data = &asg;

    codegen_statement(&stmt, LOCAL_FRAME);
    codegen_function_end("main");

    std::string out = collect_output();

    // === KONTROLY (patterny) ===

    // --- funkce foo hlavička ---
    EXPECT_NE(out.find("LABEL $foo"), std::string::npos);
    EXPECT_NE(out.find("PUSHFRAME"), std::string::npos);
    EXPECT_NE(out.find("DEFVAR LF@%retval1"), std::string::npos);

    // --- typová kontrola u a > 0 ---
    EXPECT_NE(out.find("TYPE LF@__type_x"), std::string::npos);
    EXPECT_NE(out.find("TYPE LF@__type_y"), std::string::npos);
    EXPECT_NE(out.find("EQ LF@__is_x_int"), std::string::npos);
    EXPECT_NE(out.find("JUMPIFEQ $gt_num_"), std::string::npos);

    // --- konverze ---
    EXPECT_NE(out.find("INT2FLOAT"), std::string::npos);

    // --- porovnání ---
    EXPECT_NE(out.find("GT LF@__tmp"), std::string::npos);

    EXPECT_NE(out.find("RETURN"), std::string::npos);

    // --- main hlavička ---
    EXPECT_NE(out.find("LABEL $$main"), std::string::npos);
    EXPECT_NE(out.find("CALL $foo"), std::string::npos);
    EXPECT_NE(out.find("MOVE LF@y"), std::string::npos);

    // --- ukončení ---
    EXPECT_NE(out.find("EXIT int@0"), std::string::npos);
}


//
// ===== Test String Escaping =====
//
TEST_F(CodegenStatementTest, StringLiteralEscaping) {
    // Cíl: Ověřit, že generátor správně escapuje speciální znaky
    // Zdroj: var x = "A\nB\t C#\\D"
    // Očekávaný literál: string@A\010B\009\032C\035\092D

    // 1. Vytvoříme ExpressionTree pro řetězcový literál
    // Důležité: Parser sem uloží ČISTÝ C řetězec (již "unescapovaný")
    ExpressionTree val{};
    val.type = STRING;
    val.data.str_value = (char*)"A\nB\t C#\\D"; // \n, \t, mezera, #, \

    // 2. Vytvoříme statement ST_VAR_DECL_ASSIGN (var x = ...)
    AssignStatement decl_assign{};
    decl_assign.var_name = (char*)"x";
    decl_assign.value = &val;

    Statement stmt{};
    stmt.type = ST_VAR_DECL_ASSIGN;
    stmt.data = &decl_assign;

    // 3. Generování kódu
    codegen_statement(&stmt, LOCAL_FRAME);
    std::string output = collect_output();

    std::cout << "\n==== STRING ESCAPE OUTPUT ====\n" << output << "====================\n";

    // 4. Očekávaný výstup
    // Poznámka: g_tmp_counter bude 1, protože je to první tmp proměnná v tomto testu.
    const char* expected =
        // 1. Definuje se proměnná 'x'
        "DEFVAR LF@x\n"
        // 2. Začíná vyhodnocení výrazu (case STRING:)
        // 3. Vytvoří se dočasná proměnná (__tmp1)
        "DEFVAR LF@__tmp1\n"
        // 4. case STRING: sestaví literál a provede MOVE
        "MOVE LF@__tmp1 string@A\\010B\\009\\032C\\035\\092D\n"
        // 5. codegen_statement dokončí přiřazení z tmp proměnné do 'x'
        "MOVE LF@x LF@__tmp1\n";

    EXPECT_STREQ(output.c_str(), expected);
}
*/

