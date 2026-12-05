#include "../include/tailor.h"
#include "../include/report.h"

struct TailorContext {
    treeNode_t * derivative;
    varTable_t * table;
    size_t count;
};

static err_t AttachFirstValue(treeNode_t * curr_parent,
                              const varTable_t * table,
                              const DiffContext * ctx);

static err_t TailorContextCtor(const DiffContext * diff_ctx,
                               TailorContext * tailor_ctx,
                               varTable_t * tailor_table);
static err_t TailorContextDtor(TailorContext * tailor_ctx);

static treeNode_t * CreateTailorMember(TailorContext * tailor_ctx, const DiffContext * ctx);

static err_t AttachTailorMember(treeNode_t * parent, treeNode_t * member);

err_t GetTailorExpression(const DiffContext * ctx, size_t order, binTree * result) {

    ASSERT(ctx);
    ASSERT(result);
    ASSERT(!result->ficPointer->left);

    varTable_t table = {};
    IS_ERR_OK(CreateVarTable(&table));

    TailorContext tailor_ctx = {};
    IS_ERR_OK(TailorContextCtor(ctx, &tailor_ctx, &table));
    
    treeNode_t * curr_parent     = result->ficPointer;
    treeNode_t * curr_expression = CopySubTree(ctx->sourceRoot);

    IS_ERR_OK(AttachFirstValue(curr_parent, &table, ctx));

    curr_parent = curr_parent->left;

    for (size_t i = 0; i < order; i++) {

        tailor_ctx.count = i + 1;

        treeNode_t * newDerivative = TakeDerivative(curr_expression, ctx);
        if (!newDerivative) return ERR_TAILOR;
        
        IS_ERR_OK(OptimizeExpression(newDerivative, ctx));
        tailor_ctx.derivative = newDerivative;

        treeNode_t * member = CreateTailorMember(&tailor_ctx, ctx);
        if (!member) {
            TailorContextDtor(&tailor_ctx);
            DeleteSubTree(curr_expression);
            return ERR_TAILOR_MEMBER;
        }

        IS_ERR_OK(AttachTailorMember(curr_parent, member));

        curr_expression = newDerivative;
    }
    
    IS_ERR_OK(OptimizeExpression(result->ficPointer->left, ctx));
    
    return ERR_OK;
}

static err_t AttachFirstValue(treeNode_t * curr_parent, 
                              const varTable_t * table,
                              const DiffContext * ctx) {

    ASSERT(curr_parent);
    ASSERT(table);
    ASSERT(ctx);

    const treeElem_t add_oper = MakeOperValue(OP_ADD);
    IS_ERR_OK(AttachLeft(curr_parent, CreateNode(NODE_OP, add_oper)));
    constValue_t first_value = 0;
    IS_ERR_OK(ComputeNode(table, ctx->sourceRoot, &first_value));
    treeNode_t * const_node = CreateNode(NODE_CONST, MakeConstValue(first_value));
    if (!const_node) return ERR_TAILOR;

    return AttachLeft(curr_parent->left, const_node);
}

static err_t TailorContextCtor( const DiffContext * diff_ctx,
                         TailorContext * tailor_ctx, 
                         varTable_t * tailor_table ) {

    ASSERT(diff_ctx);
    ASSERT(tailor_ctx);
    ASSERT(tailor_table);
    ASSERT(diff_ctx->table);
    ASSERT(diff_ctx->table->variables);

    varId_t diff_id = diff_ctx->diffId;
    ASSERT(IsIdPossible(diff_id, diff_ctx->table));

    const constValue_t tailor_value = diff_ctx->tangentPoint;
    varId_t var_id = 0;

    IS_ERR_OK(RegisterVariable(tailor_table, diff_ctx->table->variables[diff_id].name,
                                             &var_id));
    IS_ERR_OK(SetVarValue(var_id, tailor_table, tailor_value));

    tailor_ctx->count = 0;
    tailor_ctx->table = tailor_table;
    tailor_ctx->derivative = NULL;

    return ERR_OK;
}

static err_t TailorContextDtor(TailorContext * tailor_ctx) {

    ASSERT(tailor_ctx);

    err_t deleteStat = ERR_OK;
    if (tailor_ctx->derivative)
        deleteStat = DeleteSubTree(tailor_ctx->derivative);

    DestroyVarTable(tailor_ctx->table);
    *tailor_ctx = {};

    return deleteStat;
}

static err_t Factorial(size_t n, constValue_t * result) {

    ASSERT(result);

    if (n <= 1) {
        *result = 1;
        return ERR_OK;
    }

    err_t status = Factorial(n - 1, result);
    IS_ERR_OK(status);
    *result *= n;
    return ERR_OK;
}

static treeNode_t * CreateTailorMember(TailorContext * tailor_ctx,
                                       const DiffContext * ctx) {

    ASSERT(tailor_ctx);
    ASSERT(ctx);

    constValue_t coeff_value = 0;
    if (ComputeNode(tailor_ctx->table, tailor_ctx->derivative, &coeff_value) != ERR_OK)
        return NULL;

    constValue_t factorial = 0;
    if (Factorial(tailor_ctx->count, &factorial) != ERR_OK)
        return NULL;

    treeNode_t * coeff    =  CreateNode(NODE_CONST, MakeConstValue(coeff_value));
    treeNode_t * var_node =  CreateNode(NODE_VAR,   MakeVariableValue(ctx->diffId));
    treeNode_t * deg_value = CreateNode(NODE_CONST, MakeConstValue(tailor_ctx->count));
    treeNode_t * divisor   = CreateNode(NODE_CONST, MakeConstValue(factorial));

    if (!coeff || !var_node || !deg_value || !divisor) {
        free(coeff);
        free(var_node);
        free(deg_value);
        free(divisor);
        return NULL;
    }

    treeNode_t * offset = var_node;
    if (ctx->tangentPoint != 0) {
        treeNode_t * center = CreateNode(NODE_CONST, MakeConstValue(ctx->tangentPoint));
        if (center)
            offset = MakeDifNode(NODE_OP, MakeOperValue(OP_SUB), var_node, center, ctx);
        if (!center || !offset) {
            free(center);
            free(var_node);
            free(coeff);
            free(deg_value);
            free(divisor);
            return NULL;
        }
    }

    treeNode_t * ratio = MakeDifNode(NODE_OP, MakeOperValue(OP_DIV), coeff, divisor, ctx);
    treeNode_t * power = MakeDifNode(NODE_OP, MakeOperValue(OP_DEG), offset, deg_value, ctx);
    return MakeDifNode(NODE_OP, MakeOperValue(OP_MUL), ratio, power, ctx);
}

static err_t AttachTailorMember(treeNode_t * parent, treeNode_t * member) {

    ASSERT(parent);
    ASSERT(member);

    treeNode_t * old_child = parent->right;

    if (!old_child) return AttachRight(parent, member);
    UnlinkSubTree(old_child);

    const treeElem_t add_oper = MakeOperValue(OP_ADD);
    treeNode_t * new_oper     = CreateNode(NODE_OP, add_oper);

    IS_ERR_OK(AttachRight(parent, new_oper));
    IS_ERR_OK(AttachLeft(new_oper, old_child));
    IS_ERR_OK(AttachRight(new_oper, member));

    return ERR_OK;
}
