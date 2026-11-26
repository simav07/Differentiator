#include "../include/tree_dump.h"
#include "../include/tree_io.h"

#include <time.h>
#include <direct.h>
#include <process.h>
#include <errno.h>

static const size_t MAX_PATH_LEN = 256;
const size_t MAX_NAME_LEN        = 64;

static char pictureFolder[MAX_PATH_LEN] = "graphs";

static err_t GeneratePictureName(char * pictureName, size_t length, size_t count);
static err_t GetPicturePath     (const char * folder, const char * name, char * path, size_t length);
static err_t GetObjectGraph     (const treeNode_t * node, const char * picturePath, const varTable_t * table);
static void  InsertObjectGraph  (FILE * stream, const char * picturePath);
static err_t WriteTextDump      (FILE * stream, const treeNode_t * node, const varTable_t * table);

struct nodeArray_t {

    const treeNode_t ** data;
    size_t size;
    size_t capacity;
};

static size_t FindNode(const nodeArray_t * nodes, const treeNode_t * node) {

    ASSERT(nodes);

    for (size_t i = 0; i < nodes->size; i++) {
        if (nodes->data[i] == node) return i;
    }

    return nodes->size;
}

static err_t AddDumpNode(nodeArray_t * nodes, const treeNode_t * node) {

    ASSERT(nodes);

    if (node == NULL || FindNode(nodes, node) != nodes->size) return ERR_OK;

    if (nodes->size == nodes->capacity) {

        size_t capacity = 16;
        if (nodes->capacity != 0) {
            if (nodes->capacity > SIZE_MAX / 2) return ERR_MEMORY;
            capacity = nodes->capacity * 2;
        }
        if (capacity > SIZE_MAX / sizeof(*nodes->data)) return ERR_MEMORY;

        const treeNode_t ** data = (const treeNode_t **)realloc(nodes->data,
                                                             capacity * sizeof(*nodes->data));
        if (data == NULL) return ERR_MEMORY;

        nodes->data = data;
        nodes->capacity = capacity;
    }

    nodes->data[nodes->size++] = node;

    return ERR_OK;
}

// The array prevents repeated visits if the child links contain a cycle.
static err_t CollectNodes(const treeNode_t * node, nodeArray_t * nodes) {

    ASSERT(nodes);

    err_t addStat = AddDumpNode(nodes, node);
    IS_ERR_OK(addStat);

    for (size_t i = 0; i < nodes->size; i++) {

        const treeNode_t * left  = nodes->data[i]->left;
        const treeNode_t * right = nodes->data[i]->right;

        addStat = AddDumpNode(nodes, left);
        IS_ERR_OK(addStat);
        addStat = AddDumpNode(nodes, right);
        IS_ERR_OK(addStat);
    }

    return ERR_OK;
}

err_t PrepareHTML(FILE ** stream) {

    ASSERT(stream);
    if (stream == NULL) return ERR_HTML;
    *stream = NULL;

    if (_mkdir("html") != 0 && errno != EEXIST) return ERR_HTML;
    if (_mkdir("graphs") != 0 && errno != EEXIST) return ERR_HTML;

    time_t now = time(NULL);
    struct tm * date = localtime(&now);
    if (date == NULL) return ERR_HTML;

    static size_t reportCount = 0;
    char reportName[MAX_PATH_LEN] = "";
    int printStat = snprintf(reportName, sizeof(reportName),
                             "%04d%02d%02d_%02d%02d%02d_%d_%zu",
                             date->tm_year + 1900, date->tm_mon + 1, date->tm_mday,
                             date->tm_hour, date->tm_min, date->tm_sec,
                             _getpid(), reportCount++);
    if (printStat < 0 || (size_t)printStat >= sizeof(reportName)) return ERR_SNPRINTF;

    err_t pathStat = GetPicturePath("graphs", reportName, pictureFolder, sizeof(pictureFolder));
    IS_ERR_OK(pathStat);
    if (_mkdir(pictureFolder) != 0) return ERR_HTML;

    char htmlPath[MAX_PATH_LEN] = "";
    printStat = snprintf(htmlPath, sizeof(htmlPath), "html/%s.html", reportName);
    if (printStat < 0 || (size_t)printStat >= sizeof(htmlPath)) return ERR_SNPRINTF;

    *stream = fopen(htmlPath, "w");
    if (*stream == NULL) return ERR_FILEOPEN;

    fprintf(*stream, "<pre>\n");

    return ERR_OK;
}

static err_t GeneratePictureName(char * pictureName, size_t length, size_t count) {

    ASSERT(pictureName);

    int printStat = snprintf(pictureName, length, "tree_%zu.png", count);
    if (printStat < 0 || (size_t)printStat >= length) return ERR_SNPRINTF;

    return ERR_OK;
}

