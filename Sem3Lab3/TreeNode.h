#pragma once

namespace lab1 {

    template<typename T>
    struct TreeNode {
        T data{}; //даннык
        TreeNode* left = nullptr; //левый ребенок
        TreeNode* right = nullptr; //правый ребенок

        TreeNode() = default;
        explicit TreeNode(const T& d) : data(d) {}
        TreeNode(const T& d, TreeNode* l, TreeNode* r) : data(d), left(l), right(r) {
        }

        //рекурсивно удаляет детей. Сам узел НЕ удаляется — это делает вызывающий код через delete root_
        void destroy() {
            if (left) { 
                left->destroy(); 
                delete left;  
                left = nullptr;
            }
            if (right) { 
                right->destroy();
                delete right;
                right = nullptr;
            }
        }
    };

} // namespace lab1