#pragma once

#include "Sequence.h"

#include <functional> //std::less<PriorityType> — компаратор по умолчанию
#include <stdexcept>  //std::out_of_range, std::logic_error
#include <utility>    //std::pair

namespace lab2 {

    //ElementType — тип элемента (что храним: вершина, задача, что угодно)
    //PriorityType — тип приоритета (по чему сравниваем: расстояние, вес, время)
    //PriorityComparator — компаратор для приоритетов.
    //По умолчанию std::less<PriorityType> — «меньший приоритет = более важный»
    //PriorityQueue — это последовательность пар (элемент, приоритет)
    template<typename ElementType, typename PriorityType, typename PriorityComparator = std::less<PriorityType>>
    class PriorityQueue : public Sequence<std::pair<ElementType, PriorityType>> {

        //псевдоним для пары (элемент, приоритет)
        using QueueEntry = std::pair<ElementType, PriorityType>;

        //бинарная куча — это полное двоичное дерево, уложенное в массив:
        //элемент с индексом i имеет детей 2i + 1 (левый) и 2i + 2 (правый)
        //массив пар, организованный как бинарная куча
        ArraySequence<QueueEntry> binaryHeap_;

        //компаратор приоритетов. Значение по умолчанию — std::less<PriorityType>
        PriorityComparator priorityComparator_{};

        //сравнение по приоритету
        bool isHigherPriority(const QueueEntry& firstEntry,
            const QueueEntry& secondEntry) const {
            return priorityComparator_(firstEntry.second, secondEntry.second);
        }

        //поменять два элемента кучи местами — через временную копию и Set
        void swapHeapEntries(std::size_t firstIndex, std::size_t secondIndex) {
            QueueEntry temporaryEntry = binaryHeap_.Get(firstIndex);
            binaryHeap_.Set(firstIndex, binaryHeap_.Get(secondIndex));
            binaryHeap_.Set(secondIndex, temporaryEntry);
        }

        //после вставки нового элемента в конец массива (индекс = размер − 1)
        //свойство кучи может быть нарушено (новый элемент может быть «меньше» родителя)
        //поднимаем его вверх, пока он не встанет на свое место
        void siftUp(std::size_t elementIndex) {
            while (elementIndex > 0) { //пока не дошли до корня
                std::size_t parentIndex = (elementIndex - 1) / 2; //индекс родителя

                //если элемент elementIndex не меньше родителя,
                //то свойство кучи восстановлено, выходим
                if (!isHigherPriority(binaryHeap_.Get(elementIndex),
                    binaryHeap_.Get(parentIndex))) break;

                //меняем местами элемент и родителя
                swapHeapEntries(elementIndex, parentIndex);

                //переходим к родителю
                elementIndex = parentIndex;
            }
        }

        //после извлечения корня в его позицию временно попадает последний элемент
        //свойство кучи нарушено — этот элемент может быть больше своих детей.
        //Опускаем его вниз, пока он не встанет на свое место
        void siftDown(std::size_t elementIndex) {
            std::size_t heapSize = binaryHeap_.Length();

            while (true) {
                //индексы детей
                std::size_t leftChildIndex = 2 * elementIndex + 1;
                std::size_t rightChildIndex = 2 * elementIndex + 2;

                //индекс наименьшего (наиболее приоритетного) среди троих
                std::size_t highestPriorityIndex = elementIndex;

                //если левый ребенок меньше текущего кандидата,
                //обновляем кандидата на левого
                if (leftChildIndex < heapSize &&
                    isHigherPriority(binaryHeap_.Get(leftChildIndex),
                        binaryHeap_.Get(highestPriorityIndex))) {
                    highestPriorityIndex = leftChildIndex;
                }

                //аналогично для правого
                if (rightChildIndex < heapSize &&
                    isHigherPriority(binaryHeap_.Get(rightChildIndex),
                        binaryHeap_.Get(highestPriorityIndex))) {
                    highestPriorityIndex = rightChildIndex;
                }

                if (highestPriorityIndex == elementIndex) break;

                //меняем местами elementIndex и найденного наименьшего
                swapHeapEntries(elementIndex, highestPriorityIndex);

                elementIndex = highestPriorityIndex;
            }
        }

        //получить элемент (неконстантный)
        QueueEntry& Get(std::size_t entryIndex) override {
            return binaryHeap_.Get(entryIndex);
        }

        //получить элемент (константный)
        const QueueEntry& Get(std::size_t entryIndex) const override {
            return binaryHeap_.Get(entryIndex);
        }

        //запрещено, может нарушиться система приоритетов
        void Set(std::size_t, const QueueEntry&) override {
            throw std::logic_error("PriorityQueue: invalid operation Set");
        }

        //Append = Enqueue в массив + siftUp
        void Append(const QueueEntry& entry) override {
            Enqueue(entry.first, entry.second);
        }

        //размер последовательности
        std::size_t Length() const override {
            return binaryHeap_.Length();
        }

    public:
        PriorityQueue() = default;

        //добавить элемент с приоритетом
        void Enqueue(const ElementType& element, const PriorityType& priority) {
            binaryHeap_.Append({ element, priority });
            siftUp(binaryHeap_.Length() - 1);
        }

        //извлечь элемент с минимальным приоритетом
        ElementType Dequeue() {
            if (binaryHeap_.Length() == 0)
                throw std::out_of_range("PriorityQueue: empty");

            //запоминаем элемент из корня
            ElementType extractedElement = binaryHeap_.Get(0).first;

            std::size_t heapSize = binaryHeap_.Length();

            //меняем местами корень и последний элемент
            if (heapSize > 1)
                swapHeapEntries(0, heapSize - 1);

            binaryHeap_.RemoveLast();

            //если после удаления куча не пуста,
            //погружаем новый корень (бывший последний элемент) в правильную позицию
            if (binaryHeap_.Length() > 0)
                siftDown(0);

            return extractedElement;
        }

        //доступ к корню
        ElementType Peek() const {
            if (binaryHeap_.Length() == 0)
                throw std::out_of_range("PriorityQueue: empty");

            //возврат .first корня — элемент без извлечения
            return binaryHeap_.Get(0).first;
        }

        //доступ к i-му элементу
        ElementType Peek(std::size_t elementIndex) const {
            if (elementIndex >= binaryHeap_.Length())
                throw std::out_of_range("PriorityQueue: bad index");
            return binaryHeap_.Get(elementIndex).first;
        }

        //возвращает корень
        ElementType PeekFirst() const {
            return Peek();
        }

        //последний элемент массива кучи
        ElementType PeekLast() const {
            if (binaryHeap_.Length() == 0)
                throw std::out_of_range("PriorityQueue: empty");
            return binaryHeap_.Get(binaryHeap_.Length() - 1).first;
        }

        //true, если элементов нет
        bool Empty() const {
            return binaryHeap_.Length() == 0;
        }

        //сколько элементов в куче
        std::size_t Size() const {
            return binaryHeap_.Length();
        }

        //запрещенные операции
        void InsertAt(std::size_t, const ElementType&) {
            throw std::logic_error("PriorityQueue: invalid operation InsertAt");
        }

        void Remove(const ElementType&) {
            throw std::logic_error("PriorityQueue: invalid operation Remove");
        }
    };

} // namespace lab2