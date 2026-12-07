#pragma once
#include <optional>
#include <cstddef>
#include <array>


namespace sfp{
    template <typename T, std::size_t N> class RingBuffer{
            static_assert(N!=0,"N must be bigger than 0");
            static_assert((N&(N-1))==0, "N must be power of two");
        public:
            [[nodiscard]] bool push(const T& element) { 
                if(full()){
                    overflowCounter++;
                    return false;
                }
                buffer[head & kMask]=element;
                head++;
                return true;
            }
            [[nodiscard]] std::optional<T> pop() {
                if(empty()) return std::nullopt;
                T value = std::move(buffer[tail & kMask]);
                tail++;
                return value;
            }
            std::size_t size() const {return head-tail;}
            bool empty() const {return size()==0;}
            bool full() const {return size()==N;}
            static constexpr std::size_t capacity() {return N;}
            std::size_t overflowCount() const {return overflowCounter;}
        private:
            std::array<T,N> buffer{};
            std::size_t head{0};
            std::size_t tail{0};
            std::size_t overflowCounter{0};
            static constexpr std::size_t kMask = N-1;

    };
}