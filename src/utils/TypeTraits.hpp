#include <type_traits>
namespace croplines {
template <bool Const, typename T>
using may_be_const_t = std::conditional_t<Const, const T, T>;

template <typename T, typename U>
using const_like_t = may_be_const_t<std::is_const_v<std::remove_reference_t<T>>, U>;
}  // namespace croplines
