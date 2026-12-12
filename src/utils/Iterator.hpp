#include <compare>
#include <concepts>
#include <iterator>
#include <type_traits>
#include <utility>

namespace croplines {
template <typename T>
concept transformed_iterator =
    std::input_iterator<T> &&  //
    std::input_iterator<typename T::base_iterator> &&
    std::same_as<typename std::iterator_traits<T>::iterator_category,
                 typename std::iterator_traits<typename T::base_iterator>::iterator_category> &&
    requires(T& t) {
        { t.base() } -> std::same_as<typename T::base_iterator&>;
    };

template <typename Derived, typename BaseIter, typename TransformToT>
    requires std::input_iterator<BaseIter>
class iterator_transform {
   protected:
    BaseIter current_it;

   public:
    using base_iterator           = BaseIter;
    using base_iterator_reference = typename std::iterator_traits<base_iterator>::reference;
    using iterator_category       = typename std::iterator_traits<base_iterator>::iterator_category;
    using difference_type         = typename std::iterator_traits<base_iterator>::difference_type;
    using value_type              = std::remove_reference_t<TransformToT>;
    using reference               = TransformToT;
    using pointer                 = std::add_pointer_t<TransformToT>;

    iterator_transform() = default;
    iterator_transform(base_iterator base_it) : current_it(std::move(base_it)) {}

    template <transformed_iterator I>
        requires std::convertible_to<typename I::base_iterator, base_iterator>
    iterator_transform(I&& other_it) : current_it(std::forward<I>(other_it).base()) {}

    Derived&  // NOLINT(misc-unconventional-assign-operator)
    operator=(this auto& self, base_iterator base_it) {
        self.current_it = std::move(base_it);
        return self;
    }

    template <transformed_iterator I>
        requires std::convertible_to<typename I::base_iterator, base_iterator>
    Derived&  // NOLINT(misc-unconventional-assign-operator)
    operator=(this auto& self, I&& other_it) {
        self.current_it = std::forward<I>(other_it).base();
        return self;
    }

    decltype(auto) base(this auto&& self) {
        return std::forward_like<decltype(self)>(self.current_it);
    }

    Derived& operator++(this auto& self)
        requires std::forward_iterator<base_iterator>
    {
        ++self.base();
        return self;
    }

    Derived operator++(this auto& self, int)
        requires std::forward_iterator<base_iterator>
    {
        Derived temp = self;
        ++self.base();
        return temp;
    }

    Derived& operator--(this auto& self)
        requires std::bidirectional_iterator<base_iterator>
    {
        --self.base();
        return self;
    }

    Derived operator--(this auto& self, int)
        requires std::bidirectional_iterator<base_iterator>
    {
        Derived temp = self;
        --self.base();
        return temp;
    }

    Derived& operator+=(this auto& self, const difference_type n)
        requires std::random_access_iterator<base_iterator>
    {
        self.base() += n;
        return self;
    }

    Derived operator+(this const auto& self, const difference_type n)
        requires std::random_access_iterator<base_iterator>
    {
        return {self.base() + n};
    }

    friend Derived operator+(const difference_type n, const iterator_transform& self)
        requires std::random_access_iterator<base_iterator>
    {
        return {n + self.base()};
    }

    Derived& operator-=(this auto& self, const difference_type n)
        requires std::random_access_iterator<base_iterator>
    {
        self.base() -= n;
        return self;
    }

    Derived operator-(this const auto& self, const difference_type n)
        requires std::random_access_iterator<base_iterator>
    {
        return {self.base() - n};
    }

    reference operator[](this auto&& self, const difference_type n)
        requires std::random_access_iterator<base_iterator>
    {
        return *(self + n);
    }

    template <transformed_iterator I>
        requires std::sized_sentinel_for<base_iterator, typename I::base_iterator>
    const difference_type operator-(this const auto& self, const I& other) {
        return self.base() - other.base();
    }

    template <transformed_iterator I>
        requires std::three_way_comparable_with<base_iterator, typename I::base_iterator>
    auto operator<=>(this const auto& self, const I& other) {
        return self.base() <=> other.base();
    }

    template <transformed_iterator I>
        requires std::totally_ordered_with<base_iterator, typename I::base_iterator>
    bool operator<(this const auto& self, const I& other) {
        return self.base() < other.base();
    }

    template <transformed_iterator I>
        requires std::totally_ordered_with<base_iterator, typename I::base_iterator>
    bool operator>(this const auto& self, const I& other) {
        return self.base() > other.base();
    }

    template <transformed_iterator I>
        requires std::totally_ordered_with<base_iterator, typename I::base_iterator>
    bool operator<=(this const auto& self, const I& other) {
        return self.base() <= other.base();
    }

    template <transformed_iterator I>
        requires std::totally_ordered_with<base_iterator, typename I::base_iterator>
    bool operator>=(this const auto& self, const I& other) {
        return self.base() >= other.base();
    }

    template <transformed_iterator I>
        requires std::equality_comparable_with<base_iterator, typename I::base_iterator>
    bool operator==(this const auto& self, const I& other) {
        return self.base() == other.base();
    }

    reference operator*(this auto&& self) { return Derived::do_transform(*self.base()); }
    pointer   operator->(this auto&& self) { return &self.operator*(); }
};
}  // namespace croplines
