#include "btree.h"

#include <stdlib.h>  
#include <string.h>  

typedef struct BTreeNode {
    BTreeItem item;
    struct BTreeNode* left;
    struct BTreeNode* right;
    struct BTreeNode* parent;
} BTreeNode;

typedef struct BTree {
    BTreeNode* root;
    size_t count;
    size_t keySize;
    size_t valueSize;
    int (*compare)(const void*, const void*);
} BTree;

static BTreeNode*  create_node(const void* key, size_t keySize, size_t valueSize) {
    BTreeNode* node = (BTreeNode*) malloc(sizeof(BTreeNode));
    if (!node) {
        return NULL;
    }
    node->item.key = malloc(keySize);
    if (!node->item.key) {
        free(node);
        return NULL;
    }
    node->item.value = malloc(valueSize);
    if(!node->item.value){
        free((void *)node->item.key);
        free(node);
        return NULL;
    }
    memcpy((void *)node->item.key, key, keySize);
    memset(node->item.value, 0, valueSize);
    node->left = node->right = NULL;
    node->parent = NULL;
    return node;
}

static void destroy_node(BTreeNode* node, void(*destroy)(void *)) {
    if(!node) {
        return;
    }
    destroy_node(node->left, destroy);
    destroy_node(node->right, destroy);
    if (destroy) {
        destroy(&(node->item));
    }
    free((void*)node->item.key);
    free(node->item.value);
    free(node);
}


void* btree_create(size_t keySize, size_t valueSize, int(*compare)(const void*, const void*)) {
    if (keySize == 0 || valueSize == 0 || compare == NULL){
        return NULL; 
    }
    BTree* tree = (BTree*)malloc(sizeof(BTree));
    if(!tree) {
        return NULL;
    }
    tree->root = NULL;
    tree->count = 0;
    tree->keySize = keySize;
    tree->valueSize = valueSize;
    tree->compare = compare;
    return tree;
}

void btree_destroy(void* btree, void(*destroy)(void*)) {
    if(!btree) {
        return;
    }
    BTree* tree = (BTree*) btree;
    destroy_node(tree->root, destroy);
    free(tree);
    
}

void* btree_init (
    void* btree,
    size_t keySize,
    size_t valueSize,
    int(*compare)(const void*, const void*),
    void(*destroy)(void*))
{
    if (!btree || keySize == 0 || valueSize == 0 || compare == NULL) {
        return NULL;
    }
    BTree* tree = (BTree*) btree;
    btree_clear(tree, destroy);
    tree->keySize = keySize;
    tree->valueSize = valueSize;
    tree->compare = compare;
    return tree;
}

void btree_clear(void* btree, void(*destroy)(void*)) {
    if(!btree) {
        return;
    }
    BTree* tree = (BTree*) btree;
    destroy_node(tree->root, destroy);
    tree->root = NULL;
    tree->count = 0;
    
}

static BTreeNode* find_node(BTree* tree, const void* key, BTreeNode** parent) {
    BTreeNode* current = tree->root;
    if (parent) {
        *parent = NULL;
    }
    while (current) {
        int cmp = tree->compare(key, current->item.key);
        if (cmp == 0) {
            return current;
        }
        if (parent) {
            *parent = current;
        }
        current = (cmp < 0) ? current->left : current->right;
    }
    return NULL;
}

void* btree_insert(void* btree, const void* key, bool* createFlag) {
    if (!btree || !createFlag || key == NULL)
        return NULL;
    BTree* tree = (BTree*)btree;
    BTreeNode* parent = NULL;
    BTreeNode* node = find_node(tree, key, &parent);
    if (node) {
        *createFlag = false;
        return node->item.value;
    }
    BTreeNode* new_node = create_node(key, tree->keySize, tree->valueSize);
    if (!new_node)
        return NULL;
    new_node->parent = parent;
    if (parent == NULL) {
        tree->root = new_node;
    } else if (tree->compare(key, parent->item.key) < 0) {
        parent->left = new_node;
    } else {
        parent->right = new_node;
    }
    tree->count++;
    *createFlag = true;
    return new_node->item.value;
}

void* btree_item(const void* btree, const void* key) {
    if (!btree || key == NULL){ 
    return NULL;
    }
    BTree* tree = (BTree*) btree;
    BTreeNode* node = find_node(tree, key, NULL);
    return node ? node->item.value : NULL;
}

static BTreeNode* tree_minimum(BTreeNode* node) {
    while (node && node->left) {
        node = node->left;
    }
    return node;
}

static void replace_subtree(BTree* tree, BTreeNode* nodeToReplace, BTreeNode* replacement) { 
    if (nodeToReplace->parent == NULL) {
        tree->root = replacement;
    } else if (nodeToReplace == nodeToReplace->parent->left) {
        nodeToReplace->parent->left = replacement;
    } else {
        nodeToReplace->parent->right = replacement;
    }
    if (replacement != NULL) {
        replacement->parent = nodeToReplace->parent;
    }
}

