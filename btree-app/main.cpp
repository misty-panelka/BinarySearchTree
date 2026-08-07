#include <iostream>
#include "BTree.hpp"
#include <string>

int main() {
    btree<int, std::string> tree;
    tree.insert({ 3, "three" });
    tree.insert({ 1, "one" });
    tree.insert({ 4, "four" });
    tree.insert({ 2, "two" });
    for (auto it = tree.begin(); it != tree.end(); ++it) {
        std::cout << it->first << ":" << it->second << " ";
    }
    std::cout << "\n";
    std::cout << "size " << tree.size() << "\n";
    tree.erase(3);
    if (tree.find(3) == tree.end()) std::cout << "3 erased\n";
    tree[5] = "five";
    std::cout << "at 5 = " << tree.at(5) << "\n";
    return 0;
}
