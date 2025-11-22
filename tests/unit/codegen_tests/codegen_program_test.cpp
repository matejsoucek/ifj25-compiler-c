/*
#include <gtest/gtest.h>
#include <string>
#include <cstring>
#include <cstdlib>
#include <fstream>




extern "C" {
#include "codegenerator.h"
#include "types/list.h"
#include "types/statement.h"
#include "types/expression-tree.h"
}

// Pomocná funkce: sebere všechen vygenerovaný kód do jednoho std::stringu
static std::string collect_output(List* output) {
    std::string out;
    for (ListNode* n = output->first; n; n = n->next) {
        out += static_cast<char*>(n->data);
    }
    return out;
}

// Pomocná funkce: free výstupního listu (DLL_TYPE_UNKNOWN – jen free(data))
static void free_output_list(List* output) {
    if (!output) return;
    for (ListNode* n = output->first; n; n = n->next) {
        std::free(n->data);
    }
    list_free(output);
    std::free(output);
}

/**
 * TEST 1:
 * program:
 *
 *   var a = 10;
 *
 * Ověříme:
 * - že se vygeneruje header + main
 * - že existuje DEFVAR LF@a
 * - že existuje přiřazení do a z nějakého LF@__tmp*
 * - že se někde objeví literál int@10
 * - že program končí EXIT int@0
 #1#
TEST(CodegenProgramTest, ProgramVarDeclAssign)
{
    // --- 1) Výstupní list (kam codegen_emit zapisuje) ---
    List* output = nullptr;
    list_init(&output, DLL_TYPE_UNKNOWN);
    ASSERT_NE(output, nullptr);
    codegen_set_output_list(output);
    codegen_reset_counters();

    // --- 2) Expression: NUMBER 10 ---
    ExpressionTreePtr expr = expression_tree_init(NUMBER_INT);
    ASSERT_NE(expr, nullptr);
    expr->data.num_value = 10.0;

    // --- 3) Statement: var a = 10; (ST_VAR_DECL_ASSIGN) ---
    StatementPtr stmt = statement_init(ST_VAR_DECL_ASSIGN);
    ASSERT_NE(stmt, nullptr);

    auto* assign = (AssignStatementPtr) std::malloc(sizeof(AssignStatement));
    ASSERT_NE(assign, nullptr);
    assign->var_name = nullptr;
    assign->value = nullptr;
    stmt->data = assign;

    ASSERT_EQ(statement_assign_set_name(stmt, ::strdup("a")), 0);
    ASSERT_EQ(statement_assign_set_value(stmt, expr), 0);

    // --- 4) Program root list ---
    List* program = nullptr;
    list_init(&program, DLL_TYPE_STATEMENT);
    ASSERT_NE(program, nullptr);
    ASSERT_EQ(list_append(program, stmt), 0);

    // --- 5) Spuštění generátoru ---
    codegen_program(program);

    // --- 6) Nasbírání výstupu ---
    std::string out = collect_output(output);

    std::cout << "=== GENERATED CODE BEGIN ===\n"
          << out
          << "\n=== GENERATED CODE END ===\n";


    // --- 7) Kontroly: obecná struktura programu ---
    EXPECT_NE(out.find(".IFJcode25"), std::string::npos);
    EXPECT_NE(out.find("JUMP $$main"), std::string::npos);
    EXPECT_NE(out.find("LABEL $$main"), std::string::npos);
    EXPECT_NE(out.find("PUSHFRAME"), std::string::npos);

    // Deklarace proměnné a
    EXPECT_NE(out.find("DEFVAR LF@a"), std::string::npos);

    // Přiřazování přes dočasnou proměnnou:
    // - někde bude "MOVE LF@__tmpX int@10"
    // - a potom "MOVE LF@a LF@__tmpX"
    EXPECT_NE(out.find("int@10"), std::string::npos);
    EXPECT_NE(out.find("MOVE LF@a LF@__tmp"), std::string::npos);

    // Ukončení mainu
    EXPECT_NE(out.find("EXIT int@0"), std::string::npos);

    // --- 8) Úklid ---
}

/**
 * TEST 2:
 * program:
 *
 *   if (true) {
 *       var x = 5;
 *   } else {
 *       var y = 7;
 *   }
 *
 * Ověříme:
 * - strukturu if/else (JUMPIFEQ $else_1, LABEL $else_1, LABEL $ifend_1)
 * - že se deklarují x a y
 * - že x a y dostanou hodnoty přes LF@__tmp*
 * - že se někde objeví int@5 a int@7
 #1#
TEST(CodegenProgramTest, IfElseBasic)
{
    // --- 1) Výstupní list ---
    List* output = nullptr;
    list_init(&output, DLL_TYPE_UNKNOWN);
    ASSERT_NE(output, nullptr);
    codegen_set_output_list(output);
    codegen_reset_counters();

    // --- 2) Podmínka: true ---
    ExpressionTreePtr cond = expression_tree_init(BOOLEAN);
    ASSERT_NE(cond, nullptr);
    cond->data.bool_value = true;

    // --- 3) IF blok: var x = 5; ---
    ExpressionTreePtr val_x = expression_tree_init(NUMBER_INT);
    ASSERT_NE(val_x, nullptr);
    val_x->data.num_value = 5.0;

    StatementPtr stmt_x = statement_init(ST_VAR_DECL_ASSIGN);
    ASSERT_NE(stmt_x, nullptr);

    auto* asg_x = (AssignStatementPtr) std::malloc(sizeof(AssignStatement));
    ASSERT_NE(asg_x, nullptr);
    asg_x->var_name = nullptr;
    asg_x->value = nullptr;
    stmt_x->data = asg_x;

    ASSERT_EQ(statement_assign_set_name(stmt_x, ::strdup("x")), 0);
    ASSERT_EQ(statement_assign_set_value(stmt_x, val_x), 0);

    List* if_list = nullptr;
    list_init(&if_list, DLL_TYPE_STATEMENT);
    ASSERT_NE(if_list, nullptr);
    ASSERT_EQ(list_append(if_list, stmt_x), 0);

    // --- 4) ELSE blok: var y = 7; ---
    ExpressionTreePtr val_y = expression_tree_init(NUMBER_INT);
    ASSERT_NE(val_y, nullptr);
    val_y->data.num_value = 7.0;

    StatementPtr stmt_y = statement_init(ST_VAR_DECL_ASSIGN);
    ASSERT_NE(stmt_y, nullptr);

    auto* asg_y = (AssignStatementPtr) std::malloc(sizeof(AssignStatement));
    ASSERT_NE(asg_y, nullptr);
    asg_y->var_name = nullptr;
    asg_y->value = nullptr;
    stmt_y->data = asg_y;

    ASSERT_EQ(statement_assign_set_name(stmt_y, ::strdup("y")), 0);
    ASSERT_EQ(statement_assign_set_value(stmt_y, val_y), 0);

    List* else_list = nullptr;
    list_init(&else_list, DLL_TYPE_STATEMENT);
    ASSERT_NE(else_list, nullptr);
    ASSERT_EQ(list_append(else_list, stmt_y), 0);

    // --- 5) IF statement ---
    StatementPtr if_stmt = statement_init(ST_COND_IF);
    ASSERT_NE(if_stmt, nullptr);

    auto* ifdata = (IfStatementPtr) std::malloc(sizeof(IfStatement));
    ASSERT_NE(ifdata, nullptr);
    ifdata->condition = nullptr;
    ifdata->statements = nullptr;
    ifdata->else_statements = nullptr;
    if_stmt->data = ifdata;

    ASSERT_EQ(statement_if_set_condition(if_stmt, cond), 0);
    ASSERT_EQ(statement_if_set_statements(if_stmt, if_list), 0);
    ASSERT_EQ(statement_if_set_else_statements(if_stmt, else_list), 0);

    // --- 6) Program root list ---
    List* program = nullptr;
    list_init(&program, DLL_TYPE_STATEMENT);
    ASSERT_NE(program, nullptr);
    ASSERT_EQ(list_append(program, if_stmt), 0);

    // --- 7) Generate ---
    codegen_program(program);

    // --- 8) Collect output ---
    std::string out = collect_output(output);

    std::cout << "=== GENERATED CODE BEGIN ===\n"
          << out
          << "\n=== GENERATED CODE END ===\n";


    // --- 9) Kontroly struktury IF/ELSE ---
    EXPECT_NE(out.find("LABEL $$main"), std::string::npos);

    // Skok do else větve při false
    EXPECT_NE(out.find("JUMPIFEQ $else_1"), std::string::npos);

    // Label else a konec if
    EXPECT_NE(out.find("LABEL $else_1"), std::string::npos);
    EXPECT_NE(out.find("LABEL $ifend_1"), std::string::npos);

    // IF větev: deklarace x a přiřazení přes __tmp
    EXPECT_NE(out.find("DEFVAR LF@x"), std::string::npos);
    EXPECT_NE(out.find("MOVE LF@x LF@__tmp"), std::string::npos);

    // ELSE větev: deklarace y a přiřazení přes __tmp
    EXPECT_NE(out.find("DEFVAR LF@y"), std::string::npos);
    EXPECT_NE(out.find("MOVE LF@y LF@__tmp"), std::string::npos);

    // Literály 5 a 7 se někde musí objevit
    EXPECT_NE(out.find("int@5"), std::string::npos);
    EXPECT_NE(out.find("int@7"), std::string::npos);

    // Ukončení mainu
    EXPECT_NE(out.find("EXIT int@0"), std::string::npos);

}

TEST(CodegenProgramTest, WhileBasic)
{
    // --- 1) Output list ---
    List* output = nullptr;
    list_init(&output, DLL_TYPE_UNKNOWN);
    ASSERT_NE(output, nullptr);
    codegen_set_output_list(output);
    codegen_reset_counters();

    // -----------------------------
    // PROGRAM:
    //
    // var x = 0;
    // while (x < 3) {
    //     x = x + 1;
    // }
    // -----------------------------

    //
    //  var x = 0;
    //
    ExpressionTreePtr expr0 = expression_tree_init(NUMBER_INT);
    expr0->data.num_value = 0;

    StatementPtr decl_x = statement_init(ST_VAR_DECL_ASSIGN);
    auto* asg0 = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    asg0->var_name = nullptr;
    asg0->value = nullptr;
    decl_x->data = asg0;

    statement_assign_set_name(decl_x, strdup("x"));
    statement_assign_set_value(decl_x, expr0);

    //
    //  while (x < 3)
    //
    ExpressionTreePtr expr_x = expression_tree_init(VARIABLE);
    expr_x->data.var_name = strdup("x");

    ExpressionTreePtr expr3 = expression_tree_init(NUMBER_INT);
    expr3->data.num_value = 3;

    ExpressionTreePtr cond = expression_tree_init(OPERATOR);
    cond->data.operator_type = OT_LESS;
    cond->left = expr_x;
    cond->right = expr3;

    // while body: x = x + 1
    ExpressionTreePtr expr_x2 = expression_tree_init(VARIABLE);
    expr_x2->data.var_name = strdup("x");

    ExpressionTreePtr expr1 = expression_tree_init(NUMBER_INT);
    expr1->data.num_value = 1;

    ExpressionTreePtr add = expression_tree_init(OPERATOR);
    add->data.operator_type = OT_PLUS;
    add->left = expr_x2;
    add->right = expr1;

    StatementPtr assign_x = statement_init(ST_ASSIGN);
    auto* asg1 = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    asg1->var_name = nullptr;
    asg1->value = nullptr;
    assign_x->data = asg1;

    statement_assign_set_name(assign_x, strdup("x"));
    statement_assign_set_value(assign_x, add);

    List* while_body = nullptr;
    list_init(&while_body, DLL_TYPE_STATEMENT);
    list_append(while_body, assign_x);

    // while statement
    StatementPtr while_stmt = statement_init(ST_LOOP_WHILE);
    auto* wdata = (WhileStatementPtr) malloc(sizeof(WhileStatement));
    wdata->condition = nullptr;
    wdata->statements = nullptr;
    while_stmt->data = wdata;

    statement_while_set_condition(while_stmt, cond);
    statement_while_set_statements(while_stmt, while_body);

    //
    // PROGRAM ROOT
    //
    List* program = nullptr;
    list_init(&program, DLL_TYPE_STATEMENT);
    list_append(program, decl_x);
    list_append(program, while_stmt);

    //
    // GENERATE
    //
    codegen_program(program);

    //
    // COLLECT OUTPUT
    //
    std::string out = collect_output(output);

    // DEBUG PRINT — vypíše kód do terminálu při každém testu
    std::cout << "=== GENERATED CODE BEGIN ===\n"
              << out
              << "\n=== GENERATED CODE END ===\n";

    //
    // CHECKS
    //
    EXPECT_NE(out.find("DEFVAR LF@x"), std::string::npos);
    EXPECT_NE(out.find("int@0"), std::string::npos);

    // while labels
    EXPECT_NE(out.find("LABEL $while_start_1"), std::string::npos);
    EXPECT_NE(out.find("LABEL $while_end_1"), std::string::npos);

    // condition x < 3
    EXPECT_NE(out.find("LT"), std::string::npos);
    EXPECT_NE(out.find("int@3"), std::string::npos);

    // assignment x = x + 1
    EXPECT_NE(out.find("ADD"), std::string::npos);
    EXPECT_NE(out.find("int@1"), std::string::npos);

    // must loop back
    EXPECT_NE(out.find("JUMP $while_start_1"), std::string::npos);

    // program ends normally
    EXPECT_NE(out.find("EXIT int@0"), std::string::npos);

}


TEST(CodegenProgramTest, BuiltinLengthStringLiteral)
{
    // --- 1) output ---
    List* output = nullptr;
    list_init(&output, DLL_TYPE_UNKNOWN);
    codegen_set_output_list(output);
    codegen_reset_counters();

    // -----------------------------
    // program:
    //   var x = Ifj.length("abc");
    // -----------------------------

    // arg: string literal "abc"
    ExpressionTreePtr str = expression_tree_init(STRING);
    str->data.str_value = strdup("abc");

    // funcall: Ifj.length(str)
    FunctionCallPtr call = (FunctionCallPtr) malloc(sizeof(FunctionCall));
    call->function_name = strdup("Ifj.length");

    List* args = nullptr;
    list_init(&args, DLL_TYPE_EXPRESSION_TREE);
    list_append(args, str);

    call->arguments = args;

    ExpressionTreePtr expr = expression_tree_init(FUNCALL);
    expr->data.function_ptr = call;

    // statement: var x = ...
    StatementPtr stmt = statement_init(ST_VAR_DECL_ASSIGN);
    AssignStatementPtr asg = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    asg->var_name = nullptr;
    asg->value = nullptr;
    stmt->data = asg;

    statement_assign_set_name(stmt, strdup("x"));
    statement_assign_set_value(stmt, expr);

    // program root
    List* program = nullptr;
    list_init(&program, DLL_TYPE_STATEMENT);
    list_append(program, stmt);

    // generate
    codegen_program(program);

    // collect
    std::string out;
    for (ListNode* n = output->first; n; n = n->next)
        out += (char*)n->data;

    // debug print
    std::cout << "\n=== GENERATED LENGTH CODE BEGIN ===\n"
              << out
              << "\n=== GENERATED LENGTH CODE END ===\n";

    // --- checks ---
    EXPECT_NE(out.find("STRLEN"), std::string::npos);        // must use STRLEN
    EXPECT_NE(out.find("string@abc"), std::string::npos);    // literal string
    EXPECT_NE(out.find("DEFVAR LF@x"), std::string::npos);   // variable was created
    EXPECT_NE(out.find("MOVE LF@x"), std::string::npos);     // final store into x

    // type check:
    EXPECT_NE(out.find("TYPE"), std::string::npos);
    EXPECT_NE(out.find("string@string"), std::string::npos);

    // main exit
    EXPECT_NE(out.find("EXIT int@0"), std::string::npos);


}

TEST(CodegenProgramTest, BuiltinSubstringLiteral)
{
    // --- Output list ---
    List* output = nullptr;
    list_init(&output, DLL_TYPE_UNKNOWN);
    codegen_set_output_list(output);
    codegen_reset_counters();

    // --------------------------
    // program:
    //   var x = Ifj.substring("hello", 1, 3);
    // --------------------------

    // arg1 = "hello"
    ExpressionTreePtr a1 = expression_tree_init(STRING);
    a1->data.str_value = strdup("hello");

    // arg2 = 1
    ExpressionTreePtr a2 = expression_tree_init(NUMBER_INT);
    a2->data.num_value = 1.0;

    // arg3 = 3
    ExpressionTreePtr a3 = expression_tree_init(NUMBER_INT);
    a3->data.num_value = 3.0;

    // FunctionCall
    FunctionCallPtr call = (FunctionCallPtr) malloc(sizeof(FunctionCall));
    call->function_name = strdup("Ifj.substring");

    List* args = nullptr;
    list_init(&args, DLL_TYPE_EXPRESSION_TREE);
    list_append(args, a1);
    list_append(args, a2);
    list_append(args, a3);

    call->arguments = args;

    ExpressionTreePtr expr = expression_tree_init(FUNCALL);
    expr->data.function_ptr = call;

    // Statement: var x = ...
    StatementPtr stmt = statement_init(ST_VAR_DECL_ASSIGN);
    AssignStatementPtr asg = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    asg->var_name = nullptr;
    asg->value = nullptr;
    stmt->data = asg;

    statement_assign_set_name(stmt, strdup("x"));
    statement_assign_set_value(stmt, expr);

    // Program list
    List* program = nullptr;
    list_init(&program, DLL_TYPE_STATEMENT);
    list_append(program, stmt);

    // Generate code
    codegen_program(program);

    // Collect output
    std::string out;
    for (ListNode* n = output->first; n; n = n->next)
        out += (char*)n->data;

    // Debug print
    std::cout << "\n=== GENERATED SUBSTRING CODE BEGIN ===\n"
              << out
              << "\n=== GENERATED SUBSTRING CODE END ===\n";

    // --- CHECKS ---

    // substring MUST be called
    EXPECT_NE(out.find("CALL $$substring"), std::string::npos);

    // argument passing
    EXPECT_NE(out.find("DEFVAR TF@%1"), std::string::npos);
    EXPECT_NE(out.find("DEFVAR TF@%2"), std::string::npos);
    EXPECT_NE(out.find("DEFVAR TF@%3"), std::string::npos);

    // literal string must be present escaped
    EXPECT_NE(out.find("string@hello"), std::string::npos);

    // literal integers
    EXPECT_NE(out.find("int@1"), std::string::npos);
    EXPECT_NE(out.find("int@3"), std::string::npos);

    // storing result back to LF@x
    EXPECT_NE(out.find("MOVE LF@__tmp"), std::string::npos);              // výsledek uložen do temp
    EXPECT_NE(out.find("MOVE LF@x LF@__tmp"), std::string::npos);         // temp přesunut do x
    EXPECT_NE(out.find("TF@%retval1"), std::string::npos);                // návratová hodnota byla přečtena


    // must include the function LABEL $$substring (builtin)
    EXPECT_NE(out.find("LABEL $$substring"), std::string::npos);

    // program ends
    EXPECT_NE(out.find("EXIT int@0"), std::string::npos);

}

TEST(CodegenProgramTest, BuiltinStrcmpLiteral)
{
    // --- Output list ---
    List* output = nullptr;
    list_init(&output, DLL_TYPE_UNKNOWN);
    codegen_set_output_list(output);
    codegen_reset_counters();

    // --------------------------
    // program:
    //   var x = Ifj.strcmp("abc", "abd");
    // --------------------------

    // arg1 = "abc"
    ExpressionTreePtr a1 = expression_tree_init(STRING);
    a1->data.str_value = strdup("abc");

    // arg2 = "abd"
    ExpressionTreePtr a2 = expression_tree_init(STRING);
    a2->data.str_value = strdup("abd");

    // FunctionCall
    FunctionCallPtr call = (FunctionCallPtr) malloc(sizeof(FunctionCall));
    call->function_name = strdup("Ifj.strcmp");

    List* args = nullptr;
    list_init(&args, DLL_TYPE_EXPRESSION_TREE);
    list_append(args, a1);
    list_append(args, a2);

    call->arguments = args;

    ExpressionTreePtr expr = expression_tree_init(FUNCALL);
    expr->data.function_ptr = call;

    // Statement: var x = ...
    StatementPtr stmt = statement_init(ST_VAR_DECL_ASSIGN);
    AssignStatementPtr asg = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    asg->var_name = nullptr;
    asg->value = nullptr;
    stmt->data = asg;

    statement_assign_set_name(stmt, strdup("x"));
    statement_assign_set_value(stmt, expr);

    // Program list
    List* program = nullptr;
    list_init(&program, DLL_TYPE_STATEMENT);
    list_append(program, stmt);

    // Generate code
    codegen_program(program);

    // Collect output
    std::string out;
    for (ListNode* n = output->first; n; n = n->next)
        out += (char*)n->data;

    // Debug print
    std::cout << "\n=== GENERATED STRCMP CODE BEGIN ===\n"
              << out
              << "\n=== GENERATED STRCMP CODE END ===\n";

    // --- CHECKS ---

    // built-in is defined
    EXPECT_NE(out.find("LABEL $$strcmp"), std::string::npos);

    // CALL must use $$$strcmp (because codegen wraps with $)
    EXPECT_NE(out.find("CALL $$strcmp"), std::string::npos);

    // argument passing
    EXPECT_NE(out.find("DEFVAR TF@%1"), std::string::npos);
    EXPECT_NE(out.find("DEFVAR TF@%2"), std::string::npos);

    // ensure the string literals appear
    EXPECT_NE(out.find("string@abc"), std::string::npos);
    EXPECT_NE(out.find("string@abd"), std::string::npos);

    // result must be read from TF@%retval1
    EXPECT_NE(out.find("TF@%retval1"), std::string::npos);

    // and then moved into x
    EXPECT_NE(out.find("MOVE LF@x LF@__tmp"), std::string::npos);

    // program must end with exit
    EXPECT_NE(out.find("EXIT int@0"), std::string::npos);


}

TEST(CodegenProgramTest, BuiltinOrdLiteral)
{
    // --- Output list ---
    List* output = nullptr;
    list_init(&output, DLL_TYPE_UNKNOWN);
    codegen_set_output_list(output);
    codegen_reset_counters();

    // --------------------------
    // program:
    //   var x = Ifj.ord("abc", 1);
    // --------------------------

    // arg1: "abc"
    ExpressionTreePtr s = expression_tree_init(STRING);
    s->data.str_value = strdup("abc");

    // arg2: 1
    ExpressionTreePtr index = expression_tree_init(NUMBER_INT);
    index->data.num_value = 1.0;

    // function call
    FunctionCallPtr call = (FunctionCallPtr) malloc(sizeof(FunctionCall));
    call->function_name = strdup("Ifj.ord");

    List* args = nullptr;
    list_init(&args, DLL_TYPE_EXPRESSION_TREE);
    list_append(args, s);
    list_append(args, index);

    call->arguments = args;

    ExpressionTreePtr expr = expression_tree_init(FUNCALL);
    expr->data.function_ptr = call;

    // statement: var x = ...
    StatementPtr stmt = statement_init(ST_VAR_DECL_ASSIGN);
    AssignStatementPtr asg = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    asg->var_name = nullptr;
    asg->value = nullptr;
    stmt->data = asg;

    statement_assign_set_name(stmt, strdup("x"));
    statement_assign_set_value(stmt, expr);

    // program list
    List* program = nullptr;
    list_init(&program, DLL_TYPE_STATEMENT);
    list_append(program, stmt);

    // generate
    codegen_program(program);

    // collect output
    std::string out;
    for (ListNode* n = output->first; n; n = n->next)
        out += (char*)n->data;

    // debug print
    std::cout << "\n=== GENERATED ORD CODE BEGIN ===\n"
              << out
              << "\n=== GENERATED ORD CODE END ===\n";

    // --- CHECKS ---

    // call
    //EXPECT_NE(out.find("CALL $$ord"), std::string::npos);

    // argument passing
  //  EXPECT_NE(out.find("DEFVAR TF@%1"), std::string::npos);
   // EXPECT_NE(out.find("DEFVAR TF@%2"), std::string::npos);

    // string literal
    EXPECT_NE(out.find("string@abc"), std::string::npos);

    // integer literal
    EXPECT_NE(out.find("int@1"), std::string::npos);

    // type checks
    EXPECT_NE(out.find("TYPE"), std::string::npos);

    // ISINT validation
    EXPECT_NE(out.find("ISINT"), std::string::npos);

    // result returned through TF@%retval1
  //  EXPECT_NE(out.find("TF@%retval1"), std::string::npos);

    // final store into x
    EXPECT_NE(out.find("MOVE LF@x LF@__tmp"), std::string::npos);

    // program exit
    EXPECT_NE(out.find("EXIT int@0"), std::string::npos);

}

TEST(CodegenProgramTest, ExpressionComplexArithmetic)
{
    // --- Output list ---
    List* output = nullptr;
    list_init(&output, DLL_TYPE_UNKNOWN);
    codegen_set_output_list(output);
    codegen_reset_counters();

    // BUILD EXPRESSION:
    // x = 1 + 2 * 3 - (4 < 5)

    // Literals
    ExpressionTreePtr one = expression_tree_init(NUMBER_INT);
    one->data.num_value = 1;

    ExpressionTreePtr two = expression_tree_init(NUMBER_INT);
    two->data.num_value = 2;

    ExpressionTreePtr three = expression_tree_init(NUMBER_INT);
    three->data.num_value = 3;

    ExpressionTreePtr four = expression_tree_init(NUMBER_INT);
    four->data.num_value = 4;

    ExpressionTreePtr five = expression_tree_init(NUMBER_INT);
    five->data.num_value = 5;

    // 2 * 3
    ExpressionTreePtr mul = expression_tree_init(OPERATOR);
    mul->data.operator_type = OT_MULTIPLY;
    mul->left = two;
    mul->right = three;

    // 1 + (2 * 3)
    ExpressionTreePtr add = expression_tree_init(OPERATOR);
    add->data.operator_type = OT_PLUS;
    add->left = one;
    add->right = mul;

    // 4 < 5
    ExpressionTreePtr lt = expression_tree_init(OPERATOR);
    lt->data.operator_type = OT_LESS;
    lt->left = four;
    lt->right = five;

    // (1 + 2*3) - (4 < 5)
    ExpressionTreePtr expr = expression_tree_init(OPERATOR);
    expr->data.operator_type = OT_MINUS;
    expr->left = add;
    expr->right = lt;

    // Statement: var x = expr
    StatementPtr stmt = statement_init(ST_VAR_DECL_ASSIGN);
    AssignStatementPtr asg = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    asg->var_name = nullptr;
    asg->value = nullptr;
    stmt->data = asg;

    statement_assign_set_name(stmt, strdup("x"));
    statement_assign_set_value(stmt, expr);

    // Program list
    List* program = nullptr;
    list_init(&program, DLL_TYPE_STATEMENT);
    list_append(program, stmt);

    // Generate output
    codegen_program(program);

    // Collect output
    std::string out;
    for (ListNode* n = output->first; n; n = n->next)
        out += (char*)n->data;

    std::cout << "\n=== GENERATED COMPLEX EXPRESSION CODE BEGIN ===\n"
              << out
              << "\n=== GENERATED COMPLEX EXPRESSION CODE END ===\n";

    // ---- Assertions ----

    // must contain MUL
    EXPECT_NE(out.find("MUL"), std::string::npos);

    // must contain ADD
    EXPECT_NE(out.find("ADD"), std::string::npos);

    // must contain SUB
    EXPECT_NE(out.find("SUB"), std::string::npos);

    // must contain LT
    EXPECT_NE(out.find("LT"), std::string::npos);

    // must contain TYPE (type-checking)
    EXPECT_NE(out.find("TYPE"), std::string::npos);

    // result must end up in LF@x
    EXPECT_NE(out.find("MOVE LF@x"), std::string::npos);

    // clean exit
    EXPECT_NE(out.find("EXIT int@0"), std::string::npos);

}


TEST(CodegenProgramTest, ExpressionStringNumberFloatConcat)
{
    // --- Output list ---
    List* output = nullptr;
    list_init(&output, DLL_TYPE_UNKNOWN);
    codegen_set_output_list(output);
    codegen_reset_counters();

    // Build expression: "a" + 5 + 6.3 + "b"

    // "a"
    ExpressionTreePtr A = expression_tree_init(STRING);
    A->data.str_value = strdup("a");

    // 5
    ExpressionTreePtr five = expression_tree_init(NUMBER_FLOAT);
    five->data.num_value = 5.0;

    // "a" + 5
    ExpressionTreePtr plus1 = expression_tree_init(OPERATOR);
    plus1->data.operator_type = OT_PLUS;
    plus1->left = A;
    plus1->right = five;

    // 6.3
    ExpressionTreePtr six3 = expression_tree_init(NUMBER_FLOAT);
    six3->data.num_value = 6.3;

    // ("a"+5) + 6.3
    ExpressionTreePtr plus2 = expression_tree_init(OPERATOR);
    plus2->data.operator_type = OT_PLUS;
    plus2->left = plus1;
    plus2->right = six3;

    // "b"
    ExpressionTreePtr B = expression_tree_init(STRING);
    B->data.str_value = strdup("b");

    // ((“a”+5)+6.3) + "b"
    ExpressionTreePtr finalExpr = expression_tree_init(OPERATOR);
    finalExpr->data.operator_type = OT_PLUS;
    finalExpr->left = plus2;
    finalExpr->right = B;

    // Statement: var x = expr
    StatementPtr stmt = statement_init(ST_VAR_DECL_ASSIGN);
    AssignStatementPtr asg = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    asg->var_name = nullptr;
    asg->value = nullptr;
    stmt->data = asg;

    statement_assign_set_name(stmt, strdup("x"));
    statement_assign_set_value(stmt, finalExpr);

    // Program list
    List* program = nullptr;
    list_init(&program, DLL_TYPE_STATEMENT);
    list_append(program, stmt);

    // Generate IFJcode25
    codegen_program(program);

    // Collect output
    std::string out;
    for (ListNode* n = output->first; n; n = n->next)
        out += (char*)n->data;

    std::cout << "\n=== GENERATED STRING-NUM-FLOAT-CONCAT CODE BEGIN ===\n"
              << out
              << "\n=== GENERATED STRING-NUM-FLOAT-CONCAT CODE END ===\n";

    // --- VALIDATION ---

    // Must generate ADD (multiple times)
    EXPECT_NE(out.find("ADD"), std::string::npos);

    // Must generate CONCAT (string concatenation path)
    EXPECT_NE(out.find("CONCAT"), std::string::npos);

    // Must generate TYPE instructions (type checking)
    EXPECT_NE(out.find("TYPE"), std::string::npos);

    // Must generate OR / AND used in type checks
    EXPECT_NE(out.find("OR"), std::string::npos);
    EXPECT_NE(out.find("AND"), std::string::npos);

    // Must include string literals "a" and "b"
    EXPECT_NE(out.find("string@a"), std::string::npos);
    EXPECT_NE(out.find("string@b"), std::string::npos);

    // Must include number literal 5
//    EXPECT_NE(out.find("int@5"), std::string::npos);

    // Float literal encoded (likely in hex format)
    EXPECT_TRUE(out.find("float@") != std::string::npos);

    // Final MOVE into x must exist
    EXPECT_NE(out.find("MOVE LF@x"), std::string::npos);

    // End of program
    EXPECT_NE(out.find("EXIT int@0"), std::string::npos);

}


TEST(CodegenProgramTest, ArithmeticSimple_1plus4mul6div5)
{
    // --- Output list ---
    List* output = nullptr;
    list_init(&output, DLL_TYPE_UNKNOWN);
    codegen_set_output_list(output);
    codegen_reset_counters();

    // ------- Build expression: 1 + 4 * 6 / 5 -------

    ExpressionTreePtr one = expression_tree_init(NUMBER_INT);
    one->data.num_value = 1;

    ExpressionTreePtr four = expression_tree_init(NUMBER_INT);
    four->data.num_value = 4;

    ExpressionTreePtr six = expression_tree_init(NUMBER_INT);
    six->data.num_value = 6;

    ExpressionTreePtr five = expression_tree_init(NUMBER_INT);
    five->data.num_value = 5;

    // 4 * 6
    ExpressionTreePtr mul = expression_tree_init(OPERATOR);
    mul->data.operator_type = OT_MULTIPLY;
    mul->left = four;
    mul->right = six;

    // (4*6) / 5
    ExpressionTreePtr div = expression_tree_init(OPERATOR);
    div->data.operator_type = OT_DIVIDE;
    div->left = mul;
    div->right = five;

    // 1 + (...)
    ExpressionTreePtr add = expression_tree_init(OPERATOR);
    add->data.operator_type = OT_PLUS;
    add->left = one;
    add->right = div;

    // Statement: var x = expr
    StatementPtr stmt = statement_init(ST_VAR_DECL_ASSIGN);
    AssignStatementPtr asg = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    asg->var_name = nullptr;
    asg->value = nullptr;
    stmt->data = asg;

    statement_assign_set_name(stmt, strdup("x"));
    statement_assign_set_value(stmt, add);

    // Program list
    List* program = nullptr;
    list_init(&program, DLL_TYPE_STATEMENT);
    list_append(program, stmt);

    // Generate code
    codegen_program(program);

    // Collect output
    std::string out;
    for (ListNode* n = output->first; n; n = n->next)
        out += (char*)n->data;

    std::cout << "\n=== GENERATED ARITHMETIC CODE BEGIN ===\n"
              << out
              << "\n=== GENERATED ARITHMETIC CODE END ===\n";

    // --- VALIDATION ---

    // Must contain multiplication
    EXPECT_NE(out.find("MUL"), std::string::npos);

    // Must contain division
    EXPECT_NE(out.find("DIV"), std::string::npos);

    // Must contain addition
    EXPECT_NE(out.find("ADD"), std::string::npos);

    // Type checks must exist
    EXPECT_NE(out.find("TYPE"), std::string::npos);

    // Must have temp variables
    EXPECT_NE(out.find("__tmp"), std::string::npos);

    // Must assign final result to x
    EXPECT_NE(out.find("MOVE LF@x"), std::string::npos);

    // Must have EXIT at end
    EXPECT_NE(out.find("EXIT int@0"), std::string::npos);

}

//PRO MUL TESTY:

TEST(CodegenProgramTest, Mul_IntInt)
{
    List* out = nullptr; list_init(&out, DLL_TYPE_UNKNOWN);
    codegen_set_output_list(out); codegen_reset_counters();

    ExpressionTreePtr a = expression_tree_init(NUMBER_INT); a->data.num_value = 2;
    ExpressionTreePtr b = expression_tree_init(NUMBER_INT); b->data.num_value = 3;

    ExpressionTreePtr mul = expression_tree_init(OPERATOR);
    mul->data.operator_type = OT_MULTIPLY;
    mul->left = a; mul->right = b;

    StatementPtr stmt = statement_init(ST_VAR_DECL_ASSIGN);
    AssignStatementPtr asg = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    stmt->data = asg;
    statement_assign_set_name(stmt, strdup("x"));
    statement_assign_set_value(stmt, mul);

    List* program = nullptr; list_init(&program, DLL_TYPE_STATEMENT);
    list_append(program, stmt);

    codegen_program(program);

    std::string s;
    for (ListNode* n = out->first; n; n = n->next) s += (char*)n->data;

    std::cout << "\n=== GENERATED STRING-NUM-FLOAT-CONCAT CODE BEGIN ===\n"
              << out
              << "\n=== GENERATED STRING-NUM-FLOAT-CONCAT CODE END ===\n";

    EXPECT_NE(s.find("MUL"), std::string::npos);
    EXPECT_NE(s.find("int@2"), std::string::npos);
    EXPECT_NE(s.find("int@3"), std::string::npos);
    EXPECT_NE(s.find("MOVE LF@x"), std::string::npos);
}

TEST(CodegenProgramTest, Mul_FloatInt)
{
    List* out = nullptr;
    list_init(&out, DLL_TYPE_UNKNOWN);
    codegen_set_output_list(out);
    codegen_reset_counters();

    // ---- FLOAT operand ----
    ExpressionTreePtr a = expression_tree_init(NUMBER_FLOAT);
    a->data.num_value = 2.0;   // správný typ

    // ---- INT operand ----
    ExpressionTreePtr b = expression_tree_init(NUMBER_INT);
    b->data.num_value = 3;

    // ---- a * b ----
    ExpressionTreePtr mul = expression_tree_init(OPERATOR);
    mul->data.operator_type = OT_MULTIPLY;
    mul->left = a;
    mul->right = b;

    // ---- x = a * b ----
    StatementPtr stmt = statement_init(ST_VAR_DECL_ASSIGN);
    AssignStatementPtr asg = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    stmt->data = asg;
    statement_assign_set_name(stmt, strdup("x"));
    statement_assign_set_value(stmt, mul);

    // ---- program ----
    List* program = nullptr;
    list_init(&program, DLL_TYPE_STATEMENT);
    list_append(program, stmt);

    // ---- generate ----
    codegen_program(program);

    std::string s;
    for (ListNode* n = out->first; n; n = n->next)
        s += (char*) n->data;

    std::cout << "\n=== GENERATED MUL FLOAT*INT ===\n"
              << s
              << "\n=== END ===\n";

    // ---- EXPECTATIONS ----

    // MUL musí být použit
    EXPECT_NE(s.find("MUL"), std::string::npos);

    // musí se objevit float konstanta ve formátu float@0x...
    EXPECT_NE(s.find("float@"), std::string::npos);

    // měl by proběhnout INT2FLOAT (konverze integer → float)
    EXPECT_NE(s.find("INT2FLOAT"), std::string::npos);

    // x musí být přiřazeno
    EXPECT_NE(s.find("MOVE LF@x"), std::string::npos);
}


TEST(CodegenProgramTest, Mul_StringInt)
{
    List* out = nullptr; list_init(&out, DLL_TYPE_UNKNOWN);
    codegen_set_output_list(out); codegen_reset_counters();

    ExpressionTreePtr s = expression_tree_init(STRING);
    s->data.str_value = strdup("ahoj");

    ExpressionTreePtr n = expression_tree_init(NUMBER_INT);
    n->data.num_value = 3;

    ExpressionTreePtr mul = expression_tree_init(OPERATOR);
    mul->data.operator_type = OT_MULTIPLY;
    mul->left = s; mul->right = n;

    StatementPtr stmt = statement_init(ST_VAR_DECL_ASSIGN);
    AssignStatementPtr asg = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    stmt->data = asg;
    statement_assign_set_name(stmt, strdup("x"));
    statement_assign_set_value(stmt, mul);

    List* program = nullptr; list_init(&program, DLL_TYPE_STATEMENT);
    list_append(program, stmt);

    codegen_program(program);

    std::string sOut;
    for (ListNode* n = out->first; n; n = n->next) sOut += (char*)n->data;

    std::cout << "\n=== GENERATED STRING-NUM-FLOAT-CONCAT CODE BEGIN ===\n"
              << out
              << "\n=== GENERATED STRING-NUM-FLOAT-CONCAT CODE END ===\n";

    EXPECT_NE(sOut.find("CONCAT"), std::string::npos);
    EXPECT_NE(sOut.find("ISINT"), std::string::npos);
    EXPECT_NE(sOut.find("LABEL $mul_loop_start"), std::string::npos);
    EXPECT_NE(sOut.find("string@ahoj"), std::string::npos);
}

TEST(CodegenProgramTest, Mul_StringFloat)
{
    List* out = nullptr; list_init(&out, DLL_TYPE_UNKNOWN);
    codegen_set_output_list(out); codegen_reset_counters();

    ExpressionTreePtr s = expression_tree_init(STRING);
    s->data.str_value = strdup("ahoj");

    ExpressionTreePtr n = expression_tree_init(NUMBER_INT);
    n->data.num_value = 3.0;

    ExpressionTreePtr mul = expression_tree_init(OPERATOR);
    mul->data.operator_type = OT_MULTIPLY;
    mul->left = s; mul->right = n;

    StatementPtr stmt = statement_init(ST_VAR_DECL_ASSIGN);
    AssignStatementPtr asg = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    stmt->data = asg;
    statement_assign_set_name(stmt, strdup("x"));
    statement_assign_set_value(stmt, mul);

    List* program = nullptr; list_init(&program, DLL_TYPE_STATEMENT);
    list_append(program, stmt);

    codegen_program(program);

    std::string sOut;
    for (ListNode* n = out->first; n; n = n->next) sOut += (char*)n->data;

    std::cout << "\n=== GENERATED STRING-NUM-FLOAT-CONCAT CODE BEGIN ===\n"
              << sOut
              << "\n=== GENERATED STRING-NUM-FLOAT-CONCAT CODE END ===\n";

    EXPECT_NE(sOut.find("EXIT int@26"), std::string::npos);
}

TEST(CodegenProgramTest, Mul_StringFloatNonInteger)
{
    List* out = nullptr; list_init(&out, DLL_TYPE_UNKNOWN);
    codegen_set_output_list(out); codegen_reset_counters();

    ExpressionTreePtr s = expression_tree_init(STRING);
    s->data.str_value = strdup("ahoj");

    ExpressionTreePtr n = expression_tree_init(NUMBER_INT);
    n->data.num_value = 3.5;

    ExpressionTreePtr mul = expression_tree_init(OPERATOR);
    mul->data.operator_type = OT_MULTIPLY;
    mul->left = s; mul->right = n;

    StatementPtr stmt = statement_init(ST_VAR_DECL_ASSIGN);
    AssignStatementPtr asg = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    stmt->data = asg;
    statement_assign_set_name(stmt, strdup("x"));
    statement_assign_set_value(stmt, mul);

    List* program = nullptr; list_init(&program, DLL_TYPE_STATEMENT);
    list_append(program, stmt);

    codegen_program(program);

    std::string sOut;
    for (ListNode* n = out->first; n; n = n->next) sOut += (char*)n->data;

    std::cout << "\n=== GENERATED STRING-NUM-FLOAT-CONCAT CODE BEGIN ===\n"
              << sOut
              << "\n=== GENERATED STRING-NUM-FLOAT-CONCAT CODE END ===\n";

    EXPECT_NE(sOut.find("EXIT int@26"), std::string::npos);
}


//ADD

static std::string run_codegen_on_expr(ExpressionTreePtr expr)
{
    List* output = nullptr;
    list_init(&output, DLL_TYPE_UNKNOWN);
    codegen_set_output_list(output);
    codegen_reset_counters();

    // var x = expr
    StatementPtr stmt = statement_init(ST_VAR_DECL_ASSIGN);
    AssignStatementPtr a = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    stmt->data = a;

    statement_assign_set_name(stmt, strdup("x"));
    statement_assign_set_value(stmt, expr);

    List* program = nullptr;
    list_init(&program, DLL_TYPE_STATEMENT);
    list_append(program, stmt);

    codegen_program(program);

    std::string out;
    for (ListNode* n = output->first; n; n = n->next)
        out += (char*)n->data;

    return out;
}

static ExpressionTreePtr num(double v)
{
    ExpressionTreePtr e = expression_tree_init(NUMBER_INT);
    e->data.num_value = v;
    return e;
}

static ExpressionTreePtr str(const char* s)
{
    ExpressionTreePtr e = expression_tree_init(STRING);
    e->data.str_value = strdup(s);
    return e;
}

static ExpressionTreePtr add(ExpressionTreePtr l, ExpressionTreePtr r)
{
    ExpressionTreePtr e = expression_tree_init(OPERATOR);
    e->data.operator_type = OT_PLUS;
    e->left = l;
    e->right = r;
    return e;
}

TEST(CodegenAddTest, Add_IntInt)
{
    std::string out = run_codegen_on_expr(add(num(2), num(3)));

    EXPECT_NE(out.find("ADD"), std::string::npos);
    EXPECT_NE(out.find("int@2"), std::string::npos);
    EXPECT_NE(out.find("int@3"), std::string::npos);
    EXPECT_NE(out.find("MOVE LF@x"), std::string::npos);
}

// INT literal
ExpressionTreePtr num(int x)
{
    ExpressionTreePtr e = expression_tree_init(NUMBER_INT);
    e->data.num_value = x;
    return e;
}

// FLOAT literal
ExpressionTreePtr numf(double x)
{
    ExpressionTreePtr e = expression_tree_init(NUMBER_FLOAT);
    e->data.num_value = x;       // důležité – používá správný union
    return e;
}



TEST(CodegenAddTest, Add_FloatInt)
{
    // float + int
    std::string out = run_codegen_on_expr(add(numf(2.5), num(3)));

    std::cout << "\n=== GENERATED ADD FLOAT+INT ===\n"
              << out
              << "\n=== END ===\n";

    // ADD musí být použito
    EXPECT_NE(out.find("ADD"), std::string::npos);

    // musí se objevit float konstanta (hex formát)
    EXPECT_NE(out.find("float@"), std::string::npos);

    // INT2FLOAT musí proběhnout
    EXPECT_NE(out.find("INT2FLOAT"), std::string::npos);

    // generátor pracuje korektně
}


TEST(CodegenAddTest, Add_IntFloat)
{
    std::string out = run_codegen_on_expr(add(num(4), num(1.2)));

    std::cout << "\n=== GENERATED STRING-NUM-FLOAT-CONCAT CODE BEGIN ===\n"
                 << out
                 << "\n=== GENERATED STRING-NUM-FLOAT-CONCAT CODE END ===\n";


    EXPECT_NE(out.find("ADD"), std::string::npos);
    EXPECT_NE(out.find("INT2FLOAT"), std::string::npos);
}

TEST(CodegenAddTest, Add_FloatFloat)
{
    // musí použít numf
    std::string out = run_codegen_on_expr(add(numf(1.5), numf(2.5)));

    std::cout << "\n=== GENERATED ADD FLOAT+FLOAT ===\n"
              << out
              << "\n=== END ===\n";

    EXPECT_NE(out.find("ADD"), std::string::npos);

    // musí tam být hex float konstanty
    EXPECT_NE(out.find("float@"), std::string::npos);

}


TEST(CodegenAddTest, Add_StringString)
{
    std::string out = run_codegen_on_expr(add(str("ahoj"), str("svet")));

    EXPECT_NE(out.find("CONCAT"), std::string::npos);
    EXPECT_NE(out.find("string@ahoj"), std::string::npos);
    EXPECT_NE(out.find("string@svet"), std::string::npos);
}

TEST(CodegenAddTest, Add_StringInt)
{
    std::string out = run_codegen_on_expr(add(str("A"), num(5)));

    EXPECT_NE(out.find("CONCAT"), std::string::npos);
    EXPECT_NE(out.find("string@A"), std::string::npos);
    EXPECT_NE(out.find("int@5"), std::string::npos);
}

TEST(CodegenAddTest, Add_IntString)
{
    std::string out = run_codegen_on_expr(add(num(7), str("B")));

    EXPECT_NE(out.find("CONCAT"), std::string::npos);
    EXPECT_NE(out.find("string@B"), std::string::npos);
    EXPECT_NE(out.find("int@7"), std::string::npos);
}

TEST(CodegenAddTest, Add_StringFloat_Error)
{
    std::string out = run_codegen_on_expr(add(str("A"), num(3.14)));

    EXPECT_NE(out.find("EXIT int@26"), std::string::npos);
}

TEST(CodegenAddTest, Add_FloatString_Error)
{
    std::string out = run_codegen_on_expr(add(num(3.14), str("A")));

    EXPECT_NE(out.find("EXIT int@26"), std::string::npos);
}


TEST(CodegenProgramTest, BuiltinFloorBasic)
{
    // ----- Init output -----
    List* output = nullptr;
    list_init(&output, DLL_TYPE_UNKNOWN);
    codegen_set_output_list(output);
    codegen_reset_counters();

    // ----- Expression: 3.7 -----
    ExpressionTreePtr num = expression_tree_init(NUMBER_FLOAT);
    num->data.num_value = 3.7;   // je to float literal

    // ----- Function call: Ifj.floor(3.7) -----
    FunctionCallPtr floorCall = (FunctionCallPtr) malloc(sizeof(FunctionCall));
    floorCall->function_name = strdup("Ifj.floor");

    List* args = nullptr;
    list_init(&args, DLL_TYPE_EXPRESSION_TREE);
    list_append(args, num);

    floorCall->arguments = args;

    ExpressionTreePtr floorExpr = expression_tree_init(FUNCALL);
    floorExpr->data.function_ptr = floorCall;

    // ----- Statement: var x = Ifj.floor(3.7) -----
    StatementPtr stmt = statement_init(ST_VAR_DECL_ASSIGN);
    AssignStatementPtr asg = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    memset(asg, 0, sizeof(AssignStatement));
    stmt->data = asg;

    statement_assign_set_name(stmt, strdup("x"));
    statement_assign_set_value(stmt, floorExpr);

    // ----- Program -----
    List* program = nullptr;
    list_init(&program, DLL_TYPE_STATEMENT);
    list_append(program, stmt);

    codegen_program(program);

    // ----- Convert output to string -----
    std::string out;
    for (ListNode* n = output->first; n; n = n->next) {
        out += (char*)n->data;
        out += '\n';
    }

    std::cout << "=== GENERATED FLOOR CODE ===\n"
              << out
              << "=== END ===\n";

    // ---------- CHECKS ----------

    // 1) Musí se objevit typová kontrola (TYPE)
    EXPECT_NE(out.find("TYPE"), std::string::npos);

    // 2) Musí být použita operace FLOAT2INT
    EXPECT_NE(out.find("FLOAT2INT"), std::string::npos);

    // 3) Výsledek musí být přiřazený do LF@x
    EXPECT_NE(out.find("MOVE LF@x"), std::string::npos);

    // 4) Program musí normálně skončit
    EXPECT_NE(out.find("EXIT int@0"), std::string::npos);


}

TEST(CodegenProgramTest, BuiltinOrdBasic)
{
    // ----- Init output -----
    List* output = nullptr;
    list_init(&output, DLL_TYPE_UNKNOWN);
    codegen_set_output_list(output);
    codegen_reset_counters();

    // ----- ARG 1: "abc" -----
    ExpressionTreePtr str = expression_tree_init(STRING);
    str->data.str_value = strdup("abc");

    // ----- ARG 2: 1 -----
    ExpressionTreePtr index = expression_tree_init(NUMBER_FLOAT);
    index->data.num_value = 1.0;      // i float literal num_value = 1.0 → "1"

    // ----- FUNCTION CALL: Ifj.ord("abc", 1) -----
    FunctionCallPtr ordCall = (FunctionCallPtr) malloc(sizeof(FunctionCall));
    ordCall->function_name = strdup("Ifj.ord");

    List* args = nullptr;
    list_init(&args, DLL_TYPE_EXPRESSION_TREE);
    list_append(args, str);
    list_append(args, index);

    ordCall->arguments = args;

    ExpressionTreePtr ordExpr = expression_tree_init(FUNCALL);
    ordExpr->data.function_ptr = ordCall;

    // ----- STATEMENT: var x = Ifj.ord("abc", 1) -----
    StatementPtr stmt = statement_init(ST_VAR_DECL_ASSIGN);

    AssignStatementPtr asg = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    memset(asg, 0, sizeof(AssignStatement));
    stmt->data = asg;

    statement_assign_set_name(stmt, strdup("x"));
    statement_assign_set_value(stmt, ordExpr);

    // ----- Program = [ stmt ] -----
    List* program = nullptr;
    list_init(&program, DLL_TYPE_STATEMENT);
    list_append(program, stmt);

    codegen_program(program);

    // ----- Collect output -----
    std::string out;
    for (ListNode* n = output->first; n; n = n->next) {
        out += static_cast<char*>(n->data);
        out += '\n';
    }

    // ----- Print output to STDERR so it always shows -----
    std::cerr << "=== GENERATED ORD CODE ===\n"
              << out
              << "=== END ===\n";

    // ---------- CHECKS ----------

    // musí být STRI2INT
    EXPECT_NE(out.find("STRI2INT"), std::string::npos);

    // musí se pohybovat s LF@x
    EXPECT_NE(out.find("MOVE LF@x"), std::string::npos);


    // program se ukončí korektně
    EXPECT_NE(out.find("EXIT int@0"), std::string::npos);
}


TEST(CodegenProgramTest, BuiltinChrBasic)
{
    // ----- Init output -----
    List* output = nullptr;
    list_init(&output, DLL_TYPE_UNKNOWN);
    codegen_set_output_list(output);
    codegen_reset_counters();

    // ----- ARGUMENT: 65 -----
    ExpressionTreePtr num = expression_tree_init(NUMBER_FLOAT);
    num->data.num_value = 65.0;  // stored as float, printed as "65"

    // ----- FUNCTION CALL: Ifj.chr(65) -----
    FunctionCallPtr chrCall = (FunctionCallPtr) malloc(sizeof(FunctionCall));
    chrCall->function_name = strdup("Ifj.chr");

    List* args = nullptr;
    list_init(&args, DLL_TYPE_EXPRESSION_TREE);
    list_append(args, num);

    chrCall->arguments = args;

    ExpressionTreePtr chrExpr = expression_tree_init(FUNCALL);
    chrExpr->data.function_ptr = chrCall;

    // ----- STATEMENT: var x = Ifj.chr(65) -----
    StatementPtr stmt = statement_init(ST_VAR_DECL_ASSIGN);

    AssignStatementPtr asg = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    memset(asg, 0, sizeof(AssignStatement));
    stmt->data = asg;

    statement_assign_set_name(stmt, strdup("x"));
    statement_assign_set_value(stmt, chrExpr);

    // ----- PROGRAM -----
    List* program = nullptr;
    list_init(&program, DLL_TYPE_STATEMENT);
    list_append(program, stmt);

    codegen_program(program);

    // ----- COLLECT OUTPUT -----
    std::string out;
    for (ListNode* n = output->first; n; n = n->next) {
        out += static_cast<char*>(n->data);
        out += '\n';
    }

    // ALWAYS print output
    std::cerr << "=== GENERATED CHR CODE ===\n"
              << out
              << "=== END ===\n";

    // ---------- CHECKS ----------

    // Musí proběhnout typová kontrola
    EXPECT_NE(out.find("TYPE"), std::string::npos);

    // Musí tam být ISINT kontrola integeru
    EXPECT_NE(out.find("ISINT"), std::string::npos);

    // Musí se použít INT2CHAR
    EXPECT_NE(out.find("INT2CHAR"), std::string::npos);

    // Výsledek musí skončit v LF@x
    EXPECT_NE(out.find("MOVE LF@x"), std::string::npos);

    // Program se uzavře korektně
    EXPECT_NE(out.find("EXIT int@0"), std::string::npos);
}


TEST(CodegenProgramTest, BuiltinSubstringBasic)
{
    // ----- Init output -----
    List* output = nullptr;
    list_init(&output, DLL_TYPE_UNKNOWN);
    codegen_set_output_list(output);
    codegen_reset_counters();

    // ----- ARG 1: "hello" -----
    ExpressionTreePtr s = expression_tree_init(STRING);
    s->data.str_value = strdup("hello");

    // ----- ARG 2: 1 -----
    ExpressionTreePtr i = expression_tree_init(NUMBER_INT);
    i->data.num_value = 1;

    // ----- ARG 3: 3 -----
    ExpressionTreePtr j = expression_tree_init(NUMBER_INT);
    j->data.num_value = 3;

    // ----- FUNCTION CALL: Ifj.substring("hello", 1, 3) -----
    FunctionCallPtr subCall = (FunctionCallPtr) malloc(sizeof(FunctionCall));
    subCall->function_name = strdup("Ifj.substring");

    List* args = nullptr;
    list_init(&args, DLL_TYPE_EXPRESSION_TREE);
    list_append(args, s);
    list_append(args, i);
    list_append(args, j);

    subCall->arguments = args;

    ExpressionTreePtr subExpr = expression_tree_init(FUNCALL);
    subExpr->data.function_ptr = subCall;

    // ----- STATEMENT: var x = Ifj.substring(...) -----
    StatementPtr stmt = statement_init(ST_VAR_DECL_ASSIGN);

    AssignStatementPtr asg = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    memset(asg, 0, sizeof(AssignStatement));
    stmt->data = asg;

    statement_assign_set_name(stmt, strdup("x"));
    statement_assign_set_value(stmt, subExpr);

    // ----- Program = [ stmt ] -----
    List* program = nullptr;
    list_init(&program, DLL_TYPE_STATEMENT);
    list_append(program, stmt);

    codegen_program(program);

    // ----- COLLECT OUTPUT -----
    std::string out;
    for (ListNode* n = output->first; n; n = n->next) {
        out += static_cast<char*>(n->data);
        out += '\n';
    }

    // ALWAYS print output
    std::cerr << "=== GENERATED SUBSTRING CODE ===\n"
              << out
              << "=== END ===\n";

    // ---------- CHECKS ----------

    // 1) Musí se objevit TYPE kontroly
    EXPECT_NE(out.find("TYPE"), std::string::npos);

    // 2) Musí tam být integer kontroly
    EXPECT_NE(out.find("ISINT"), std::string::npos);

    // 3) Musí tam být volání built-in funkce $$substring
    EXPECT_NE(out.find("CALL $$substring"), std::string::npos);

    // 4) Argumenty musí být vloženy do TF@%1, TF@%2, TF@%3
    EXPECT_NE(out.find("DEFVAR TF@%1"), std::string::npos);
    EXPECT_NE(out.find("DEFVAR TF@%2"), std::string::npos);
    EXPECT_NE(out.find("DEFVAR TF@%3"), std::string::npos);

    // 5) Výsledek se musí přesunout do LF@x
    EXPECT_NE(out.find("MOVE LF@x"), std::string::npos);

    // 7) Program musí skončit korektně
    EXPECT_NE(out.find("EXIT int@0"), std::string::npos);
}


TEST(CodegenProgramTest, ComplexIfArithmeticAndWrite)
{
    // ----- INIT -----
    List* output = nullptr;
    list_init(&output, DLL_TYPE_UNKNOWN);
    codegen_set_output_list(output);
    codegen_reset_counters();


    // ------------------------------
    // Build: var x = 0
    // ------------------------------
    ExpressionTreePtr val0 = expression_tree_init(NUMBER_INT);
    val0->data.num_value = 0;

    StatementPtr stmtVarX = statement_init(ST_VAR_DECL_ASSIGN);
    auto* asgX0 = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    memset(asgX0, 0, sizeof(AssignStatement));
    stmtVarX->data = asgX0;

    statement_assign_set_name(stmtVarX, strdup("x"));
    statement_assign_set_value(stmtVarX, val0);


    // ------------------------------
    // Build condition:
    //    (1 + 2 * 3) < (10 - 2)
    // ------------------------------

    // left inner: 2 * 3
    ExpressionTreePtr n2 = expression_tree_init(NUMBER_INT);
    n2->data.num_value = 2;

    ExpressionTreePtr n3 = expression_tree_init(NUMBER_INT);
    n3->data.num_value = 3;

    ExpressionTreePtr mul23 = expression_tree_init(OPERATOR);
    mul23->data.operator_type = OT_MULTIPLY;
    mul23->left  = n2;
    mul23->right = n3;

    // left side: 1 + (2 * 3)
    ExpressionTreePtr n1 = expression_tree_init(NUMBER_INT);
    n1->data.num_value = 1;

    ExpressionTreePtr leftExpr = expression_tree_init(OPERATOR);
    leftExpr->data.operator_type = OT_PLUS;
    leftExpr->left  = n1;
    leftExpr->right = mul23;

    // right side: 10 - 2
    ExpressionTreePtr n10 = expression_tree_init(NUMBER_INT);
    n10->data.num_value = 10;

    ExpressionTreePtr n2b = expression_tree_init(NUMBER_INT);
    n2b->data.num_value = 2;

    ExpressionTreePtr rightExpr = expression_tree_init(OPERATOR);
    rightExpr->data.operator_type = OT_MINUS;
    rightExpr->left  = n10;
    rightExpr->right = n2b;

    // whole condition: leftExpr < rightExpr
    ExpressionTreePtr cond = expression_tree_init(OPERATOR);
    cond->data.operator_type = OT_LESS;
    cond->left  = leftExpr;
    cond->right = rightExpr;


    // ------------------------------
    // Build IF body: x = (4 + 5) * (6 - 1)
    // ------------------------------

    ExpressionTreePtr n4 = expression_tree_init(NUMBER_INT);
    n4->data.num_value = 4;

    ExpressionTreePtr n5 = expression_tree_init(NUMBER_INT);
    n5->data.num_value = 5;

    ExpressionTreePtr add45 = expression_tree_init(OPERATOR);
    add45->data.operator_type = OT_PLUS;
    add45->left  = n4;
    add45->right = n5;

    ExpressionTreePtr n6 = expression_tree_init(NUMBER_INT);
    n6->data.num_value = 6;

    ExpressionTreePtr n1b = expression_tree_init(NUMBER_INT);
    n1b->data.num_value = 1;

    ExpressionTreePtr sub61 = expression_tree_init(OPERATOR);
    sub61->data.operator_type = OT_MINUS;
    sub61->left  = n6;
    sub61->right = n1b;

    ExpressionTreePtr mulExpr = expression_tree_init(OPERATOR);
    mulExpr->data.operator_type = OT_MULTIPLY;
    mulExpr->left  = add45;
    mulExpr->right = sub61;

    StatementPtr stmtIfAssign = statement_init(ST_ASSIGN);
    auto* asgIf = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    memset(asgIf, 0, sizeof(AssignStatement));
    stmtIfAssign->data = asgIf;
    statement_assign_set_name(stmtIfAssign, strdup("x"));
    statement_assign_set_value(stmtIfAssign, mulExpr);

    List* ifList = nullptr;
    list_init(&ifList, DLL_TYPE_STATEMENT);
    list_append(ifList, stmtIfAssign);


    // ------------------------------
    // Build ELSE body: x = 999
    // ------------------------------
    ExpressionTreePtr n999 = expression_tree_init(NUMBER_INT);
    n999->data.num_value = 999;

    StatementPtr stmtElseAssign = statement_init(ST_ASSIGN);
    auto* asgElse = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    memset(asgElse, 0, sizeof(AssignStatement));
    stmtElseAssign->data = asgElse;
    statement_assign_set_name(stmtElseAssign, strdup("x"));
    statement_assign_set_value(stmtElseAssign, n999);

    List* elseList = nullptr;
    list_init(&elseList, DLL_TYPE_STATEMENT);
    list_append(elseList, stmtElseAssign);


    // ------------------------------
    // Build IF statement object
    // ------------------------------
    StatementPtr stmtIf = statement_init(ST_COND_IF);

    IfStatementPtr ifs = (IfStatementPtr) malloc(sizeof(IfStatement));
    memset(ifs, 0, sizeof(IfStatement));
    stmtIf->data = ifs;

    ifs->condition      = cond;
    ifs->statements     = ifList;
    ifs->else_statements = elseList;


    // ------------------------------
    // Build write(x)
    // ------------------------------

    ExpressionTreePtr varX = expression_tree_init(VARIABLE);
    varX->data.var_name = strdup("x");

    FunctionCallPtr writeCall = (FunctionCallPtr) malloc(sizeof(FunctionCall));
    writeCall->function_name = strdup("Ifj.write");

    List* wArgs = nullptr;
    list_init(&wArgs, DLL_TYPE_EXPRESSION_TREE);
    list_append(wArgs, varX);
    writeCall->arguments = wArgs;

    ExpressionTreePtr writeExpr = expression_tree_init(FUNCALL);
    writeExpr->data.function_ptr = writeCall;

    StatementPtr stmtWrite = statement_init(ST_VAR_DECL_ASSIGN);
    auto* asgWrite = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    memset(asgWrite, 0, sizeof(AssignStatement));
    stmtWrite->data = asgWrite;
    statement_assign_set_name(stmtWrite, strdup("__tmpw"));
    statement_assign_set_value(stmtWrite, writeExpr);


    // ------------------------------
    // Program = [ var x=0, if(...), write(x) ]
    // ------------------------------
    List* program = nullptr;
    list_init(&program, DLL_TYPE_STATEMENT);
    list_append(program, stmtVarX);
    list_append(program, stmtIf);
    list_append(program, stmtWrite);

    codegen_program(program);


    // ------------------------------
    //  Print and collect output
    // ------------------------------
    std::string out;
    for (ListNode* n = output->first; n; n = n->next) {
        out += (char*)n->data;
        out += '\n';
    }

    std::cerr << "=== COMPLEX IF/EXPRESSION/WRITE ===\n"
              << out
              << "=== END ===\n";

    // ---------- CHECKS ----------

    EXPECT_NE(out.find("LT"), std::string::npos);          // podmínka
    EXPECT_NE(out.find("MUL"), std::string::npos);         // arithmetic
    EXPECT_NE(out.find("ADD"), std::string::npos);
    EXPECT_NE(out.find("SUB"), std::string::npos);

    EXPECT_NE(out.find("$else_"), std::string::npos);      // else větev
    EXPECT_NE(out.find("$ifend_"), std::string::npos);     // end if
    EXPECT_NE(out.find("WRITE"), std::string::npos);       // write(x)
    EXPECT_NE(out.find("EXIT int@0"), std::string::npos);  // korektní konec
}


TEST(CodegenProgramTest, Extreme_If_While_Nested_Builtins_Expressions)
{
    // --- Init ---
    List* output = nullptr;
    list_init(&output, DLL_TYPE_UNKNOWN);
    codegen_set_output_list(output);
    codegen_reset_counters();

    // -----------------------------------------------------------
    // var x = 0
    // -----------------------------------------------------------
    ExpressionTreePtr zero = expression_tree_init(NUMBER_INT);
    zero->data.num_value = 0;

    StatementPtr stmtVarX = statement_init(ST_VAR_DECL_ASSIGN);
    auto* asgX = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    memset(asgX, 0, sizeof(AssignStatement));
    stmtVarX->data = asgX;

    statement_assign_set_name(stmtVarX, strdup("x"));
    statement_assign_set_value(stmtVarX, zero);

    // -----------------------------------------------------------
    // var s = "abcdefghi"
    // -----------------------------------------------------------
    ExpressionTreePtr strInit = expression_tree_init(STRING);
    strInit->data.str_value = strdup("abcdefghi");

    StatementPtr stmtVarS = statement_init(ST_VAR_DECL_ASSIGN);
    auto* asgS = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    memset(asgS, 0, sizeof(AssignStatement));
    stmtVarS->data = asgS;

    statement_assign_set_name(stmtVarS, strdup("s"));
    statement_assign_set_value(stmtVarS, strInit);

    // -----------------------------------------------------------
    // var i = 0
    // -----------------------------------------------------------
    ExpressionTreePtr zero2 = expression_tree_init(NUMBER_INT);
    zero2->data.num_value = 0;

    StatementPtr stmtVarI = statement_init(ST_VAR_DECL_ASSIGN);
    auto* asgI = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    memset(asgI, 0, sizeof(AssignStatement));
    stmtVarI->data = asgI;

    statement_assign_set_name(stmtVarI, strdup("i"));
    statement_assign_set_value(stmtVarI, zero2);

    // -----------------------------------------------------------
    // WHILE condition: (i < 5)
    // -----------------------------------------------------------
    ExpressionTreePtr varI1 = expression_tree_init(VARIABLE);
    varI1->data.var_name = strdup("i");

    ExpressionTreePtr five = expression_tree_init(NUMBER_INT);
    five->data.num_value = 5;

    ExpressionTreePtr condWhile = expression_tree_init(OPERATOR);
    condWhile->data.operator_type = OT_LESS;
    condWhile->left = varI1;
    condWhile->right = five;

    // Prepare WHILE body list
    List* whileList = nullptr;
    list_init(&whileList, DLL_TYPE_STATEMENT);

    // -----------------------------------------------------------
    // IF condition inside while: (i*2) < Ifj.ord("z",0)
    // -----------------------------------------------------------

    // i * 2
    ExpressionTreePtr varI2 = expression_tree_init(VARIABLE);
    varI2->data.var_name = strdup("i");

    ExpressionTreePtr two = expression_tree_init(NUMBER_INT);
    two->data.num_value = 2;

    ExpressionTreePtr mul_i2 = expression_tree_init(OPERATOR);
    mul_i2->data.operator_type = OT_MULTIPLY;
    mul_i2->left = varI2;
    mul_i2->right = two;

    // Ifj.ord("z",0)
    ExpressionTreePtr zchar = expression_tree_init(STRING);
    zchar->data.str_value = strdup("z");

    ExpressionTreePtr zeroIdx = expression_tree_init(NUMBER_INT);
    zeroIdx->data.num_value = 0;

    FunctionCallPtr ordCall = (FunctionCallPtr) malloc(sizeof(FunctionCall));
    ordCall->function_name = strdup("Ifj.ord");

    List* ordArgs = nullptr;
    list_init(&ordArgs, DLL_TYPE_EXPRESSION_TREE);
    list_append(ordArgs, zchar);
    list_append(ordArgs, zeroIdx);

    ordCall->arguments = ordArgs;

    ExpressionTreePtr ordExpr = expression_tree_init(FUNCALL);
    ordExpr->data.function_ptr = ordCall;

    // final IF condition
    ExpressionTreePtr condIf = expression_tree_init(OPERATOR);
    condIf->data.operator_type = OT_LESS;
    condIf->left = mul_i2;
    condIf->right = ordExpr;

    // -----------------------------------------------------------
    // IF branch: x = x + Ifj.ord(s, i)
    // -----------------------------------------------------------

    // ord(s, i)
    ExpressionTreePtr varS1 = expression_tree_init(VARIABLE);
    varS1->data.var_name = strdup("s");

    ExpressionTreePtr varI3 = expression_tree_init(VARIABLE);
    varI3->data.var_name = strdup("i");

    FunctionCallPtr ordCall2 = (FunctionCallPtr) malloc(sizeof(FunctionCall));
    ordCall2->function_name = strdup("Ifj.ord");

    List* ordArgs2 = nullptr;
    list_init(&ordArgs2, DLL_TYPE_EXPRESSION_TREE);
    list_append(ordArgs2, varS1);
    list_append(ordArgs2, varI3);

    ordCall2->arguments = ordArgs2;

    ExpressionTreePtr ordExpr2 = expression_tree_init(FUNCALL);
    ordExpr2->data.function_ptr = ordCall2;

    // x + ord(...)
    ExpressionTreePtr varX1 = expression_tree_init(VARIABLE);
    varX1->data.var_name = strdup("x");

    ExpressionTreePtr addExpr = expression_tree_init(OPERATOR);
    addExpr->data.operator_type = OT_PLUS;
    addExpr->left = varX1;
    addExpr->right = ordExpr2;

    StatementPtr stmtIf_Assign = statement_init(ST_ASSIGN);
    auto* asgIf = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    memset(asgIf, 0, sizeof(AssignStatement));
    stmtIf_Assign->data = asgIf;

    statement_assign_set_name(stmtIf_Assign, strdup("x"));
    statement_assign_set_value(stmtIf_Assign, addExpr);

    List* ifList = nullptr;
    list_init(&ifList, DLL_TYPE_STATEMENT);
    list_append(ifList, stmtIf_Assign);

    // -----------------------------------------------------------
    // ELSE branch:
    // s = Ifj.substring(s, i, i+3)
    // s = s + Ifj.chr(65+i)
    // -----------------------------------------------------------

    // --- substring(s, i, i+3) ---
    ExpressionTreePtr varS2 = expression_tree_init(VARIABLE);
    varS2->data.var_name = strdup("s");

    ExpressionTreePtr varI4 = expression_tree_init(VARIABLE);
    varI4->data.var_name = strdup("i");

    // i + 3
    ExpressionTreePtr three = expression_tree_init(NUMBER_INT);
    three->data.num_value = 3;

    ExpressionTreePtr iPlus3 = expression_tree_init(OPERATOR);
    iPlus3->data.operator_type = OT_PLUS;
    iPlus3->left = varI4;
    iPlus3->right = three;

    // call substring
    FunctionCallPtr subCall = (FunctionCallPtr) malloc(sizeof(FunctionCall));
    subCall->function_name = strdup("Ifj.substring");

    List* subArgs = nullptr;
    list_init(&subArgs, DLL_TYPE_EXPRESSION_TREE);
    list_append(subArgs, varS2);
    list_append(subArgs, varI4);
    list_append(subArgs, iPlus3);

    subCall->arguments = subArgs;

    ExpressionTreePtr subExpr = expression_tree_init(FUNCALL);
    subExpr->data.function_ptr = subCall;

    StatementPtr stmtElseSubstring = statement_init(ST_ASSIGN);
    auto* asgSub = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    memset(asgSub, 0, sizeof(AssignStatement));
    stmtElseSubstring->data = asgSub;

    statement_assign_set_name(stmtElseSubstring, strdup("s"));
    statement_assign_set_value(stmtElseSubstring, subExpr);

    // --- s = s + chr(65 + i) ---
    ExpressionTreePtr varS3 = expression_tree_init(VARIABLE);
    varS3->data.var_name = strdup("s");

    ExpressionTreePtr num65 = expression_tree_init(NUMBER_INT);
    num65->data.num_value = 65;

    ExpressionTreePtr varI5 = expression_tree_init(VARIABLE);
    varI5->data.var_name = strdup("i");

    ExpressionTreePtr sixtyFivePlusI = expression_tree_init(OPERATOR);
    sixtyFivePlusI->data.operator_type = OT_PLUS;
    sixtyFivePlusI->left = num65;
    sixtyFivePlusI->right = varI5;

    FunctionCallPtr chrCall = (FunctionCallPtr) malloc(sizeof(FunctionCall));
    chrCall->function_name = strdup("Ifj.chr");

    List* chrArgs = nullptr;
    list_init(&chrArgs, DLL_TYPE_EXPRESSION_TREE);
    list_append(chrArgs, sixtyFivePlusI);

    chrCall->arguments = chrArgs;

    ExpressionTreePtr chrExpr = expression_tree_init(FUNCALL);
    chrExpr->data.function_ptr = chrCall;

    ExpressionTreePtr concatExpr = expression_tree_init(OPERATOR);
    concatExpr->data.operator_type = OT_PLUS; // string addition → CONCAT in IFJcode
    concatExpr->left = varS3;
    concatExpr->right = chrExpr;

    StatementPtr stmtElseConcat = statement_init(ST_ASSIGN);
    auto* asgConcat = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    memset(asgConcat, 0, sizeof(AssignStatement));
    stmtElseConcat->data = asgConcat;

    statement_assign_set_name(stmtElseConcat, strdup("s"));
    statement_assign_set_value(stmtElseConcat, concatExpr);

    // ELSE list
    List* elseList = nullptr;
    list_init(&elseList, DLL_TYPE_STATEMENT);
    list_append(elseList, stmtElseSubstring);
    list_append(elseList, stmtElseConcat);

    // -----------------------------------------------------------
    // Construct IF statement node
    // -----------------------------------------------------------
    StatementPtr stmtIf = statement_init(ST_COND_IF);

    IfStatementPtr ifData = (IfStatementPtr) malloc(sizeof(IfStatement));
    memset(ifData, 0, sizeof(IfStatement));
    stmtIf->data = ifData;

    ifData->condition = condIf;
    ifData->statements = ifList;
    ifData->else_statements = elseList;

    // Add IF to WHILE body
    list_append(whileList, stmtIf);

    // -----------------------------------------------------------
    // i = i + 1
    // -----------------------------------------------------------
    ExpressionTreePtr varI6 = expression_tree_init(VARIABLE);
    varI6->data.var_name = strdup("i");

    ExpressionTreePtr one = expression_tree_init(NUMBER_INT);
    one->data.num_value = 1;

    ExpressionTreePtr iPlus1 = expression_tree_init(OPERATOR);
    iPlus1->data.operator_type = OT_PLUS;
    iPlus1->left = varI6;
    iPlus1->right = one;

    StatementPtr stmtIinc = statement_init(ST_ASSIGN);
    auto* asgInc = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    memset(asgInc, 0, sizeof(AssignStatement));
    stmtIinc->data = asgInc;

    statement_assign_set_name(stmtIinc, strdup("i"));
    statement_assign_set_value(stmtIinc, iPlus1);

    list_append(whileList, stmtIinc);

    // -----------------------------------------------------------
    // WHILE statement
    // -----------------------------------------------------------
    StatementPtr stmtWhile = statement_init(ST_LOOP_WHILE);

    WhileStatementPtr wData = (WhileStatementPtr) malloc(sizeof(WhileStatement));
    memset(wData, 0, sizeof(WhileStatement));
    stmtWhile->data = wData;

    wData->condition = condWhile;
    wData->statements = whileList;


    // -----------------------------------------------------------
    // Final write(x)
    // -----------------------------------------------------------
    ExpressionTreePtr varX2 = expression_tree_init(VARIABLE);
    varX2->data.var_name = strdup("x");

    FunctionCallPtr write1 = (FunctionCallPtr) malloc(sizeof(FunctionCall));
    write1->function_name = strdup("Ifj.write");

    List* w1args = nullptr;
    list_init(&w1args, DLL_TYPE_EXPRESSION_TREE);
    list_append(w1args, varX2);
    write1->arguments = w1args;

    ExpressionTreePtr writeExpr1 = expression_tree_init(FUNCALL);
    writeExpr1->data.function_ptr = write1;

    StatementPtr stmtWriteX = statement_init(ST_VAR_DECL_ASSIGN);
    auto* asgW1 = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    memset(asgW1, 0, sizeof(AssignStatement));
    stmtWriteX->data = asgW1;
    statement_assign_set_name(stmtWriteX, strdup("__tmpw1"));
    statement_assign_set_value(stmtWriteX, writeExpr1);

    // -----------------------------------------------------------
    // Final write(s)
    // -----------------------------------------------------------
    ExpressionTreePtr varS4 = expression_tree_init(VARIABLE);
    varS4->data.var_name = strdup("s");

    FunctionCallPtr write2 = (FunctionCallPtr) malloc(sizeof(FunctionCall));
    write2->function_name = strdup("Ifj.write");

    List* w2args = nullptr;
    list_init(&w2args, DLL_TYPE_EXPRESSION_TREE);
    list_append(w2args, varS4);
    write2->arguments = w2args;

    ExpressionTreePtr writeExpr2 = expression_tree_init(FUNCALL);
    writeExpr2->data.function_ptr = write2;

    StatementPtr stmtWriteS = statement_init(ST_VAR_DECL_ASSIGN);
    auto* asgW2 = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    memset(asgW2, 0, sizeof(AssignStatement));
    stmtWriteS->data = asgW2;
    statement_assign_set_name(stmtWriteS, strdup("__tmpw2"));
    statement_assign_set_value(stmtWriteS, writeExpr2);


    // -----------------------------------------------------------
    // PROGRAM: x=0, s="...", i=0, while {...}, write(x), write(s)
    // -----------------------------------------------------------
    List* program = nullptr;
    list_init(&program, DLL_TYPE_STATEMENT);
    list_append(program, stmtVarX);
    list_append(program, stmtVarS);
    list_append(program, stmtVarI);
    list_append(program, stmtWhile);
    list_append(program, stmtWriteX);
    list_append(program, stmtWriteS);

    // Generate code
    codegen_program(program);

    // Collect
    std::string out;
    for (ListNode* n = output->first; n; n = n->next) {
        out += (char*)n->data;
        out += '\n';
    }

    std::string path = std::string(__FILE__);
    path = path.substr(0, path.find_last_of("/\\"));   // directory of this test file

    std::ofstream f(path + "/vystup.ifj", std::ios::trunc);
    f << out;
    f.close();


    std::cerr << "=== EXTREME CODEGEN TEST ===\n"
              << out
              << "=== END ===\n";

    // Some core checks
    EXPECT_NE(out.find("LABEL $while_start_"), std::string::npos);
    EXPECT_NE(out.find("LABEL $while_end_"), std::string::npos);
    EXPECT_NE(out.find("CALL $$substring"), std::string::npos);
    EXPECT_NE(out.find("STRI2INT"), std::string::npos);   // ord
    EXPECT_NE(out.find("INT2CHAR"), std::string::npos);   // chr
    EXPECT_NE(out.find("CONCAT"), std::string::npos);     // string +
    EXPECT_NE(out.find("WRITE"), std::string::npos);      // output
    EXPECT_NE(out.find("EXIT int@0"), std::string::npos); // valid termination
}


TEST(CodegenProgramTest, SimpleWhileLoop)
{
    // ----- Init -----
    List* output = nullptr;
    list_init(&output, DLL_TYPE_UNKNOWN);
    codegen_set_output_list(output);
    codegen_reset_counters();

    // -----------------------------------------------------------
    // var i = 0
    // -----------------------------------------------------------
    ExpressionTreePtr zero1 = expression_tree_init(NUMBER_INT);
    zero1->data.num_value = 0;

    StatementPtr stmtVarI = statement_init(ST_VAR_DECL_ASSIGN);
    auto* asgI = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    memset(asgI, 0, sizeof(AssignStatement));
    stmtVarI->data = asgI;

    statement_assign_set_name(stmtVarI, strdup("i"));
    statement_assign_set_value(stmtVarI, zero1);

    // -----------------------------------------------------------
    // var x = 0
    // -----------------------------------------------------------
    ExpressionTreePtr zero2 = expression_tree_init(NUMBER_INT);
    zero2->data.num_value = 0;

    StatementPtr stmtVarX = statement_init(ST_VAR_DECL_ASSIGN);
    auto* asgX = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    memset(asgX, 0, sizeof(AssignStatement));
    stmtVarX->data = asgX;

    statement_assign_set_name(stmtVarX, strdup("x"));
    statement_assign_set_value(stmtVarX, zero2);

    // -----------------------------------------------------------
    // while (i < 3)
    // -----------------------------------------------------------
    ExpressionTreePtr varIcond = expression_tree_init(VARIABLE);
    varIcond->data.var_name = strdup("i");

    ExpressionTreePtr three = expression_tree_init(NUMBER_INT);
    three->data.num_value = 3;

    ExpressionTreePtr cond = expression_tree_init(OPERATOR);
    cond->data.operator_type = OT_LESS;
    cond->left  = varIcond;
    cond->right = three;

    // WHILE body list
    List* whileList = nullptr;
    list_init(&whileList, DLL_TYPE_STATEMENT);

    // -----------------------------------------------------------
    // x = x + 2
    // -----------------------------------------------------------
    ExpressionTreePtr varX1 = expression_tree_init(VARIABLE);
    varX1->data.var_name = strdup("x");

    ExpressionTreePtr two = expression_tree_init(NUMBER_INT);
    two->data.num_value = 2;

    ExpressionTreePtr sum = expression_tree_init(OPERATOR);
    sum->data.operator_type = OT_PLUS;
    sum->left  = varX1;
    sum->right = two;

    StatementPtr stmtAddX = statement_init(ST_ASSIGN);
    auto* asgAddX = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    memset(asgAddX, 0, sizeof(AssignStatement));
    stmtAddX->data = asgAddX;

    statement_assign_set_name(stmtAddX, strdup("x"));
    statement_assign_set_value(stmtAddX, sum);

    list_append(whileList, stmtAddX);

    // -----------------------------------------------------------
    // i = i + 1
    // -----------------------------------------------------------
    ExpressionTreePtr varI2 = expression_tree_init(VARIABLE);
    varI2->data.var_name = strdup("i");

    ExpressionTreePtr one = expression_tree_init(NUMBER_INT);
    one->data.num_value = 1;

    ExpressionTreePtr iPlus1 = expression_tree_init(OPERATOR);
    iPlus1->data.operator_type = OT_PLUS;
    iPlus1->left  = varI2;
    iPlus1->right = one;

    StatementPtr stmtIncI = statement_init(ST_ASSIGN);
    auto* asgIncI = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    memset(asgIncI, 0, sizeof(AssignStatement));
    stmtIncI->data = asgIncI;

    statement_assign_set_name(stmtIncI, strdup("i"));
    statement_assign_set_value(stmtIncI, iPlus1);

    list_append(whileList, stmtIncI);

    // -----------------------------------------------------------
    // Build WHILE statement
    // -----------------------------------------------------------
    StatementPtr stmtWhile = statement_init(ST_LOOP_WHILE);
    WhileStatementPtr wData = (WhileStatementPtr) malloc(sizeof(WhileStatement));
    memset(wData, 0, sizeof(WhileStatement));
    stmtWhile->data = wData;

    wData->condition = cond;
    wData->statements = whileList;

    // -----------------------------------------------------------
    // Final: Ifj.write(x)
    // -----------------------------------------------------------
    ExpressionTreePtr varXFinal = expression_tree_init(VARIABLE);
    varXFinal->data.var_name = strdup("x");

    FunctionCallPtr writeCall = (FunctionCallPtr) malloc(sizeof(FunctionCall));
    writeCall->function_name = strdup("Ifj.write");

    List* writeArgs = nullptr;
    list_init(&writeArgs, DLL_TYPE_EXPRESSION_TREE);
    list_append(writeArgs, varXFinal);

    writeCall->arguments = writeArgs;

    ExpressionTreePtr writeExpr = expression_tree_init(FUNCALL);
    writeExpr->data.function_ptr = writeCall;

    StatementPtr stmtWrite = statement_init(ST_VAR_DECL_ASSIGN);
    auto* asgWrite = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    memset(asgWrite, 0, sizeof(AssignStatement));
    stmtWrite->data = asgWrite;

    statement_assign_set_name(stmtWrite, strdup("__tmp_write"));
    statement_assign_set_value(stmtWrite, writeExpr);

    // -----------------------------------------------------------
    // PROGRAM = [ var i, var x, while, write ]
    // -----------------------------------------------------------
    List* program = nullptr;
    list_init(&program, DLL_TYPE_STATEMENT);
    list_append(program, stmtVarI);
    list_append(program, stmtVarX);
    list_append(program, stmtWhile);
    list_append(program, stmtWrite);

    codegen_program(program);

    // -----------------------------------------------------------
    // GET OUTPUT
    // -----------------------------------------------------------
    std::string out;
    for (ListNode* n = output->first; n; n = n->next) {
        out += (char*)n->data;
        out += '\n';
    }

    std::string path = std::string(__FILE__);
    path = path.substr(0, path.find_last_of("/\\"));   // directory of this test file

    std::ofstream f(path + "/vystup.ifj", std::ios::trunc);
    f << out;
    f.close();

    // print always
    std::cerr << "=== SIMPLE WHILE CODE ===\n"
              << out
              << "=== END ===\n";

    // ---------- CHECKS ----------
    EXPECT_NE(out.find("LABEL $while_start_"), std::string::npos);
    EXPECT_NE(out.find("LABEL $while_end_"), std::string::npos);
    EXPECT_NE(out.find("LT"), std::string::npos);       // comparison i < 3
    EXPECT_NE(out.find("ADD"), std::string::npos);      // x = x + 2 AND i + 1
    EXPECT_NE(out.find("WRITE"), std::string::npos);    // final output
    EXPECT_NE(out.find("EXIT int@0"), std::string::npos);
}



TEST(CodegenProgramTest, Mul_IntFloat)
{
    List* out = nullptr; list_init(&out, DLL_TYPE_UNKNOWN);
    codegen_set_output_list(out); codegen_reset_counters();

    ExpressionTreePtr a = expression_tree_init(NUMBER_INT); a->data.num_value = 3;
    ExpressionTreePtr b = expression_tree_init(NUMBER_FLOAT); b->data.num_value = 2.0;

    ExpressionTreePtr mul = expression_tree_init(OPERATOR);
    mul->data.operator_type = OT_MULTIPLY;
    mul->left = a; mul->right = b;

    StatementPtr stmt = statement_init(ST_VAR_DECL_ASSIGN);
    AssignStatementPtr asg = (AssignStatementPtr) malloc(sizeof(AssignStatement));
    stmt->data = asg;
    statement_assign_set_name(stmt, strdup("x"));
    statement_assign_set_value(stmt, mul);

    List* program = nullptr; list_init(&program, DLL_TYPE_STATEMENT);
    list_append(program, stmt);

    codegen_program(program);

    std::string s;
    for (ListNode* n = out->first; n; n = n->next) s += (char*)n->data;

    std::string path = std::string(__FILE__);
    path = path.substr(0, path.find_last_of("/\\"));   // directory of this test file

    std::ofstream f(path + "/vystup.ifj", std::ios::trunc);
    f << s;
    f.close();

    std::cout << "\n=== GENERATED STRING-NUM-FLOAT-CONCAT CODE BEGIN ===\n"
              << s
              << "\n=== GENERATED STRING-NUM-FLOAT-CONCAT CODE END ===\n";

    EXPECT_NE(s.find("MUL"), std::string::npos);
    EXPECT_NE(s.find("float@"), std::string::npos);
    EXPECT_NE(s.find("INT2FLOAT"), std::string::npos);
    EXPECT_NE(s.find("MOVE LF@x"), std::string::npos);
}
*/