static void delete_node(BTree* tree, BTreeNode* nodeToDelete, void (*destroy)(void *)) {
    if (!tree || !nodeToDelete) {
        return;
    }
    BTreeNode* replacement = NULL;
    if (nodeToDelete->left == NULL || nodeToDelete->right == NULL) {
        replacement = (nodeToDelete->left) ? nodeToDelete->left : nodeToDelete->right;
    } else {
        BTreeNode* successor = tree_minimum(nodeToDelete->right);
        if (successor->parent != nodeToDelete) {
            replace_subtree(tree, successor, successor->right);
            successor->right = nodeToDelete->right;
            if (successor->right) {
                successor->right->parent = successor;
            }
        }
        replacement = successor;
        replacement->left = nodeToDelete->left;
        if (replacement->left) {
            replacement->left->parent = replacement;
        }
    }
    replace_subtree(tree, nodeToDelete, replacement);

    if (destroy) {
        destroy(&(nodeToDelete->item));
    }
    free((void*)nodeToDelete->item.key);
    free(nodeToDelete->item.value);
    free(nodeToDelete);
    tree->count--;
}

void btree_remove(void* btree, const void* key, void(*destroy)( void* )) {
    if (!btree || key == NULL) {
        return;
    }
    BTree* tree = (BTree*) btree;
    BTreeNode* node = find_node(tree, key, NULL);
    if (node) {
        delete_node(tree, node, destroy);
    }
}

size_t btree_count(const void* btree) {
    if (!btree) {
        return INVALID;
    }
    BTree * tree = (BTree*) btree;
    return tree->count;
}

// direction < 0 – ищем самый левый (первый),
// direction > 0 – ищем самый правый (последний).
static size_t btree_edge_node(const BTree* tree, int direction) {
    if (!tree || !tree->root) {
        return INVALID;
    }
    BTreeNode* node = tree->root;
    if (direction < 0) {
        while (node->left) {
            node = node->left;
        }
    } else {
        while (node->right) {
            node = node->right;
        }
    }
    return (size_t) node;
}

size_t btree_first(const void* btree) {
    if (!btree) {
        return INVALID;
    }
    BTree* tree = (BTree*) btree;
    return btree_edge_node(tree, -1);
}

size_t btree_last(const void* btree) {
    if (!btree) {
        return INVALID;
    }
    BTree* tree = (BTree*) btree;
    return btree_edge_node(tree, 1);
}

// direction > 0 – следующий элемент,
// direction < 0 – предыдущий элемент.
static size_t btree_neighbor(BTreeNode* node, int direction) {// переписать direction на флаг, исправить повторение кода, возможно передавать left и right
    if (!node) {
        return INVALID;
    }
    if (direction > 0) {
        if (node->right) {
            BTreeNode* curr = node->right;
            while (curr->left) {
                curr = curr->left;
            }
            return (size_t) curr;
        }
        BTreeNode* parent = node->parent;
        BTreeNode* curr = node;
        while (parent && curr == parent->right) {
            curr = parent;
            parent = parent->parent;
        }
        return parent ? (size_t) parent : INVALID;
    } else {
        if (node->left) {
            BTreeNode* curr = node->left;
            while (curr->right) {
                curr = curr->right;
            }
            return (size_t) curr;
        }
        BTreeNode* parent = node->parent;
        BTreeNode* curr = node;
        while (parent && curr == parent->left) {
            curr = parent;
            parent = parent->parent;
        }
        return parent ? (size_t) parent : INVALID;
    }
}

size_t btree_next(const void* btree, size_t item_id) {
    if (!btree || item_id == INVALID) {
        return INVALID;
    }
    BTreeNode* node = (BTreeNode*) item_id;
    return btree_neighbor(node, 1);
}

size_t btree_prev(const void* btree, size_t item_id) {
    if (!btree || item_id == INVALID) {
        return INVALID;
    }
    BTreeNode* node = (BTreeNode*) item_id;
    return btree_neighbor(node, -1);
}

size_t btree_stop(const void* btree) {
    (void)btree; 
    return INVALID;
}

void* btree_current(const void* btree, size_t item_id) {
    if (!btree || item_id == INVALID) {
        return NULL;
    }
    BTreeNode* node = (BTreeNode*) item_id;
    return &(node->item);
}

void btree_erase(void* btree, size_t item_id, void(*destroy)( void * )) {
    if (!btree || item_id == INVALID) {
        return;
    }
    BTree* tree = (BTree*) btree;
    BTreeNode* node = (BTreeNode*) item_id;
    delete_node(tree, node, destroy);
}