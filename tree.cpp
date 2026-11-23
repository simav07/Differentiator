#include "include/tree.h"
#include "include/operations.h"
#include "include/variables.h"

err_t NodeVerify(const treeNode_t * node) {

    ASSERT(node);

    treeNode_t * left   = node->left;
    treeNode_t * right  = node->right;

    if (node->type != NODE_CONST && node->type != NODE_VAR &&
        node->type != NODE_OP && node->type != NODE_NONE) return ERR_SET_DATA;
    if (node->type == NODE_OP && !GetOperationInfo(node->value.opVal)) return ERR_OP;
    if (node->type == NODE_VAR && !GetVarName(node->value.varVal)) return ERR_VALUE;

    if (left == right && left != NULL)      return ERR_CHILDS;
    if (node->isFictitious && 
        (left != NULL && right != NULL))    return ERR_FICT;
    if (node->isFictitious &&
        node->parent != NULL)               return ERR_FICT;
    if (node->parent != NULL && 
        !(node->parent->left == node ||
          node->parent->right == node))     return ERR_DISRUPT;
    if (left  && left->parent  != node)     return ERR_DISRUPT;
    if (right && right->parent != node)     return ERR_DISRUPT;

    return ERR_OK;
}

static err_t VerifySubTree(const treeNode_t * node) {

    if (!node) return ERR_OK;
    if (node->isFictitious) return ERR_FICT;
    if (IsPoison(node->type)) return ERR_SET_DATA;
    if (node->left == node || node->right == node || node->parent == node) return ERR_LOOP;

    // Check parent links before descending: a cycle or shared child breaks them.
    err_t verifyStat = NodeVerify(node);
    IS_STAT_OK(verifyStat);

    if (node->type == NODE_OP) {
        const OperationInfo * oper = GetOperationInfo(node->value.opVal);
        if (oper->nArgs != (node->left != NULL) + (node->right != NULL)) return ERR_CHILDS;
        if (oper->nArgs == 1 && node->left == NULL) return ERR_CHILDS;
    } else if (node->left || node->right) return ERR_CHILDS;

    err_t leftStat = VerifySubTree(node->left);
    IS_STAT_OK(leftStat);
    return VerifySubTree(node->right);
}

err_t TreeVerify(const binTree * tree) {

    if (!tree || !tree->ficPointer || !tree->ficPointer->isFictitious) return ERR_FICT;
    if (tree->ficPointer->right) return ERR_FICT;
    if (!IsPoison(tree->ficPointer->type)) return ERR_SET_DATA;

    err_t verifyStat = NodeVerify(tree->ficPointer);
    IS_STAT_OK(verifyStat);
    return VerifySubTree(tree->ficPointer->left);
}

err_t TreeCtor(binTree * tree) {

    ASSERT(tree);

    treeElem_t value = {};
    treeNode_t * newNullPtr = CreateNode(TREE_POISON, value);
    if (!newNullPtr) return ERR_FICT;

    newNullPtr->isFictitious = true;

    tree->ficPointer = newNullPtr;

    return ERR_OK;
}

void TreeDtor(binTree * tree) {

    ASSERT(tree);

    if (!tree->ficPointer) return;

    treeNode_t * root = tree->ficPointer->left;

    if (root) {
        UnlinkSubTree(root);
        DeleteSubTree(root);
    }

    free(tree->ficPointer);
    tree->ficPointer = NULL;
}

struct treeNode_t * CreateNode(enum NODE_TYPES type, treeElem_t val) {

    treeNode_t * newNode = (treeNode_t *)calloc(1, sizeof(treeNode_t));
    if (newNode == NULL) return NULL;

    newNode->left   = NULL;
    newNode->right  = NULL;
    newNode->parent = NULL;

    err_t setStat = SetNodeValue(newNode, type, val);
    if (setStat != ERR_OK) {
        free(newNode);
        return NULL;
    }

    newNode->isFictitious = false;
    
    return newNode;
}

// error_e
// struct_s
// typedef_t

err_t SetNodeValue(treeNode_t * node, enum NODE_TYPES type, treeElem_t val) {

    ASSERT(node);

    node->type  = type;
    node->value = val;
    
    return NodeVerify(node);
}

err_t GetNodeValue(treeNode_t * node, enum NODE_TYPES * type, treeElem_t * val) {

    ASSERT(node);
    ASSERT(val);
    ASSERT(type);

    *type = node->type;
    *val = node->value;

    return NodeVerify(node);
}