static err_t GetPicturePath(const char * folder, const char * name, char * path, size_t length) {

    ASSERT(folder);
    ASSERT(name);
    ASSERT(path);

    int printStat = snprintf(path, length, "%s/%s", folder, name);
    if (printStat < 0 || (size_t)printStat >= length) return ERR_SNPRINTF;

    return ERR_OK;
}

err_t TreeDump(FILE * stream, const treeNode_t * node, const varTable_t * table) {

    ASSERT(stream);
    if (stream == NULL) return ERR_FILEOPEN;

    static size_t nextDump = 0;
    size_t count = nextDump++;
    char pictureName[MAX_PATH_LEN] = "";
    char picturePath[MAX_PATH_LEN] = "";

    err_t nameStat = GeneratePictureName(pictureName, sizeof(pictureName), count);
    IS_ERR_OK(nameStat);
    err_t pathStat = GetPicturePath(pictureFolder, pictureName, picturePath, sizeof(picturePath));
    IS_ERR_OK(pathStat);
    if (_mkdir(pictureFolder) != 0 && errno != EEXIST) return ERR_HTML;

    fprintf(stream, "============================================================\n"
                    "                      TREE DUMP                          %zu\n"
                    "============================================================\n\n", count);

    fprintf(stream, "</pre>\n<details>\n<summary>Node Dump</summary>\n<pre>\n");
    err_t textStat = WriteTextDump(stream, node, table);
    fprintf(stream, "</pre>\n</details>\n<pre>\n");
    IS_ERR_OK(textStat);
    if (ferror(stream)) return ERR_FILEWRITE;

    err_t graphStat = GetObjectGraph(node, picturePath, table);
    if (graphStat != ERR_OK) {
        fprintf(stream, "\nGRAPH ERROR: %d\n\n", graphStat);
        fflush(stream);
        return graphStat;
    }

    InsertObjectGraph(stream, picturePath);
    fprintf(stream, "\n\n");

    if (ferror(stream)) return ERR_FILEWRITE;
    return ERR_OK;
}

static err_t GetObjectGraph(const treeNode_t * node, const char * picturePath, const varTable_t * table) {

    ASSERT(picturePath);

    char scriptPath[MAX_PATH_LEN + 8] = "";
    int printStat = snprintf(scriptPath, sizeof(scriptPath), "%s.dot", picturePath);
    if (printStat < 0 || (size_t)printStat >= sizeof(scriptPath)) return ERR_SNPRINTF;

    FILE * stream = fopen(scriptPath, "w");
    if (stream == NULL) return ERR_FILEOPEN;

    err_t scriptStat = MakeGraphvizScript(stream, node, table);
    int closeStat = fclose(stream);
    IS_ERR_OK(scriptStat);
    if (closeStat != 0) return ERR_FILEWRITE;

    char command[2 * MAX_PATH_LEN + MAX_NAME_LEN] = "";
    printStat = snprintf(command, sizeof(command), "dot -Tpng \"%s\" -o \"%s\"", scriptPath, picturePath);
    if (printStat < 0 || (size_t)printStat >= sizeof(command)) return ERR_SNPRINTF;
    if (system(command) != 0) return ERR_SYSTEM;

    return ERR_OK;
}

static void WriteGraphNode(FILE * stream, const nodeArray_t * nodes, size_t i, const varTable_t * table) {

    ASSERT(stream);
    ASSERT(nodes);

    const treeNode_t * node = nodes->data[i];
    char parentStr[MAX_PATH_LEN] = "NULL";
    char leftStr  [MAX_PATH_LEN] = "NULL";
    char rightStr [MAX_PATH_LEN] = "NULL";

    if (node->parent) snprintf(parentStr, sizeof(parentStr), "%p", (const void *)node->parent);
    if (node->left)   snprintf(leftStr,   sizeof(leftStr),   "%p", (const void *)node->left);
    if (node->right)  snprintf(rightStr,  sizeof(rightStr),  "%p", (const void *)node->right);

    fprintf(stream, "n%zu [shape=\"Mrecord\", width=5, height=1.4, fixedsize=true, "
                    "style=\"filled\", fillcolor=\"#10bdd4b3\", "
                    "label=\"{ { <top> node = %p", i, (const void *)node);

    if (node->isFictitious)                                 fprintf(stream, " SYS");
    else if (node->parent && node->parent->isFictitious)    fprintf(stream, " ROOT");
    else if (node->parent == NULL)                          fprintf(stream, " DETACHED");

    fprintf(stream, " } | { ");
    PrintNodeValue(stream, node, table);
    fprintf(stream, " } |  { <parent> parent = %s } "
                    " | { <left> left = %s "
                    " | <right> right = %s } }\"];\n",
                    parentStr, leftStr, rightStr);

    if (node->isFictitious)        fprintf(stream, "n%zu [fillcolor=\"#7EA46D\"];\n", i);
    else if (node->parent == NULL) fprintf(stream, "n%zu [fillcolor=\"#D3D3D3\"];\n", i);
}

