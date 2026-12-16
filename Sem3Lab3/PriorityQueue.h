#pragma once

#include "Sequence.h"

#include <functional> //std::less<K> — компаратор по умолчанию
#include <stdexcept> //std::out_of_range, std::logic_error
#include <utility> //std::pair и std::swap

namespace lab2 {
    //T — тип элемента (что храним: вершина, задача, что угодно)
    //K — тип приоритета (по чему сравниваем: расстояние, вес, время)
    //Compare — компаратор для приоритетов. По умолчанию std::less<K> — «меньший приоритет = более важный»
    //PriorityQueue — это последовательность пар (элемент, приоритет)
    template<typename T, typename K, typename Compare = std::less<K>>
    class PriorityQueue : public Sequence<std::pair<T, K>> {
        using Entry = std::pair<T, K>; //псевдоним для пары
        //бинарная куча — это полное двоичное дерево, уложенное в массив: элемент с индексом i имеет детей 2i + 1 (левый)и 2i + 2 (правый)
        ArraySequence<Entry> heap_; //массив пар, организованный как бинарная куча
        Compare cmp_{}; //компаратор приоритетов. Значение по умолчанию — std::less<K>

        bool less(const Entry& a, const Entry& b) const { //сравнение по приоритету
            return cmp_(a.second, b.second);
        }
        //после вставки нового элемента в конец массива (индекс i = n − 1) свойство кучи может быть нарушено (новый элемент может быть «меньше» родителя)
        //поднимаем его вверх, пока он не встанет на свое место
        void siftUp(std::size_t i) {
            while (i > 0) { //пока не дошли до корня
                std::size_t p = (i - 1) / 2; //индекс родителя
                if (!less(heap_.Get(i), heap_.Get(p))) break; //если элемент i не меньше родителя, то свойство кучи восстановлено, выходим
                std::swap(heap_.Get(i), heap_.Get(p)); //меняем местами элемент и родителя
                i = p; //переходим к родителю
            }
        }
        //после извлечения корня в его позицию временно попадает последний элемент
        //свойство кучи нарушено — этот элемент может быть больше своих детей. Опускаем его вниз, пока он не встанет на свое место
        void siftDown(std::size_t i) {
            std::size_t n = heap_.Length();
            while (true) {
                std::size_t l = 2 * i + 1, r = 2 * i + 2, s = i; //индексы детей
                //если левый ребенок меньше текущего кандидата, обновляем кандидата на левого
                if (l < n && less(heap_.Get(l), heap_.Get(s))) s = l;
                if (r < n && less(heap_.Get(r), heap_.Get(s))) s = r; //аналогично для правого
                if (s == i) break;
                std::swap(heap_.Get(i), heap_.Get(s)); //меняем местами i и найденного наименьшего
                i = s;
            }
        }

        Entry& Get(std::size_t i) override { return heap_.Get(i); } //получить элемент (неконстантный)
        const Entry& Get(std::size_t i) const override { return heap_.Get(i); } //получить элемент (константный)
        void Set(std::size_t, const Entry&) override { //запрещено , может нарушиться система приоритетов
            throw std::logic_error("PriorityQueue: invalid operation Set");
        }
        void Append(const Entry& e) override { Enqueue(e.first, e.second); } //Enqueue = Append в массив + siftUp
        std::size_t Length() const override { return heap_.Length(); } //размер последовательности

    public:
        PriorityQueue() = default;

        void Enqueue(const T& item, const K& priority) { //добавить элемент с приоритетом
            heap_.Append({ item, priority });
            siftUp(heap_.Length() - 1);
        }
        T Dequeue() { //извлечь элемент с минимальным приоритетом
            if (heap_.Length() == 0) throw std::out_of_range("PriorityQueue: empty");
            T res = heap_.Get(0).first; //запоминаем элемент из корня
            std::size_t n = heap_.Length();
            if (n > 1) std::swap(heap_.Get(0), heap_.Get(n - 1)); //меняем местами корень и последний элемент
            heap_.RemoveLast();
            if (heap_.Length() > 0) siftDown(0); //если после удаления куча не пуста, погружаем новый корень (бывший последний элемент) в правильную позицию
            return res;
        }
        T Peek() const { //доступ к корню
            if (heap_.Length() == 0) throw std::out_of_range("PriorityQueue: empty");
            return heap_.Get(0).first; //возврат .first корня — элемент без извлечения
        }
        T Peek(std::size_t i) const { //доступ к i-му элементу
            if (i >= heap_.Length()) throw std::out_of_range("PriorityQueue: bad index");
            return heap_.Get(i).first;
        }
        T PeekFirst() const { return Peek(); } //возвращает корень
        T PeekLast() const { //последний элемент массива кучи
            if (heap_.Length() == 0) throw std::out_of_range("PriorityQueue: empty");
            return heap_.Get(heap_.Length() - 1).first;
        }

        bool Empty() const { return heap_.Length() == 0; } //true, если элементов нет
        std::size_t Size() const { return heap_.Length(); } //сколько элементов в куче
        //запрещенные операции
        void InsertAt(std::size_t, const T&) {
            throw std::logic_error("PriorityQueue: invalid operation InsertAt");
        }
        void Remove(const T&) {
            throw std::logic_error("PriorityQueue: invalid operation Remove");
        }
    };

} // namespace lab2