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
    using value_type              = TransformToT;
    using reference               = TransformToT;
    using pointer                 = std::add_pointer_t<TransformToT>;

    iterator_transform() = default;
    iterator_transform(BaseIter base_it) : current_it(std::move(base_it)) {}

    decltype(auto) base(this auto&& self) { return self.current_it; }

    Derived& operator++(this auto&& self)
        requires std::forward_iterator<BaseIter>
    {
        ++self.current_it;
        return self;
    }

    Derived operator++(this auto&& self, int)
        requires std::forward_iterator<BaseIter>
    {
        Derived temp = self;
        ++self.current_it;
        return temp;
    }

    Derived& operator--(this auto&& self)
        requires std::bidirectional_iterator<BaseIter>
    {
        --self.current_it;
        return self;
    }

    Derived operator--(this auto&& self)
        requires std::bidirectional_iterator<BaseIter>
    {
        Derived temp = self;
        --self.current_it;
        return temp;
    }

    Derived& operator+=(this auto&& self, std::iter_difference_t<BaseIter> n)
        requires std::random_access_iterator<BaseIter>
    {
        self.current_it += n;
        return self;
    }

    Derived operator+(this auto&& self, std::iter_difference_t<BaseIter> n)
        requires std::random_access_iterator<BaseIter>
    {
        return {self.current_it + n};
    }

    Derived& operator-=(this auto&& self, std::iter_difference_t<BaseIter> n)
        requires std::random_access_iterator<BaseIter>
    {
        self.current_it -= n;
        return self;
    }

    Derived operator-(this auto&& self, std::iter_difference_t<BaseIter> n)
        requires std::random_access_iterator<BaseIter>
    {
        return {self.current_it - n};
    }

    reference operator[](this auto&& self, std::iter_difference_t<BaseIter> n) {
        return *(self + n);
    }

    bool operator==(const Derived& other) const { return current_it == other.current_it; }

    reference operator*(this auto&& self) { return self.do_transform(); }
    pointer   operator->(this auto&& self) { return &self.operator*(); }
};
}  // namespace croplines
