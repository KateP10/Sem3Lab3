#pragma once

#include "TreeNode.h"

#include <algorithm> //std::max 
#include <cstddef> //std::size_t
#include <functional> //std::less<K> — компаратор по умолчанию
#include <utility> //std::move

namespace lab2 {

    template <typename K, typename V>
    struct BstEntry {
        K key{}; //ключ (по нему идет поиск и сравнение)
        V value{}; //данные
        int height = 1; //высота поддерева с корнем в этом узле. Нужна для балансировки
    };

    template <typename K, typename V, typename Compare = std::less<K>>
    class AvlTree {
    public:
        //псевдонимы
        using Entry = BstEntry<K, V>;
        using Node = lab1::TreeNode<Entry>;

        AvlTree() = default; //конструктор по умолчанию
        //копирование запрещено
        AvlTree(const AvlTree&) = delete;
        AvlTree& operator=(const AvlTree&) = delete;
        //move-конструктор
        AvlTree(AvlTree&& o) noexcept : root_(o.root_), size_(o.size_), cmp_(std::move(o.cmp_)) {
            o.root_ = nullptr; 
            o.size_ = 0;
        }
        //move-присваивание
        AvlTree& operator=(AvlTree&& o) noexcept {
            if (this != &o) {
                destroyAll();
                root_ = o.root_; 
                size_ = o.size_;
                cmp_ = std::move(o.cmp_);
                o.root_ = nullptr; 
                o.size_ = 0;
            }
            return *this;
        }
        ~AvlTree() { destroyAll(); }

        void clear() { destroyAll(); } //сбросить дерево

        void insert(const K& k, const V& v) { //вставка
            bool ins = false;
            root_ = insertImpl(root_, k, v, ins);
            if (ins) ++size_;
        }

        const V* find(const K& k) const { //поиск
            const Node* n = root_;
            while (n) {
                if (cmp_(k, n->data.key)) n = n->left;
                else if (cmp_(n->data.key, k)) n = n->right;
                else return &n->data.value;
            }
            return nullptr;
        }

        bool contains(const K& k) const { return find(k) != nullptr; } //проверка наличия

        void erase(const K& k) { //удаление
            bool er = false;
            root_ = eraseImpl(root_, k, er);
            if (er) --size_;
        }
        //геттеры
        std::size_t size()  const { return size_; }
        bool empty() const { return root_ == nullptr; }
        int height() const { return h(root_); }

        //In-order обход
        template <typename F>
        void forEach(F&& f) const {
            forEachImpl(root_, f);
        }

        //обход диапазона [lo, hi] включительно
        template <typename F>
        void rangeForEach(const K& lo, const K& hi, F&& f) const {
            rangeForEachImpl(root_, lo, hi, f);
        }

    private:
        Node* root_ = nullptr; //корень
        std::size_t size_ = 0; //число узлов
        Compare cmp_{}; //компаратор

        static int h(const Node* n) { return n ? n->data.height : 0; } //вернуть высоту поддерева с корнем n

        static void fix(Node* n) { //пересчёт высоты
            n->data.height = 1 + std::max(h(n->left), h(n->right));
        }
        static int balance(const Node* n) { //баланс. Если |balance| > 1 — нужно балансировать
            return h(n->right) - h(n->left);
        }
        static Node* rotL(Node* x) { //левый поворот
            Node* y = x->right;
            x->right = y->left;
            y->left = x;
            fix(x); 
            fix(y);
            return y;
        }
        static Node* rotR(Node* y) { //правый поворот
            Node* x = y->left;
            y->left = x->right;
            x->right = y;
            fix(y); 
            fix(x);
            return x;
        }
        static Node* rebalance(Node* n) { //восстановление баланса
            fix(n);
            int b = balance(n);
            if (b > 1) {
                if (balance(n->right) < 0) n->right = rotR(n->right);
                return rotL(n);
            }
            if (b < -1) {
                if (balance(n->left) > 0) n->left = rotL(n->left);
                return rotR(n);
            }
            return n;
        }
        Node* insertImpl(Node* n, const K& k, const V& v, bool& ins) { //рекурсивная вставка
            if (!n) { 
                ins = true; 
                return new Node(Entry{ k, v, 1 }); 
            }
            if (cmp_(k, n->data.key)) n->left = insertImpl(n->left, k, v, ins);
            else if (cmp_(n->data.key, k)) n->right = insertImpl(n->right, k, v, ins);
            else { 
                n->data.value = v; 
                ins = false;
                return n;
            }
            return rebalance(n);
        }
        static Node* extractMin(Node* n, Node*& out) { //извлечение минимума
            if (!n->left) { 
                out = n; 
                return n->right;
            }
            n->left = extractMin(n->left, out);
            return rebalance(n);
        }
        Node* eraseImpl(Node* n, const K& k, bool& er) { //рекурсивное удаление
            if (!n) return nullptr;
            if (cmp_(k, n->data.key)) n->left = eraseImpl(n->left, k, er);
            else if (cmp_(n->data.key, k)) n->right = eraseImpl(n->right, k, er);
            else {
                er = true;
                Node* L = n->left;
                Node* R = n->right;
                if (!R) {
                    n->left = n->right = nullptr;
                    delete n;
                    return L;
                }
                Node* succ = nullptr;
                R = extractMin(R, succ);
                succ->left = L;
                succ->right = R;
                n->left = n->right = nullptr;
                delete n;
                return rebalance(succ);
            }
            return rebalance(n);
        }
        void destroyAll() { //рекурсивное удаление дерева
            if (root_) { 
                root_->destroy();
                delete root_; 
                root_ = nullptr;
            }
            size_ = 0;
        }

        template <typename F>
        static void forEachImpl(const Node* n, F& f) { //рекурсивный in-order обход
            if (!n) return;
            forEachImpl(n->left, f);
            f(n->data.key, n->data.value);
            forEachImpl(n->right, f);
        }
        template <typename F>
        void rangeForEachImpl(const Node* n, const K& lo, const K& hi, F& f) const { //рекурсивный обход диапазонаы
            if (!n) return;
            if (cmp_(n->data.key, lo)) { rangeForEachImpl(n->right, lo, hi, f); return; }
            if (cmp_(hi, n->data.key)) { rangeForEachImpl(n->left, lo, hi, f); return; }
            rangeForEachImpl(n->left, lo, hi, f);
            f(n->data.key, n->data.value);
            rangeForEachImpl(n->right, lo, hi, f);
        }
    };

} // namespace lab2