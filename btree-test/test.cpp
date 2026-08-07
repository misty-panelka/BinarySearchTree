#include "pch.h"

#include <gtest/gtest.h>
#include "BTree.hpp"
#include <string>
#include <algorithm>

TEST(BTreeBasic, InsertFindSize) {
    btree<int, std::string> t;
    EXPECT_TRUE(t.empty());
    t.insert({ 10, "ten" });
    t.insert({ 5, "five" });
    t.insert({ 20, "twenty" });
    EXPECT_EQ(t.size(), 3u);
    auto it = t.find(10);
    ASSERT_NE(it, t.end());
    EXPECT_EQ(it->second, "ten");
    EXPECT_EQ(t[5], std::string("five"));
}

TEST(BTreeAccess, AtAndOperatorBrackets) {
    btree<int, int> t;
    t.insert({ 1, 100 });
    EXPECT_EQ(t.at(1), 100);
    EXPECT_THROW(t.at(2), std::out_of_range);
    t[2] = 200;
    EXPECT_EQ(t.at(2), 200);
}

TEST(BTreeErase, EraseByKeyAndIterator) {
    btree<int, int> t;
    for (int i = 0; i < 7; ++i) t.insert({ i, i * 10 });
    EXPECT_EQ(t.size(), 7u);
    t.erase(3);
    EXPECT_EQ(t.size(), 6u);
    auto it = t.find(4);
    ASSERT_NE(it, t.end());
    t.erase(it);
    EXPECT_EQ(t.find(4), t.end());
}

TEST(BTreeRangeErase, EraseRange) {
    btree<int, int> t;
    for (int i = 0; i < 10; ++i) t.insert({ i, i });
    auto it1 = t.find(3);
    auto it2 = t.find(7);
    t.erase(it1, it2);
    EXPECT_EQ(t.size(), 10u - 4u);
    EXPECT_EQ(t.find(3), t.end());
    EXPECT_EQ(t.find(6), t.end());
    EXPECT_NE(t.find(7), t.end());
}

TEST(BTreeCopySwap, CopyAndSwap) {
    btree<int, std::string> a;
    a.insert({ 1, "a" });
    a.insert({ 2, "b" });
    btree<int, std::string> b = a;
    EXPECT_EQ(a, b);
    b.erase(1);
    EXPECT_NE(a, b);
    a.swap(b);
    EXPECT_NE(a, b);
}

TEST(BTreeIterators, InOrderTraversal) {
    btree<int, int> t;
    t.insert({ 3,3 });
    t.insert({ 1,1 });
    t.insert({ 4,4 });
    t.insert({ 2,2 });
    std::vector<int> keys;
    for (auto it = t.begin(); it != t.end(); ++it) keys.push_back(it->first);
    EXPECT_EQ(keys, (std::vector<int>{1, 2, 3, 4}));
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}