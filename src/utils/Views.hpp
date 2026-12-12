#pragma once

#include <array>
#include <concepts>
#include <cstddef>
#include <functional>
#include <iterator>
#include <ranges>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>

#include "utils/TypeTraits.hpp"

namespace croplines {
namespace detail {
template <typename Fn, std::size_t I>
using invoke_result_of_index_t = std::invoke_result_t<decltype(&Fn::template operator()<I>), Fn>;

template <std::size_t... Is, typename Fn>
    requires(sizeof...(Is) > 0) &&
            (std::same_as<invoke_result_of_index_t<Fn, 0>, invoke_result_of_index_t<Fn, Is>> && ...)
constexpr decltype(auto) indexed_dispatch(std::index_sequence<Is...>, Fn fn, std::size_t i) {
    using Res  = invoke_result_of_index_t<Fn, 0>;
    using FPtr = Res (Fn::*)() const;

    // An array of said memfun pointers, each for one known index
    const std::array<FPtr, sizeof...(Is)> fptrs = {&Fn::template operator()<Is>...};
    // Invoke the correct pointer
    return (fn.*(fptrs[i]))();
}

template <std::size_t I, typename Fn>
constexpr decltype(auto) indexed_dispatch(Fn fn, std::size_t i) {
    return indexed_dispatch(std::make_index_sequence<I>{}, fn, i);
}

template <typename... Rs>
using concat_reference_t = std::common_reference_t<std::ranges::range_reference_t<Rs>...>;

template <typename... Rs>
using concat_value_t = std::common_type_t<std::ranges::range_value_t<Rs>...>;

template <typename... Rs>
using concat_rvalue_reference_t =
    std::common_reference_t<std::ranges::range_rvalue_reference_t<Rs>...>;

template <typename Ref, typename RRef, typename It>
concept concat_indirectly_readable_impl = requires(const It it) {
    { *it } -> std::convertible_to<Ref>;
    { std::ranges::iter_move(it) } -> std::convertible_to<RRef>;
};

template <typename... Rs>
concept concat_indirectly_readble =
    std::common_reference_with<concat_reference_t<Rs...>&&, concat_value_t<Rs...>&&> &&
    std::common_reference_with<concat_reference_t<Rs...>&&, concat_rvalue_reference_t<Rs...>&&> &&
    std::common_reference_with<concat_rvalue_reference_t<Rs...>&&, concat_value_t<Rs...> const&> &&
    (concat_indirectly_readable_impl<concat_reference_t<Rs...>, concat_rvalue_reference_t<Rs...>,
                                     std::ranges::iterator_t<Rs>> &&
     ...);
}  // namespace detail

// Alternative to C++26 std::ranges::concat_view
template <std::ranges::input_range... Views>
    requires(std::ranges::view<Views> && ...) && (sizeof...(Views) > 0) &&
            detail::concat_indirectly_readble<Views...>
class concat_view : public std::ranges::view_interface<concat_view<Views...>> {
    using Tuple = std::tuple<Views...>;

    // variant:       std::variant<&Views..., monostate>;
    // const-variant: std::variant<&const Views..., monostate>;
    template <bool Const>
    using Variant = std::variant<std::reference_wrapper<may_be_const_t<Const, Views>>...>;
    template <bool Const>
    using VariantIt = std::variant<                //
        std::conditional_t<                        //
            Const,                                 //
            std::ranges::const_iterator_t<Views>,  //
            std::ranges::iterator_t<Views>         //
            >...,                                  //
        std::monostate>;

    Tuple views;

   public:
    template <std::size_t I>
    constexpr decltype(auto) get(this auto&& self) {
        return std::get<I>(self.views);
    }

    constexpr concat_view(Views... views) : views(views...) {}

   private:
    template <bool Const>
    class iterator_impl {
        friend class concat_view;

        may_be_const_t<Const, concat_view>* base_view = nullptr;

        VariantIt<Const> it = std::monostate{};

       public:
        constexpr iterator_impl()                     = default;
        constexpr iterator_impl(const iterator_impl&) = default;

       private:
        constexpr iterator_impl(may_be_const_t<Const, concat_view>& base, VariantIt<Const> it)
            : base_view(&base), it(it) {}

        template <typename Fn>
        constexpr decltype(auto) indexed_dispatch(Fn fn) const {
            return indexed_dispatch(fn, index());
        }