err_t AttachLeft(treeNode_t * parent, treeNode_t * child) {

    ASSERT(parent);
    ASSERT(child);
    
    if (parent->left != NULL)  return ERR_OCCUPIED_PARENT;
    err_t attachStat = CheckAttachPossibility(parent, child);
    IS_STAT_OK(attachStat);

    parent->left  = child;
    child->parent = parent;

    return NodeVerify(child);
}

err_t AttachRight(treeNode_t * parent, treeNode_t * child) {

    ASSERT(parent);
    ASSERT(child);
    if (parent->isFictitious) return ERR_FICT;

    if (parent->right != NULL)  return ERR_OCCUPIED_PARENT;
    err_t attachStat = CheckAttachPossibility(parent, child);
    IS_STAT_OK(attachStat);

    parent->right  = child;
    child->parent = parent;

    return NodeVerify(child);
}

err_t CheckAttachPossibility(const treeNode_t * parent, const treeNode_t * child) {

    ASSERT(parent);
    ASSERT(child);

    if (child->parent != NULL)  return ERR_OCCUPIED_CHILD;

    const treeNode_t * cursor = parent;

    while (cursor != NULL) {
        if (cursor == child) return ERR_LOOP;
        cursor = cursor->parent;
    }

    return ERR_OK;
}

err_t DeleteSubTree(treeNode_t * node) {

    ASSERT(node);

    // deleting is impossible if it is attached node
    if (node->parent != NULL) return ERR_DELETE;
    if (node->isFictitious)   return ERR_FICT;

    treeNode_t * left  = node->left;
    treeNode_t * right = node->right;

    if (left) {
        err_t unlinkStat = UnlinkSubTree(left);
        IS_STAT_OK(unlinkStat);
        err_t delStat    = DeleteSubTree(left);
        IS_STAT_OK(delStat);
    }

    if (right) {
        err_t unlinkStat = UnlinkSubTree(right);
        IS_STAT_OK(unlinkStat);
        err_t delStat    = DeleteSubTree(right);
        IS_STAT_OK(delStat);
    }
    free(node);

    return ERR_OK;
}

err_t UnlinkSubTree(treeNode_t * node) {

    ASSERT(node);
    if (node->parent == NULL) return ERR_UNLINK;
    err_t verifyStat = NodeVerify(node);
    IS_STAT_OK(verifyStat);
    
    if (node->parent->left  == node) node->parent->left  = NULL;
    if (node->parent->right == node) node->parent->right = NULL;
    
    node->parent = NULL;

    return ERR_OK;
}

void NodeDump(FILE * stream, const treeNode_t * node) {

    ASSERT(stream);
    ASSERT(node);
    // Verify

    fprintf(stream, "\n\t < NODE DUMP >\n");
    fprintf(stream, "Node ptr: %p\n", (const void *)node);
    fprintf(stream, "Value:    ");
    PrintNodeValue(stream, node);
    fprintf(stream, " ");
    
    if (node->isFictitious) 
        fprintf(stream, "[FICTITIOUS]");
    fprintf(stream, "\n");
    
    fprintf(stream, "Parent:   ");
    if (node->parent == NULL) fprintf(stream, "%s\n", "NULL");
    else                      fprintf(stream, "%p\n", (const void *)node->parent);

    fprintf(stream, "Left:     ");
    if (node->left == NULL)   fprintf(stream, "%s\n", "NULL");
    else                      fprintf(stream, "%p\n", (const void *)node->left);

    fprintf(stream, "Right:    ");
    if (node->right == NULL)  fprintf(stream, "%s\n", "NULL");
    else                      fprintf(stream, "%p\n", (const void *)node->right);

}

bool IsRoot(const treeNode_t * node) {

    ASSERT(node);
    return (node->parent != NULL && node->parent->isFictitious);
}

void PrintNodeValue(FILE * stream, const treeNode_t * node) {

    ASSERT(stream);
    ASSERT(node);

    switch (node->type) {

        case (NODE_CONST): fprintf(stream, "%lg",    node->value.constVal);  break;
        case (NODE_VAR): {
            const char * name = GetVarName(node->value.varVal);
            fprintf(stream, "%s", name ? name : "INVALID_VAR");
            break;
        }
        case (NODE_OP): {
            const OperationInfo * oper = GetOperationInfo(node->value.opVal);
            fprintf(stream, "%s", oper ? oper->symbol : "INVALID_OP");
            break;
        }

        case (NODE_NONE): fprintf(stream, "NONE"); break;
        default:          fprintf(stream, "INVALID_TYPE"); break;
    }
}

bool IsPoison(enum NODE_TYPES type) {

    return type == TREE_POISON;
}
