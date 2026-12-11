#include <concepts>
#include <iterator>
#include <type_traits>
#include <utility>

namespace croplines {
template <typename Derived, typename BaseIter, typename TransformToT>
    requires std::input_iterator<BaseIter>
class iterator_transform {
   protected:
    BaseIter current_it;

   public:
    using base_iterator_reference = typename std::iterator_traits<BaseIter>::reference;
    using iterator_category       = typename std::iterator_traits<BaseIter>::iterator_category;
    using difference_type         = typename std::iterator_traits<BaseIter>::difference_type;
    using value_type              = std::remove_reference_t<TransformToT>;
    using reference               = TransformToT;
    using pointer                 = std::add_pointer_t<TransformToT>;

    iterator_transform() = default;
    iterator_transform(BaseIter base_it) : current_it(std::move(base_it)) {}

    template <typename I>
        requires requires(I& other_it) {
            { other_it.base() } -> std::convertible_to<BaseIter>;
        }
    iterator_transform(I&& other_it) : current_it(std::forward<I>(other_it).base()) {}

    Derived&  // NOLINT(misc-unconventional-assign-operator)
    operator=(this auto& self, BaseIter base_it) {
        self.current_it = std::move(base_it);
        return self;
    }

    template <typename I>
        requires requires(BaseIter& cur_it, I& other_it) {
            { cur_it = other_it.base() };
        }
    Derived&  // NOLINT(misc-unconventional-assign-operator)
    operator=(this auto& self, I&& other_it) {
        self.current_it = std::forward<I>(other_it).base();
        return self;
    }

    decltype(auto) base(this auto&& self) {
        return std::forward_like<decltype(self)>(self.current_it);
    }

    Derived& operator++(this auto& self)
        requires std::forward_iterator<BaseIter>
    {
        ++self.current_it;
        return self;
    }

    Derived operator++(this auto& self, int)
        requires std::forward_iterator<BaseIter>
    {
        Derived temp = self;
        ++self.current_it;
        return temp;
    }

    Derived& operator--(this auto& self)
        requires std::bidirectional_iterator<BaseIter>
    {
        --self.current_it;
        return self;
    }

    Derived operator--(this auto& self, int)
        requires std::bidirectional_iterator<BaseIter>
    {
        Derived temp = self;
        --self.current_it;
        return temp;
    }

    Derived& operator+=(this auto& self, const difference_type n)
        requires std::random_access_iterator<BaseIter>
    {
        self.current_it += n;
        return self;
    }

    Derived operator+(this const auto& self, const difference_type n)
        requires std::random_access_iterator<BaseIter>
    {
        return {self.current_it + n};
    }

    friend Derived operator+(const difference_type n, const iterator_transform& self)
        requires std::random_access_iterator<BaseIter>
    {
        return {n + self.current_it};
    }

    Derived& operator-=(this auto& self, const difference_type n)
        requires std::random_access_iterator<BaseIter>
    {
        self.current_it -= n;
        return self;
    }

    Derived operator-(this const auto& self, const difference_type n)
        requires std::random_access_iterator<BaseIter>
    {
        return {self.current_it - n};
    }

    reference operator[](this auto&& self, const difference_type n) { return *(self + n); }

    template <typename T>
    const difference_type operator-(this const auto& self, const T& other)
        requires requires(const T& other) {
            { other.current_it } -> std::same_as<const BaseIter&>;
        } && std::sized_sentinel_for<BaseIter, BaseIter>
    {
        return self.current_it - other.current_it;
    }

    template <typename T>
    auto operator<=>(this const auto& self, const T& other)
        requires requires(const T& other) {
            { other.current_it } -> std::same_as<const BaseIter&>;
        } && std::totally_ordered<BaseIter>
    {
        return self.current_it <=> other.current_it;
    }

    bool operator==(const Derived& other) const { return current_it == other.current_it; }
    bool operator!=(const Derived& other) const { return current_it != other.current_it; }

    reference operator*(this auto&& self) { return Derived::do_transform(*self.current_it); }
    pointer   operator->(this auto&& self) { return &self.operator*(); }
};
}  // namespace croplines