        template <typename Fn>
        constexpr decltype(auto) indexed_dispatch(Fn fn, std::size_t index) const {
            return detail::indexed_dispatch(std::index_sequence_for<Views...>(), fn, index);
        }

        constexpr void consume_end() {
            while (index() != sizeof...(Views) - 1 && indexed_dispatch([this]<std::size_t I>() {
                       return std::get<I>(it) == base_view->template get<I>().end();
                   })) {
                indexed_dispatch(
                    [this]<std::size_t I>() {
                        it.template emplace<I>(base_view->template get<I>().begin());
                    },
                    index() + 1);
            }
        }

       public:
        constexpr std::size_t index() const { return it.index(); }

        // Iterator traits
        using value_type        = detail::concat_value_t<Views...>;
        using reference         = detail::concat_reference_t<may_be_const_t<Const, Views>...>;
        using pointer           = std::add_pointer_t<reference>;
        using difference_type   = std::ptrdiff_t;
        using iterator_category = std::forward_iterator_tag;

        constexpr reference operator*() const {
            return indexed_dispatch(
                [this]<std::size_t I>() -> reference { return *std::get<I>(it); });
        }

        constexpr pointer operator->() const { return &operator*(); }

        constexpr iterator_impl& operator++() {
            indexed_dispatch([this]<std::size_t I>() { std::get<I>(it)++; });
            consume_end();
            return *this;
        }

        constexpr iterator_impl operator++(int) {
            iterator_impl temp = *this;
            ++(*this);
            return temp;
        }

        constexpr bool operator==(this const iterator_impl& self, const iterator_impl& other) {
            return self.index() == other.index() &&
                   self.indexed_dispatch([&self, &other]<std::size_t I>() {
                       return std::get<I>(self.it) == std::get<I>(other.it);
                   });
        }
    };

   public:
    using iterator       = iterator_impl<false>;
    using const_iterator = iterator_impl<true>;

    template <typename Self>
    constexpr auto begin(this Self&& self) {  // NOLINT(cppcoreguidelines-missing-std-forward)
        constexpr bool Const = std::is_const_v<std::remove_reference_t<Self>>;

        auto it = iterator_impl<Const>{
            self, VariantIt<Const>{std::in_place_index_t<0>{}, self.template get<0>().begin()}};
        it.consume_end();
        return it;
    }

    template <typename Self>
    constexpr auto end(this Self&& self) {  // NOLINT(cppcoreguidelines-missing-std-forward)
        constexpr bool        Const = std::is_const_v<std::remove_reference_t<Self>>;
        constexpr std::size_t last  = sizeof...(Views) - 1;
        return iterator_impl<Const>{
            self, VariantIt<Const>{std::in_place_index_t<last>{}, self.template get<last>().end()}};
    }
};

template <class... R>
concat_view(R&&...) -> concat_view<std::ranges::views::all_t<R>...>;

namespace views {
namespace detail {
struct concat_impl {
    template <std::ranges::viewable_range... Rg>
    constexpr auto operator()(Rg&&... rg) const {
        return concat_view{std::forward<Rg>(rg)...};
    }

    template <std::ranges::input_range Rg>
    constexpr auto operator()(Rg&& rg) const {
        return std::ranges::views::all(std::forward<Rg>(rg));
    }
};
}  // namespace detail

inline constexpr detail::concat_impl concat{};
}  // namespace views

namespace detail {
struct deref {
    template <class Ptr>
    constexpr decltype(auto) operator()(Ptr&& p) const noexcept(noexcept(*std::forward<Ptr>(p))) {
        return *std::forward<Ptr>(p);
    }
};
}  // namespace detail

template <std::ranges::input_range Range>
class DerefView : public std::ranges::transform_view<Range, detail::deref> {
   private:
    using base_type = std::ranges::transform_view<Range, detail::deref>;

   public:
    DerefView()
        requires std::default_initializable<Range>
    = default;

    constexpr DerefView(Range base) : base_type(std::move(base), detail::deref{}) {}
};

template <typename Range>
DerefView(Range&&) -> DerefView<std::views::all_t<Range>>;

namespace views {
namespace detail {
struct Deref : std::ranges::range_adaptor_closure<Deref> {
    template <std::ranges::viewable_range Range>
    constexpr auto operator()(Range&& r) const {
        return DerefView(std::forward<Range>(r));
    }
};
}  // namespace detail
constexpr detail::Deref deref{};
}  // namespace views
}  // namespace croplines
