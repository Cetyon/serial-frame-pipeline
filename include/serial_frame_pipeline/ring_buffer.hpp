#pragma once
#include <optional>
#include <cstddef>
#include <array>


namespace sfp{
    template <typename T, std::size_t N> class RingBuffer{
            static_assert(N!=0,"N must be > than 0");
            static_assert((N&(N-1))==0, "N must be power of two");
        public:
            [[nodiscard]] bool push(const T& element) { return true;}
            [[nodiscard]] std::optional<T> pop() {return std::nullopt;}
            std::size_t size() const {return 0;}
            bool empty() const {return false;}
            bool full() const {return false;}
            std::size_t capacity() const {return 0;}
            std::size_t overflowCount() const {return 0;}
        private:
            std::array<T,N> buffer{};
            std::size_t head{0};
            std::size_t tail{0};
            std::size_t overflowCounter{0};

    };
}