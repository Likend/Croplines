#include <algorithm>
#include <concepts>
#include <cstddef>
#include <functional>
#include <iterator>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

#include "utils/Iterator.hpp"
#include "utils/Views.hpp"

namespace croplines {

template <typename T>
class BoxedVector : private std::vector<std::unique_ptr<T>> {
   private:
    using base_type = std::vector<std::unique_ptr<T>>;

    template <bool Const>
    using base_iterator =
        std::conditional_t<Const, typename base_type::const_iterator, typename base_type::iterator>;

    template <bool Const>
    class iterator_impl : public iterator_transform<iterator_impl<Const>, base_iterator<Const>,
                                                    may_be_const_t<Const, T>&> {
        using base_type = iterator_transform<iterator_impl<Const>, base_iterator<Const>,
                                             may_be_const_t<Const, T>&>;

       public:
        using base_type::base_type;

        static may_be_const_t<Const, T>& do_transform(
            may_be_const_t<Const, std::unique_ptr<T>>& ptr) {
            return *ptr;
        }
    };

   public:
    using value_type = T;

    using iterator       = iterator_impl<false>;
    using const_iterator = iterator_impl<true>;

    // clang-format off
    iterator       begin()        { return {base_type::begin()}; }
    const_iterator begin()  const { return {base_type::begin()}; }
    const_iterator cbegin() const { return {base_type::cbegin()}; }
    iterator       end()          { return {base_type::end()}; }
    const_iterator end()    const { return {base_type::end()}; }
    const_iterator cend()   const { return {base_type::cend()}; }
    // clang-format on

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

    decltype(auto) operator[](this auto&& self, std::size_t i) { return self.begin()[i]; }

    template <typename Comp = std::ranges::less, typename Pred = std::identity>
        requires std::indirect_strict_weak_order<Comp, std::projected<iterator, Pred>>
    void sort(Comp comp = {}, Pred pred = {}) {
        std::ranges::sort(*static_cast<base_type*>(this), comp,
                          [pred](const auto& ptr) -> decltype(auto) { return pred(*ptr); });
    }
};
}  // namespace croplines
