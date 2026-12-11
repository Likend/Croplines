#include <concepts>
#include <cstddef>
#include <memory>
#include <ranges>
#include <utility>
#include <vector>

#include "utils/TypeTraits.hpp"
#include "utils/Views.hpp"

namespace croplines {

template <typename T>
class BoxedVector : private std::vector<std::unique_ptr<T>> {
   private:
    using base_type = std::vector<std::unique_ptr<T>>;

    template <typename Self>
    auto range(this Self& self) -> DerefView<std::ranges::ref_view<const_like_t<Self, base_type>>> {
        return DerefView(std::ranges::ref_view(static_cast<const_like_t<Self, base_type>&>(self)));
    }

   public:
    using iterator = decltype(std::declval<DerefView<std::ranges::ref_view<base_type>>>().begin());
    using const_iterator =
        decltype(std::declval<DerefView<std::ranges::ref_view<const base_type>>>().cbegin());

    iterator       begin() { return range().begin(); }
    const_iterator begin() const { return range().cbegin(); }
    const_iterator cbegin() const { return range().cbegin(); }
    iterator       end() { return range().end(); }
    const_iterator end() const { return range().cend(); }
    const_iterator cend() const { return range().cend(); }

    using base_type::reserve;
    using base_type::clear;

    using base_type::empty;
    using base_type::size;

    template <typename... Args>
    T& emplace_back(Args&&... args)
        requires std::constructible_from<T, Args...>
    {
        return *base_type::emplace_back(std::make_unique<T>(std::forward<Args>(args)...));
    }

    template <typename... Args>
    T& emplace(const_iterator position, Args&&... args)
        requires std::constructible_from<T, Args...>
    {
        return *base_type::emplace(position.base(),
                                   std::make_unique<T>(std::forward<Args>(args)...));
    }

    void push_back(const T& data)
        requires std::copy_constructible<T>
    {
        base_type::push_back(std::make_unique<T>(data));
    }

    decltype(auto) operator[](this auto& self, std::size_t i) { return self.range()[i]; }
};
}  // namespace croplines
