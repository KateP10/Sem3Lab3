#pragma once

#include <cstddef>   //std::size_t
#include <stdexcept> //std::out_of_range
#include <utility>   //std::move

namespace lab2 {

    // ================= Maybe =================
    //замена std::optional
    template<typename StoredValueType>
    struct Maybe {
        bool hasValue = false;              //признак наличия значения
        StoredValueType storedValue{};      //само значение
    };

    // ================= Sequence =================
    template<typename ElementType>
    class Sequence {
    public:
        virtual ~Sequence() = default;

        //получить элемент по индексу (не const)
        virtual ElementType& Get(std::size_t index) = 0;

        //получить элемент по индексу (const)
        virtual const ElementType& Get(std::size_t index) const = 0;

        //установить элемент по индексу
        virtual void Set(std::size_t index, const ElementType& value) = 0;

        //добавить элемент в конец
        virtual void Append(const ElementType& value) = 0;

        //количество элементов
        virtual std::size_t Length() const = 0;
    };

    // ================= ArraySequence =================
    template<typename ElementType>
    class ArraySequence : public Sequence<ElementType> { //динамический массив
    public:
        ArraySequence() = default;

        //конструктор копирования
        ArraySequence(const ArraySequence& otherSequence) {
            copyElementsFrom(otherSequence);
        }

        //move-конструктор
        ArraySequence(ArraySequence&& otherSequence) noexcept
            : dataBuffer_(otherSequence.dataBuffer_),
            elementCount_(otherSequence.elementCount_),
            capacity_(otherSequence.capacity_) {
            otherSequence.dataBuffer_ = nullptr;
            otherSequence.elementCount_ = 0;
            otherSequence.capacity_ = 0;
        }

        //оператор копирующего присваивания
        ArraySequence& operator=(const ArraySequence& otherSequence) {
            if (this != &otherSequence) {
                delete[] dataBuffer_;
                dataBuffer_ = nullptr;
                elementCount_ = 0;
                capacity_ = 0;
                copyElementsFrom(otherSequence);
            }
            return *this;
        }

        //оператор move-присваивания
        ArraySequence& operator=(ArraySequence&& otherSequence) noexcept {
            if (this != &otherSequence) {
                delete[] dataBuffer_;
                dataBuffer_ = otherSequence.dataBuffer_;
                elementCount_ = otherSequence.elementCount_;
                capacity_ = otherSequence.capacity_;
                otherSequence.dataBuffer_ = nullptr;
                otherSequence.elementCount_ = 0;
                otherSequence.capacity_ = 0;
            }
            return *this;
        }

        ~ArraySequence() override {
            delete[] dataBuffer_;
        }

        //неконстантный Get
        ElementType& Get(std::size_t index) override {
            return dataBuffer_[index];
        }

        //константный Get
        const ElementType& Get(std::size_t index) const override {
            return dataBuffer_[index];
        }

        //установить элемент
        void Set(std::size_t index, const ElementType& value) override {
            dataBuffer_[index] = value;
        }

        //добавить элемент в конец
        void Append(const ElementType& value) override {
            if (elementCount_ == capacity_) {
                std::size_t newCapacity = (capacity_ == 0) ? 4 : capacity_ * 2;
                reallocateIfNeeded(newCapacity);
            }
            dataBuffer_[elementCount_++] = value;
        }

        //количество элементов
        std::size_t Length() const override {
            return elementCount_;
        }

        //зарезервировать память под requestedCapacity элементов
        void Reserve(std::size_t requestedCapacity) {
            reallocateIfNeeded(requestedCapacity);
        }

        //удалить и вернуть последний элемент
        ElementType RemoveLast() {
            if (elementCount_ == 0)
                throw std::out_of_range("ArraySequence: empty");
            return dataBuffer_[--elementCount_];
        }

    private:
        //расширяет массив до емкости requestedCapacity
        void reallocateIfNeeded(std::size_t requestedCapacity) {
            if (requestedCapacity <= capacity_) return;

            ElementType* newBuffer = new ElementType[requestedCapacity];

            for (std::size_t elementIndex = 0;
                elementIndex < elementCount_; ++elementIndex) {
                newBuffer[elementIndex] = std::move(dataBuffer_[elementIndex]);
            }

            delete[] dataBuffer_;
            dataBuffer_ = newBuffer;
            capacity_ = requestedCapacity;
        }

        //глубокое копирование из otherSequence в *this
        void copyElementsFrom(const ArraySequence& otherSequence) {
            reallocateIfNeeded(otherSequence.elementCount_);

            for (std::size_t elementIndex = 0;
                elementIndex < otherSequence.elementCount_; ++elementIndex) {
                dataBuffer_[elementIndex] =
                    otherSequence.dataBuffer_[elementIndex];
            }

            elementCount_ = otherSequence.elementCount_;
        }

        ElementType* dataBuffer_ = nullptr; //указатель на буфер
        std::size_t elementCount_ = 0;      //число живых элементов
        std::size_t capacity_ = 0;          //емкость (размер выделенного буфера)
    };

} // namespace lab2