#ifndef TREE_H
#define TREE_H

typedef struct {
    unsigned int mode;
    char *basename;
    unsigned char rawhash[20];
}TreeEntry;
const char *build_tree(const char *path);
#endif