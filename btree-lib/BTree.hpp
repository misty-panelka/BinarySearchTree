#ifndef BTREE_HPP
#define BTREE_HPP

#include <utility>
#include <functional>
#include <memory>
#include <stdexcept>
#include <cstddef>
#include <iterator>

template <typename Key,
    typename Value,
    typename Compare = std::less<Key>,
    typename Alloc = std::allocator<std::pair<const Key, Value>>>
class btree {
public:
    using key_type = Key;
    using mapped_type = Value;
    using value_type = std::pair<const Key, Value>;
    using key_compare = Compare;
    using allocator_type = Alloc;
    using size_type = std::size_t;

private:
    struct Node {
        value_type value;
        Node* left = nullptr;
        Node* right = nullptr;
        Node* parent = nullptr;
        Node(const value_type& v) : value(v) {}
        Node(value_type&& v) : value(std::move(v)) {}
    };

    Node* root = nullptr;
    size_type tree_size = 0;
    key_compare comp;
    using NodeAlloc = typename std::allocator_traits<Alloc>::template rebind_alloc<Node>;
    NodeAlloc node_alloc;

    static Node* minimum(Node* n) {
        if (!n) return nullptr;
        while (n->left) n = n->left;
        return n;
    }

    static Node* maximum(Node* n) {
        if (!n) return nullptr;
        while (n->right) n = n->right;
        return n;
    }

    static Node* successor(Node* n) {
        if (!n) return nullptr;
        if (n->right) return minimum(n->right);
        Node* p = n->parent;
        while (p && n == p->right) { n = p; p = p->parent; }
        return p;
    }

    static Node* predecessor(Node* n) {
        if (!n) return nullptr;
        if (n->left) return maximum(n->left);
        Node* p = n->parent;
        while (p && n == p->left) { n = p; p = p->parent; }
        return p;
    }

    Node* find_node(const Key& k) const {
        Node* cur = root;
        while (cur) {
            if (comp(k, cur->value.first)) cur = cur->left;
            else if (comp(cur->value.first, k)) cur = cur->right;
            else return cur;
        }
        return nullptr;
    }

    std::pair<Node*, Node*> find_parent_place(const Key& k) {
        Node* parent = nullptr;
        Node* cur = root;
        while (cur) {
            parent = cur;
            if (comp(k, cur->value.first)) cur = cur->left;
            else if (comp(cur->value.first, k)) cur = cur->right;
            else return { cur, parent };
        }
        return { nullptr, parent };
    }

    Node* create_node(const value_type& v) {
        Node* p = std::allocator_traits<NodeAlloc>::allocate(node_alloc, 1);
        std::allocator_traits<NodeAlloc>::construct(node_alloc, p, v);
        return p;
    }

    Node* create_node(value_type&& v) {
        Node* p = std::allocator_traits<NodeAlloc>::allocate(node_alloc, 1);
        std::allocator_traits<NodeAlloc>::construct(node_alloc, p, std::move(v));
        return p;
    }

    void destroy_node(Node* p) {
        if (!p) return;
        std::allocator_traits<NodeAlloc>::destroy(node_alloc, p);
        std::allocator_traits<NodeAlloc>::deallocate(node_alloc, p, 1);
    }

    void transplant(Node* u, Node* v) {
        if (!u->parent) root = v;
        else if (u == u->parent->left) u->parent->left = v;
        else u->parent->right = v;
        if (v) v->parent = u->parent;
    }

    void erase_node(Node* z) {
        if (!z) return;
        if (!z->left) {
            transplant(z, z->right);
            destroy_node(z);
        }
        else if (!z->right) {
            transplant(z, z->left);
            destroy_node(z);
        }
        else {
            Node* y = minimum(z->right);
            if (y->parent != z) {
                transplant(y, y->right);
                y->right = z->right;
                if (y->right) y->right->parent = y;
            }
            transplant(z, y);
            y->left = z->left;
            if (y->left) y->left->parent = y;
            destroy_node(z);
        }
        --tree_size;
    }

    void clear_subtree(Node* n) {
        if (!n) return;
        clear_subtree(n->left);
        clear_subtree(n->right);
        destroy_node(n);
    }

    void copy_from(const btree& other) {
        for (auto it = other.begin(); it != other.end(); ++it) insert(*it);
    }

public:
    btree() = default;

    explicit btree(const Compare& compare, const Alloc& allocator = Alloc())
        : comp(compare), node_alloc(allocator) {
    }

    btree(const btree& other)
        : comp(other.comp), node_alloc(std::allocator_traits<NodeAlloc>::select_on_container_copy_construction(other.node_alloc)) {
        copy_from(other);
    }

    btree& operator=(const btree& other) {
        if (this == &other) return *this;
        clear();
        comp = other.comp;
        node_alloc = std::allocator_traits<NodeAlloc>::select_on_container_copy_construction(other.node_alloc);
        copy_from(other);
        return *this;
    }

    ~btree() {
        clear();
    }

