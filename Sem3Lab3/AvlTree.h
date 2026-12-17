#pragma once

#include "TreeNode.h"

#include <algorithm>  //std::max
#include <cstddef>    //std::size_t
#include <functional> //std::less<KeyType> — компаратор по умолчанию
#include <utility>    //std::move

namespace lab2 {

    template <typename KeyType, typename ValueType>
    struct BstEntry {
        KeyType entryKey{};        //ключ (по нему идет поиск и сравнение)
        ValueType entryValue{};    //данные
        int subtreeHeight = 1;     //высота поддерева с корнем в этом узле. Нужна для балансировки
    };

    template <typename KeyType,
        typename ValueType,
        typename KeyComparator = std::less<KeyType>>
        class AvlTree {
        public:
            //псевдонимы
            using Entry = BstEntry<KeyType, ValueType>;
            using Node = lab1::TreeNode<Entry>;

            AvlTree() = default; //конструктор по умолчанию

            //копирование запрещено
            AvlTree(const AvlTree&) = delete;
            AvlTree& operator=(const AvlTree&) = delete;

            //move-конструктор
            AvlTree(AvlTree&& otherTree) noexcept
                : rootNode_(otherTree.rootNode_),
                nodeCount_(otherTree.nodeCount_),
                keyComparator_(std::move(otherTree.keyComparator_)) {
                otherTree.rootNode_ = nullptr;
                otherTree.nodeCount_ = 0;
            }

            //move-присваивание
            AvlTree& operator=(AvlTree&& otherTree) noexcept {
                if (this != &otherTree) {
                    destroyAllNodes();
                    rootNode_ = otherTree.rootNode_;
                    nodeCount_ = otherTree.nodeCount_;
                    keyComparator_ = std::move(otherTree.keyComparator_);
                    otherTree.rootNode_ = nullptr;
                    otherTree.nodeCount_ = 0;
                }
                return *this;
            }

            ~AvlTree() { destroyAllNodes(); }

            //сбросить дерево
            void clear() { destroyAllNodes(); }

            //вставка
            void insert(const KeyType& key, const ValueType& value) {
                bool wasInserted = false;
                rootNode_ = insertRecursive(rootNode_, key, value, wasInserted);
                if (wasInserted) ++nodeCount_;
            }

            //поиск
            const ValueType* find(const KeyType& key) const {
                const Node* currentNode = rootNode_;
                while (currentNode) {
                    if (keyComparator_(key, currentNode->nodeData.entryKey))
                        currentNode = currentNode->leftChild;
                    else if (keyComparator_(currentNode->nodeData.entryKey, key))
                        currentNode = currentNode->rightChild;
                    else
                        return &currentNode->nodeData.entryValue;
                }
                return nullptr;
            }

            //проверка наличия
            bool contains(const KeyType& key) const {
                return find(key) != nullptr;
            }

            //удаление
            void erase(const KeyType& key) {
                bool wasErased = false;
                rootNode_ = eraseRecursive(rootNode_, key, wasErased);
                if (wasErased) --nodeCount_;
            }

            //геттеры
            std::size_t size() const { return nodeCount_; }
            bool empty() const { return rootNode_ == nullptr; }
            int height() const { return nodeHeight(rootNode_); }

            //In-order обход
            template <typename CallbackType>
            void forEach(CallbackType&& callback) const {
                forEachRecursive(rootNode_, callback);
            }

            //обход диапазона [lowerBound, upperBound] включительно
            template <typename CallbackType>
            void rangeForEach(const KeyType& lowerBound,
                const KeyType& upperBound,
                CallbackType&& callback) const {
                rangeForEachRecursive(rootNode_, lowerBound, upperBound, callback);
            }

        private:
            Node* rootNode_ = nullptr;             //корень
            std::size_t nodeCount_ = 0;            //число узлов
            KeyComparator keyComparator_{};        //компаратор

            //вернуть высоту поддерева с корнем node
            static int nodeHeight(const Node* node) {
                return node ? node->nodeData.subtreeHeight : 0;
            }

            //пересчёт высоты
            static void recalculateHeight(Node* node) {
                node->nodeData.subtreeHeight =
                    1 + std::max(nodeHeight(node->leftChild),
                        nodeHeight(node->rightChild));
            }

            //баланс. Если |balance| > 1 — нужно балансировать
            static int balanceFactor(const Node* node) {
                return nodeHeight(node->rightChild) - nodeHeight(node->leftChild);
            }

            //левый поворот
            static Node* rotateLeft(Node* pivotNode) {
                Node* rightChildNode = pivotNode->rightChild;
                pivotNode->rightChild = rightChildNode->leftChild;
                rightChildNode->leftChild = pivotNode;
                recalculateHeight(pivotNode);
                recalculateHeight(rightChildNode);
                return rightChildNode;
            }

