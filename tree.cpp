#include "include/tree.h"

err_t NodeVerify(const treeNode_t * node) {

    ASSERT(node);

    treeNode_t * parent = node->parent;
    treeNode_t * left   = node->left;
    treeNode_t * right  = node->right;
    treeElem_t   value  = node->value;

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
    if (!node->value) return ERR_SET_DATA;
    if (node->left == node || node->right == node || node->parent == node) return ERR_LOOP;

    // Check parent links before descending: a cycle or shared child breaks them.
    err_t verifyStat = NodeVerify(node);
    IS_STAT_OK(verifyStat);

    err_t leftStat = VerifySubTree(node->left);
    IS_STAT_OK(leftStat);
    return VerifySubTree(node->right);
}

err_t TreeVerify(const binTree * tree) {

    if (!tree || !tree->ficPointer || !tree->ficPointer->isFictitious) return ERR_FICT;
    if (tree->ficPointer->right) return ERR_FICT;
    if (!tree->ficPointer->value) return ERR_SET_DATA;

    err_t verifyStat = NodeVerify(tree->ficPointer);
    IS_STAT_OK(verifyStat);
    return VerifySubTree(tree->ficPointer->left);
}

err_t TreeCtor(binTree * tree) {

    ASSERT(tree);

    treeNode_t * newNullPtr = MakeNode(TREE_POISON);
    if (!newNullPtr) return ERR_FICT;

    newNullPtr->isFictitious = true;

    tree->ficPointer = newNullPtr;

    return ERR_OK;
}

void TreeDtor(binTree * tree) {

    ASSERT(tree);

    treeNode_t * root = tree->ficPointer->left;

    if (root) {
        UnlinkSubTree(root);
        DeleteSubTree(root);
    }

    free(tree->ficPointer);
}

struct treeNode_t * MakeNode(treeElem_t val) {

    treeNode_t * newNode = (treeNode_t *)calloc(1, sizeof(treeNode_t));
    if (newNode == NULL) return NULL;

    newNode->left   = NULL;
    newNode->right  = NULL;
    newNode->parent = NULL;

    err_t setStat = SetNodeValue(newNode, val);
    if (setStat != ERR_OK) return NULL;

    newNode->isFictitious = false;
    
    return newNode;
}

err_t SetNodeValue(treeNode_t * node, treeElem_t val) {

    ASSERT(node);
    
    treeElem_t newData = strdup(val);
    if (newData == NULL) return ERR_SET_DATA;
    
    node->value = newData;
    
    return NodeVerify(node);
}

err_t GetNodeValue(treeNode_t * node, treeElem_t * val) {

    ASSERT(node);
    ASSERT(val);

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
    free(node->value);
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
    fprintf(stream, "Node ptr: %p\n", node);
    fprintf(stream, "Value:    " TREE_ELEM_T " ", node->value);
    
    if (node->isFictitious) 
        fprintf(stream, "[FICTITIOUS]");
    fprintf(stream, "\n");
    
    fprintf(stream, "Parent:   ");
    if (node->parent == NULL) fprintf(stream, "%s\n", "NULL");
    else                      fprintf(stream, "%p\n", node->parent);

    fprintf(stream, "Left:     ");
    if (node->left == NULL)   fprintf(stream, "%s\n", "NULL");
    else                      fprintf(stream, "%p\n", node->left);

    fprintf(stream, "Right:    ");
    if (node->right == NULL)  fprintf(stream, "%s\n", "NULL");
    else                      fprintf(stream, "%p\n", node->right);

}

bool IsRoot(const treeNode_t * node) {

    ASSERT(node);
    return (node->parent != NULL && node->parent->isFictitious);
}

bool IsPoison(treeElem_t value) {

    if (strcmp(value, TREE_POISON) == 0) return true;

    return false;
}
