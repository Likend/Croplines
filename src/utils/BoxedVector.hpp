#include <concepts>
#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

#include "utils/Iterator.hpp"
#include "utils/TypeTraits.hpp"

namespace croplines {

template <typename T>
class BoxedVector : private std::vector<std::unique_ptr<T>> {
   private:
    using base_type = std::vector<std::unique_ptr<T>>;

   public:
    struct iterator : public iterator_transform<iterator, typename base_type::iterator, T&> {
        T& do_transform() const { return **base(); }
    };
    struct const_iterator
        : public iterator_transform<const_iterator, typename base_type::const_iterator, const T&> {
        const T& do_transform() const { return **base(); }
    };

    iterator       begin() { return {base_type::begin()}; }
    const_iterator begin() const { return {base_type::cbegin()}; }
    const_iterator cbegin() const { return {base_type::cbegin()}; }
    iterator       end() { return {base_type::end()}; }
    const_iterator end() const { return {base_type::cend()}; }
    const_iterator cend() const { return {base_type::cend()}; }

    using base_type::clear;
    using base_type::reserve;

    using base_type::empty;
    using base_type::size;

    template <typename... Args>
    T& emplace_back(Args&&... args)
        requires std::constructible_from<T, Args...>
    {
        return *base_type::emplace_back(std::make_unique<T>(std::forward<Args>(args)...));
    }

    template <typename... Args>
    iterator emplace(const_iterator position, Args&&... args)
        requires std::constructible_from<T, Args...>
    {
        return base_type::emplace(position.base(),
                                  std::make_unique<T>(std::forward<Args>(args)...));
    }

    void push_back(const T& data)
        requires std::copy_constructible<T>
    {
        base_type::push_back(std::make_unique<T>(data));
    }

    decltype(auto) operator[](this auto&& self, std::size_t i) { return *(self.begin() + i); }
};

void test() {
    BoxedVector<int> ls;
    auto             i = ls[2];
}
}  // namespace croplines
