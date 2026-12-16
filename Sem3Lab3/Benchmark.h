#pragma once

#include <chrono>
#include <fstream>
#include <stdexcept>
#include <string>

namespace lab3 {

    //volatile-sink, чтобы компилятор не выкинул цикл
    template<typename F>
    double timeItMs(F&& f) {
        volatile long long sink = 0;
        auto start = std::chrono::high_resolution_clock::now();
        f();
        auto end = std::chrono::high_resolution_clock::now();
        (void)sink;
        return std::chrono::duration<double, std::milli>(end - start).count();
    }

    class CsvWriter {
        std::ofstream out_;
    public:
        explicit CsvWriter(const std::string& path) : out_(path) {
            if (!out_) throw std::runtime_error("CSV: cannot open " + path);
        }
        void header(const std::string& line) { out_ << line << "\n"; }
        void row(const std::string& line) { out_ << line << "\n"; }
    };

} // namespace lab3