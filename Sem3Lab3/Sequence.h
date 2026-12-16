#pragma once
#include <cstddef> //std::size_t
#include <stdexcept> //std::out_of_range
#include <utility> //std::move

namespace lab2 {

    // ================= Maybe<T> =================
    //замена std::optional
    template<typename T>
    struct Maybe {
        bool has = false;
        T value{};
    };

    // ================= Sequence<T> =================
    template<typename T>
    class Sequence {
    public:
        virtual ~Sequence() = default;
        virtual T& Get(std::size_t i) = 0; //получить элемент по индексу (не const)
        virtual const T& Get(std::size_t i) const = 0; //получить элемент по индексу (const)
        virtual void Set(std::size_t i, const T& v) = 0; //установить элемент по индексу
        virtual void Append(const T& v) = 0; //добавить элемент в конец
        virtual std::size_t Length() const = 0; //количество элементов
    };

    // ================= ArraySequence<T> =================
    template<typename T>
    class ArraySequence : public Sequence<T> { //динамический массив
    public:
        ArraySequence() = default;
        ArraySequence(const ArraySequence& o) { copyFrom(o); } //конструктор копирования
        ArraySequence(ArraySequence&& o) noexcept : data_(o.data_), size_(o.size_), cap_(o.cap_) { ////move-конструктор
            o.data_ = nullptr;
            o.size_ = 0;
            o.cap_ = 0;
        }
        ArraySequence& operator=(const ArraySequence& o) { //move-конструктор
            if (this != &o) {
                delete[] data_;
                data_ = nullptr;
                size_ = 0; 
                cap_ = 0;
                copyFrom(o);
            }
            return *this;
        }
        ArraySequence& operator=(ArraySequence&& o) noexcept { //оператор копирующего присваивания, a = b;
            if (this != &o) {
                delete[] data_;
                data_ = o.data_; size_ = o.size_; cap_ = o.cap_;
                o.data_ = nullptr; o.size_ = 0; o.cap_ = 0;
            }
            return *this;
        }
        ~ArraySequence() override { delete[] data_; }

        T& Get(std::size_t i) override { return data_[i]; } //неконстантный Get
        const T& Get(std::size_t i) const override { return data_[i]; } //константный Get
        void Set(std::size_t i, const T& v) override { data_[i] = v; } //установить элемент
        void Append(const T& v) override { //добавить элемент в конец
            if (size_ == cap_) reserve(cap_ == 0 ? 4 : cap_ * 2);
            data_[size_++] = v;
        }
        std::size_t Length() const override { return size_; } //количество элементов

        void Reserve(std::size_t n) { reserve(n); } //зарезервировать память под n элементов

        T RemoveLast() { //удалить и вернуть последний элемент
            if (size_ == 0) throw std::out_of_range("ArraySequence: empty");
            return data_[--size_];
        }

    private:
        void reserve(std::size_t n) { //расширяет массив до емкости n
            if (n <= cap_) return;
            T* d = new T[n];
            for (std::size_t i = 0; i < size_; ++i) d[i] = std::move(data_[i]);
            delete[] data_;
            data_ = d; 
            cap_ = n;
        }
        void copyFrom(const ArraySequence& o) { //глубокое копирование из o в *this
            reserve(o.size_);
            for (std::size_t i = 0; i < o.size_; ++i) data_[i] = o.data_[i];
            size_ = o.size_;
        }

        T* data_ = nullptr; //указатель на буфер
        std::size_t size_ = 0; //число живых элементов
        std::size_t cap_ = 0; //емкость (размер выделенного буфера)
    };

} // namespace lab2