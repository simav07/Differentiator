#include "include/diff.h"

// ---------------------------------------------------------------
//  DLS
// ---------------------------------------------------------------
#define DIF_CONST(val) (MakeDifNode(CONST, val, NULL, NULL))

#define DIF_DL (TakeDerivative(node->left))
#define DIF_DR (TakeDerivative(node->right))

/*

// TODO: union value
static struct difNode_t * MakeDifNode(enum TYPES type, 
                                      double value, 
                                      difNode_t * left, 
                                      difNode_t * right) {

    difNode_t * newNode = (difNode_t *)calloc(1, sizeof(difNode_t));
    if (!newNode) return NULL;

    newNode->type   = type;
    newNode->value  = value;
    newNode->left   = left;
    newNode->right  = right;
    newNode->parent = NULL;

    if (left)  left->parent  = newNode;
    if (right) right->parent = newNode;

    return newNode;
}

static struct difNode_t * TakeDerivative(const difNode_t * node) {

    ASSERT(node);

    switch (node->type) {
    
        case (CONST): return DIF_CONST(0);
        case (VAR):   return DIF_CONST(1);

        case (OP):
            switch (int(node->value)) {
            
                case (ADD): 
            
            }

        default: break;

    }

}

*/

err_t ArgvParser(int argc, char * argv[], const char ** readFrom, const char ** writeTo) {

    ASSERT(argv);
    ASSERT(*argv);
    ASSERT(readFrom);
    ASSERT(writeTo);

    struct option longOptions[] = {
        {"database", required_argument, 0, 'd'},
        {"output",   required_argument, 0, 'o'},
        {0, 0, 0, 0}
    };

    int flag = 0;
    int optIndex = 0;

    while ((flag = getopt_long(argc, (char **)argv, "d:o:", longOptions, &optIndex)) != -1) {
        switch (flag) {
            case ('d'): *readFrom = optarg; break;
            case ('o'): *writeTo  = optarg; break;
            default: return ERR_INPUT;
        }
    }

    if (!*writeTo) *writeTo = *readFrom;
    if (optind != argc || !*readFrom || !**readFrom || !**writeTo) return ERR_INPUT;

    return ERR_OK;
}