#include "../include/tree.h"
#include "../include/operations.h"
#include "../include/tree_io.h"

err_t NodeVerify(const treeNode_t * node) {

    ASSERT(node);

    treeNode_t * left   = node->left;
    treeNode_t * right  = node->right;

    if (node->type != NODE_CONST && node->type != NODE_VAR &&
        node->type != NODE_OP && node->type != NODE_NONE) return ERR_SET_DATA;
    if (node->type == NODE_OP && !GetOperationInfo(node->value.opVal)) return ERR_OP;
    // TODO: REFACT
    // if (node->type == NODE_VAR && !GetVarName(node->value.varVal)) return ERR_VALUE;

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
    IS_ERR_OK(verifyStat);

    if (node->type == NODE_OP) {
        const Operation * oper = GetOperationInfo(node->value.opVal);
        if (oper->nArgs != (node->left != NULL) + (node->right != NULL)) return ERR_CHILDS;
        if (oper->nArgs == 1 && node->left == NULL) return ERR_CHILDS;
    } else if (node->left || node->right) return ERR_CHILDS;

    err_t leftStat = VerifySubTree(node->left);
    IS_ERR_OK(leftStat);
    return VerifySubTree(node->right);
}

err_t TreeVerify(const binTree * tree) {

    if (!tree || !tree->ficPointer || !tree->ficPointer->isFictitious) return ERR_FICT;
    if (tree->ficPointer->right) return ERR_FICT;
    if (!IsPoison(tree->ficPointer->type)) return ERR_SET_DATA;

    err_t verifyStat = NodeVerify(tree->ficPointer);
    IS_ERR_OK(verifyStat);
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
    IS_ERR_OK(attachStat);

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
    IS_ERR_OK(attachStat);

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
        IS_ERR_OK(unlinkStat);
        err_t delStat    = DeleteSubTree(left);
        IS_ERR_OK(delStat);
    }

    if (right) {
        err_t unlinkStat = UnlinkSubTree(right);
        IS_ERR_OK(unlinkStat);
        err_t delStat    = DeleteSubTree(right);
        IS_ERR_OK(delStat);
    }
    free(node);

    return ERR_OK;
}

err_t UnlinkSubTree(treeNode_t * node) {

    ASSERT(node);
    if (node->parent == NULL) return ERR_UNLINK;
    err_t verifyStat = NodeVerify(node);
    IS_ERR_OK(verifyStat);
    
    if (node->parent->left  == node) node->parent->left  = NULL;
    if (node->parent->right == node) node->parent->right = NULL;
    
    node->parent = NULL;

    return ERR_OK;
}

size_t CountLeaves(const treeNode_t * node) {

    if (!node) return 0;
    if (!node->left && !node->right) return node->isFictitious ? 0 : 1;

    return CountLeaves(node->left) + CountLeaves(node->right);
}

void NodeDump(FILE * stream, const treeNode_t * node, const varTable_t * table) {

    ASSERT(stream);
    ASSERT(node);
    // Verify

    fprintf(stream, "\n\t < NODE DUMP >\n");
    fprintf(stream, "Node ptr: %p\n", (const void *)node);
    fprintf(stream, "Value:    ");
    PrintNodeValue(stream, node, table);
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

treeNode_t * CreateTypeNode( NODE_TYPES type,
                             treeElem_t value,
                             treeNode_t * left,
                             treeNode_t * right) {

    ASSERT(left);

    treeNode_t * result = CreateNode(type, value);
    if (!result) return NULL;

    if (AttachLeft(result, left) != ERR_OK) return NULL;
    
    if (right) {
        if (AttachRight(result, right) != ERR_OK)
            return NULL;
    }

    return result;
}

treeElem_t MakeConstValue(constValue_t value) {
    
    treeElem_t newValue = {};
    newValue.constVal = value;
    return newValue;
}

treeElem_t MakeVariableValue(varId_t value) {

    treeElem_t newValue = {};
    newValue.varVal = value;
    return newValue;
}

treeElem_t MakeOperValue(operValue_t value) {

    treeElem_t newValue = {};
    newValue.opVal = value;
    return newValue;
}

treeNode_t * CopySubTree(const treeNode_t * node) {

    ASSERT(node);

    if (NodeVerify(node) != ERR_OK) {
        PRINT_DEBUG("Current node %p doesn't verified\n", node);
        return NULL;
    }

    treeNode_t * newRoot = CreateNode(node->type, node->value);
    if (!newRoot) return NULL;

    if (node->left)  {
        treeNode_t * newLeft = CopySubTree(node->left);
        if (!newLeft) {
            free(newRoot);
            return NULL;
        }
        if (AttachLeft(newRoot, newLeft) != ERR_OK) return NULL;
    }

    if (node->right) {
        treeNode_t * newRight = CopySubTree(node->right);
        if (!newRight) {
            free(newRoot);
            return NULL;
        }
        if (AttachRight(newRoot, newRight) != ERR_OK) return NULL;
    }

    return newRoot;
}

bool IsRoot(const treeNode_t * node) {

    ASSERT(node);
    return (node->parent != NULL && node->parent->isFictitious);
}

bool IsPoison(enum NODE_TYPES type) {

    return type == TREE_POISON;
}