            //правый поворот
            static Node* rotateRight(Node* pivotNode) {
                Node* leftChildNode = pivotNode->leftChild;
                pivotNode->leftChild = leftChildNode->rightChild;
                leftChildNode->rightChild = pivotNode;
                recalculateHeight(pivotNode);
                recalculateHeight(leftChildNode);
                return leftChildNode;
            }

            //восстановление баланса
            static Node* rebalanceNode(Node* node) {
                recalculateHeight(node);
                int balance = balanceFactor(node);
                if (balance > 1) {
                    if (balanceFactor(node->rightChild) < 0)
                        node->rightChild = rotateRight(node->rightChild);
                    return rotateLeft(node);
                }
                if (balance < -1) {
                    if (balanceFactor(node->leftChild) > 0)
                        node->leftChild = rotateLeft(node->leftChild);
                    return rotateRight(node);
                }
                return node;
            }

            //рекурсивная вставка
            Node* insertRecursive(Node* node,
                const KeyType& key,
                const ValueType& value,
                bool& wasInserted) {
                if (!node) {
                    wasInserted = true;
                    return new Node(Entry{ key, value, 1 });
                }
                if (keyComparator_(key, node->nodeData.entryKey))
                    node->leftChild =
                    insertRecursive(node->leftChild, key, value, wasInserted);
                else if (keyComparator_(node->nodeData.entryKey, key))
                    node->rightChild =
                    insertRecursive(node->rightChild, key, value, wasInserted);
                else {
                    node->nodeData.entryValue = value;
                    wasInserted = false;
                    return node;
                }
                return rebalanceNode(node);
            }

            //извлечение минимума
            static Node* extractMinimumNode(Node* node, Node*& extractedNode) {
                if (!node->leftChild) {
                    extractedNode = node;
                    return node->rightChild;
                }
                node->leftChild =
                    extractMinimumNode(node->leftChild, extractedNode);
                return rebalanceNode(node);
            }

            //рекурсивное удаление
            Node* eraseRecursive(Node* node,
                const KeyType& key,
                bool& wasErased) {
                if (!node) return nullptr;
                if (keyComparator_(key, node->nodeData.entryKey))
                    node->leftChild =
                    eraseRecursive(node->leftChild, key, wasErased);
                else if (keyComparator_(node->nodeData.entryKey, key))
                    node->rightChild =
                    eraseRecursive(node->rightChild, key, wasErased);
                else {
                    wasErased = true;
                    Node* leftSubtree = node->leftChild;
                    Node* rightSubtree = node->rightChild;
                    if (!rightSubtree) {
                        node->leftChild = node->rightChild = nullptr;
                        delete node;
                        return leftSubtree;
                    }
                    Node* successorNode = nullptr;
                    rightSubtree = extractMinimumNode(rightSubtree, successorNode);
                    successorNode->leftChild = leftSubtree;
                    successorNode->rightChild = rightSubtree;
                    node->leftChild = node->rightChild = nullptr;
                    delete node;
                    return rebalanceNode(successorNode);
                }
                return rebalanceNode(node);
            }

            //рекурсивное удаление дерева
            void destroyAllNodes() {
                if (rootNode_) {
                    rootNode_->destroyChildren();
                    delete rootNode_;
                    rootNode_ = nullptr;
                }
                nodeCount_ = 0;
            }

            //рекурсивный in-order обход
            template <typename CallbackType>
            static void forEachRecursive(const Node* node,
                CallbackType& callback) {
                if (!node) return;
                forEachRecursive(node->leftChild, callback);
                callback(node->nodeData.entryKey, node->nodeData.entryValue);
                forEachRecursive(node->rightChild, callback);
            }

            //рекурсивный обход диапазона
            template <typename CallbackType>
            void rangeForEachRecursive(const Node* node,
                const KeyType& lowerBound,
                const KeyType& upperBound,
                CallbackType& callback) const {
                if (!node) return;

                if (keyComparator_(node->nodeData.entryKey, lowerBound)) {
                    rangeForEachRecursive(node->rightChild,
                        lowerBound, upperBound, callback);
                    return;
                }
                if (keyComparator_(upperBound, node->nodeData.entryKey)) {
                    rangeForEachRecursive(node->leftChild,
                        lowerBound, upperBound, callback);
                    return;
                }

                rangeForEachRecursive(node->leftChild,
                    lowerBound, upperBound, callback);
                callback(node->nodeData.entryKey, node->nodeData.entryValue);
                rangeForEachRecursive(node->rightChild,
                    lowerBound, upperBound, callback);
            }
    };

} // namespace lab2