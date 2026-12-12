#pragma once

#include <algorithm>
#include <array>
#include <stddef.h>
#include <string>

namespace fmtlog
{
    namespace internal
    {
        template <size_t StackSize>
        class StackBuffer
        {
        public:
            // Required by std::back_insert_iterator.
            using value_type = char;

            StackBuffer() : _size(0), _onHeap(false) {}
            StackBuffer(const StackBuffer &) = delete;
            StackBuffer &operator=(const StackBuffer &) = delete;

            void push_back(char c)
            {
                if (!_onHeap)
                {
                    if (_size < StackSize)
                    {
                        _stack[_size++] = c;
                        return;
                    }
                    spillToHeap(1);
                }
                _heap.push_back(c);
            }

            void append(const char *begin, const char *end)
            {
                const size_t count = static_cast<size_t>(end - begin);
                if (!_onHeap)
                {
                    if (count <= StackSize - _size)
                    {
                        std::copy(begin, end, _stack.data() + _size);
                        _size += count;
                        return;
                    }
                    spillToHeap(count);
                }
                _heap.append(begin, count);
            }

            const char *data() const noexcept { return _onHeap ? _heap.data() : _stack.data(); }
            size_t size() const noexcept { return _onHeap ? _heap.size() : _size; }

        private:
            void spillToHeap(size_t extra)
            {
                _heap.reserve(std::max(StackSize * 2, _size + extra));
                _heap.assign(_stack.data(), _size);
                _onHeap = true;
            }

            std::array<char, StackSize> _stack;
            size_t _size;
            bool _onHeap;
            std::string _heap;
        };
    } // namespace internal
} // namespace fmtlog