    class iterator {
        friend class btree;
        Node* node;
        const btree* tree_ptr;
        explicit iterator(Node* n, const btree* t) : node(n), tree_ptr(t) {}
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = typename btree::value_type;
        using difference_type = std::ptrdiff_t;
        using pointer = value_type*;
        using reference = value_type&;

        iterator() : node(nullptr), tree_ptr(nullptr) {}
        reference operator*() const { return node->value; }
        pointer operator->() const { return std::addressof(node->value); }

        iterator& operator++() {
            node = successor(node);
            return *this;
        }

        iterator operator++(int) {
            iterator tmp = *this;
            ++(*this);
            return tmp;
        }

        iterator& operator--() {
            if (!node) node = maximum(tree_ptr->root);
            else node = predecessor(node);
            return *this;
        }

        iterator operator--(int) {
            iterator tmp = *this;
            --(*this);
            return tmp;
        }

        bool operator==(const iterator& other) const { return node == other.node; }
        bool operator!=(const iterator& other) const { return node != other.node; }
    };

    class const_iterator {
        friend class btree;
        const Node* node;
        const btree* tree_ptr;
        explicit const_iterator(const Node* n, const btree* t) : node(n), tree_ptr(t) {}
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = const typename btree::value_type;
        using difference_type = std::ptrdiff_t;
        using pointer = const value_type*;
        using reference = const value_type&;

        const_iterator() : node(nullptr), tree_ptr(nullptr) {}
        const_iterator(const iterator& it) : node(it.node), tree_ptr(it.tree_ptr) {}

        reference operator*() const { return node->value; }
        pointer operator->() const { return std::addressof(node->value); }

        const_iterator& operator++() {
            node = successor(const_cast<Node*>(node));
            return *this;
        }

        const_iterator operator++(int) {
            const_iterator tmp = *this;
            ++(*this);
            return tmp;
        }

        const_iterator& operator--() {
            if (!node) node = maximum(tree_ptr->root);
            else node = predecessor(const_cast<Node*>(node));
            return *this;
        }

        const_iterator operator--(int) {
            const_iterator tmp = *this;
            --(*this);
            return tmp;
        }

        bool operator==(const const_iterator& other) const { return node == other.node; }
        bool operator!=(const const_iterator& other) const { return node != other.node; }
    };

    iterator begin() { return iterator(minimum(root), this); }
    const_iterator begin() const { return const_iterator(minimum(root), this); }
    iterator end() { return iterator(nullptr, this); }
    const_iterator end() const { return const_iterator(nullptr, this); }

    bool empty() const { return tree_size == 0; }
    size_type size() const { return tree_size; }

    mapped_type& operator[](const Key& key) {
        auto res = insert(value_type(key, mapped_type()));
        return res.first->second;
    }

    mapped_type& at(const Key& key) {
        Node* n = find_node(key);
        if (!n) throw std::out_of_range("out of range");
        return n->value.second;
    }

    const mapped_type& at(const Key& key) const {
        Node* n = find_node(key);
        if (!n) throw std::out_of_range("out of range");
        return n->value.second;
    }

    std::pair<iterator, bool> insert(const value_type& val) {
        auto place = find_parent_place(val.first);
        if (place.first) return { iterator(place.first, this), false };
        Node* parent = place.second;
        Node* node = create_node(val);
        node->left = node->right = nullptr;
        node->parent = parent;
        if (!parent) root = node;
        else if (comp(node->value.first, parent->value.first)) parent->left = node;
        else parent->right = node;
        ++tree_size;
        return { iterator(node, this), true };
    }

    void erase(iterator position) {
        if (position.node) erase_node(position.node);
    }

    size_type erase(const Key& key) {
        Node* n = find_node(key);
        if (!n) return 0;
        erase_node(n);
        return 1;
    }

    void erase(iterator first, iterator last) {
        while (first != last) {
            iterator cur = first++;
            erase(cur);
        }
    }

    void swap(btree& other) {
        std::swap(root, other.root);
        std::swap(tree_size, other.tree_size);
        std::swap(comp, other.comp);
        std::swap(node_alloc, other.node_alloc);
    }

    void clear() {
        clear_subtree(root);
        root = nullptr;
        tree_size = 0;
    }

    iterator find(const Key& key) {
        Node* n = find_node(key);
        return iterator(n, this);
    }

    const_iterator find(const Key& key) const {
        Node* n = find_node(key);
        return const_iterator(n, this);
    }
};

template <typename K, typename V, typename C, typename A>
inline bool operator==(const btree<K, V, C, A>& x, const btree<K, V, C, A>& y) {
    if (x.size() != y.size()) return false;
    auto it1 = x.begin();
    auto it2 = y.begin();
    for (; it1 != x.end() && it2 != y.end(); ++it1, ++it2) {
        if (it1->first != it2->first || it1->second != it2->second) return false;
    }
    return true;
}

template <typename K, typename V, typename C, typename A>
inline bool operator!=(const btree<K, V, C, A>& x, const btree<K, V, C, A>& y) {
    return !(x == y);
}

#endif