static void WriteGraphLinks(FILE * stream, const nodeArray_t * nodes, size_t i) {

    ASSERT(stream);
    ASSERT(nodes);

    const treeNode_t * node = nodes->data[i];
    const treeNode_t * children[] = {node->left, node->right};
    const char * ports[] = {"left", "right"};

    for (size_t side = 0; side < 2; side++) {

        if (children[side] == NULL) {
            fprintf(stream, "null%zu_%zu [shape=point,width=0.01,style=invis,label=\"\"];\n"
                            "n%zu:%s:s -> null%zu_%zu [style=invis];\n",
                            i, side, i, ports[side], i, side);
        } else {
            size_t child = FindNode(nodes, children[side]);
            bool paired = children[side]->parent == node && child > i &&
                          node->left != node->right;
            fprintf(stream, "n%zu -> n%zu [color=\"%s\",dir=%s,constraint=%s];\n",
                            i, child, paired ? "#000000" : "#FF0000",
                            paired ? "both" : "forward",
                            paired ? "true" : "false");
        }
    }

    // Keep the two child positions on the same level and in L/R order.
    if (node->left != node && node->right != node &&
        (node->left  == NULL || FindNode(nodes, node->left) > i) &&
        (node->right == NULL || FindNode(nodes, node->right) > i) &&
        (node->left  == NULL || node->left != node->right)) {

        char left [MAX_NAME_LEN] = "";
        char right[MAX_NAME_LEN] = "";

        if (node->left)  snprintf(left, sizeof(left), "n%zu", FindNode(nodes, node->left));
        else             snprintf(left, sizeof(left), "null%zu_0", i);
        if (node->right) snprintf(right, sizeof(right), "n%zu", FindNode(nodes, node->right));
        else             snprintf(right, sizeof(right), "null%zu_1", i);
        fprintf(stream, "{rank=same; %s; %s;}\n%s -> %s [style=invis,weight=20];\n",
                        left, right, left, right);
    }

    if (node->parent != NULL) {
        size_t parent = FindNode(nodes, node->parent);
        bool paired = parent < i &&
                      ((nodes->data[parent]->left == node) != (nodes->data[parent]->right == node));

        if (paired) return;

        if (parent < nodes->size) {
            fprintf(stream, "n%zu:parent:w -> n%zu:top:w [constraint=false,color=\"#FF0000\"];\n",
                            i, parent);
        } else {
            fprintf(stream, "external%zu [shape=box,label=\"parent outside dump\\n%p\",color=\"#FF0000\"];\n"
                            "n%zu:parent:w -> external%zu [constraint=false,color=\"#FF0000\"];\n",
                            i, (const void *)node->parent, i, i);
        }
    }
}

err_t MakeGraphvizScript(FILE * stream, const treeNode_t * node, const varTable_t * table) {

    ASSERT(stream);
    if (stream == NULL) return ERR_FILEOPEN;

    nodeArray_t nodes = {};
    err_t collectStat = CollectNodes(node, &nodes);
    if (collectStat != ERR_OK) {
        free(nodes.data);
        return collectStat;
    }

    fprintf(stream, "digraph Tree {\nrankdir=TB;\nordering=out;\n"
                    "nodesep=0.5;\nranksep=0.5;\nsplines=ortho;\ndpi=96;\n"
                    "bgcolor=\"#FFFFFF\";\n"
                    "edge [color=\"#000000\", penwidth=2.0];\n"
                    "node [color=\"#000000\", fontcolor=\"#000000\", penwidth=2.0, shape=plain, "
                    "fontname=\"Helvetica-Bold\", style=filled, fillcolor=\"#EEF4FF\"];\n");

    if (nodes.size == 0) fprintf(stream, "empty [shape=box,label=\"Empty tree\"];\n");

    for (size_t i = 0; i < nodes.size; i++) WriteGraphNode(stream, &nodes, i, table);
    for (size_t i = 0; i < nodes.size; i++) WriteGraphLinks(stream, &nodes, i);

    fprintf(stream, "}\n");
    free(nodes.data);

    return ERR_OK;
}

static void InsertObjectGraph(FILE * stream, const char * picturePath) {

    ASSERT(stream);
    ASSERT(picturePath);

    fprintf(stream, "<a href=\"../%s\"><img src=\"../%s\" "
                    "style=\"display:block;max-width:100%%;max-height:75vh;width:auto;height:auto;\"></a>\n",
                    picturePath, picturePath);
}

static err_t WriteTextDump(FILE * stream, const treeNode_t * node, const varTable_t * table) {

    ASSERT(stream);

    nodeArray_t nodes = {};
    err_t collectStat = CollectNodes(node, &nodes);
    if (collectStat != ERR_OK) {
        free(nodes.data);
        return collectStat;
    }

    if (nodes.size == 0) fprintf(stream, "Empty tree\n");
    for (size_t i = 0; i < nodes.size; i++) NodeDump(stream, nodes.data[i], table);

    free(nodes.data);

    return ERR_OK;
}
