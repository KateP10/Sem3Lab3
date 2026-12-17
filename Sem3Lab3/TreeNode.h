#pragma once

namespace lab1 {

    template<typename NodeData>
    struct TreeNode {
        NodeData nodeData{};            //данные
        TreeNode* leftChild = nullptr;  //левый ребенок
        TreeNode* rightChild = nullptr; //правый ребенок

        TreeNode() = default;

        explicit TreeNode(const NodeData& nodeDataValue)
            : nodeData(nodeDataValue) {
        }

        TreeNode(const NodeData& nodeDataValue,
            TreeNode* leftChildNode,
            TreeNode* rightChildNode)
            : nodeData(nodeDataValue),
            leftChild(leftChildNode),
            rightChild(rightChildNode) {
        }

        //рекурсивно удаляет детей. Сам узел НЕ удаляется —
        //это делает вызывающий код через delete root_
        void destroyChildren() {
            if (leftChild) {
                leftChild->destroyChildren();
                delete leftChild;
                leftChild = nullptr;
            }
            if (rightChild) {
                rightChild->destroyChildren();
                delete rightChild;
                rightChild = nullptr;
            }
        }
    };

} // namespace lab1