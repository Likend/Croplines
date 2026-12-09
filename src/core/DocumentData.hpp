#pragma once

#include <cstddef>
#include <filesystem>
#include <memory>
#include <ranges>
#include <set>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include <cereal/cereal.hpp>
#include <cereal/details/helpers.hpp>
#include <cereal/types/set.hpp>
#include <cereal/types/vector.hpp>

namespace croplines {
struct DocumentConfig {
    constexpr static const char* DEFAULT_OUTPUT_DIR = "out";

    std::filesystem::path output_dir        = DEFAULT_OUTPUT_DIR;
    int                   border            = 10;
    int                   filter_noise_size = 8;

    template <class Archive>
    void serialize(Archive& archive) {
        archive(cereal::make_nvp("border", border));
        archive(cereal::make_nvp("filter_noise_size", filter_noise_size));
        archive(cereal::make_nvp("output_dir", output_dir));
    }
};

struct PageData {
    std::filesystem::path path;
    std::set<int>         crop_lines;

    PageData() = default;
    PageData(std::filesystem::path path) : path(std::move(path)) {}

    template <class Archive>
    void serialize(Archive& archive) {
        archive(cereal::make_nvp("image_path", path));
        archive(cereal::make_nvp("crop_lines", crop_lines));
    }
};

namespace detail {
struct deref_range {
    template <class Range>
    auto operator()(Range& r) const {
        return r | std::views::transform([](auto& p) -> decltype(auto) { return *p; });
    }
};
}  // namespace detail

class PageDataList : private std::vector<std::unique_ptr<PageData>> {
   private:
    using base_type = std::vector<std::unique_ptr<PageData>>;

   public:
    PageDataList(size_t capacity = 0) { reserve(capacity); }

   private:
    template <bool Const, typename T>
    using may_be_const_t = std::conditional_t<Const, const T, T>;

    template <bool Const>
    using range_t = std::invoke_result_t<detail::deref_range, may_be_const_t<Const, base_type>&>;
    template <bool Const>
    static auto range_impl(may_be_const_t<Const, PageDataList>& self) {
        return detail::deref_range()(static_cast<may_be_const_t<Const, base_type>&>(self));
    }

    range_t<false> range() { return range_impl<false>(*this); }
    range_t<true>  range() const { return range_impl<true>(*this); }

    using iterator       = decltype(std::declval<range_t<false>>().begin());
    using const_iterator = decltype(std::declval<range_t<true>>().cbegin());

   public:
    iterator       begin() { return range().begin(); }
    const_iterator begin() const { return range().cbegin(); }
    const_iterator cbegin() const { return range().cbegin(); }
    iterator       end() { return range().end(); }
    const_iterator end() const { return range().cend(); }
    const_iterator cend() const { return range().cend(); }

    bool        empty() const { return base_type::empty(); }
    std::size_t size() const { return base_type::size(); }

    void push_back(std::unique_ptr<PageData> ptr) { base_type::push_back(std::move(ptr)); }
    template <typename... ArgsT>
    PageData& emplace_back(ArgsT&&... args) {
        return *base_type::emplace_back(std::make_unique<PageData>(std::forward<ArgsT>(args)...));
    }
    template <typename... ArgsT>
    PageData& emplace(const_iterator position, ArgsT&&... args) {
        return *base_type::emplace(position.base(),
                                   std::make_unique<PageData>(std::forward<ArgsT>(args)...));
    }

    PageData&       operator[](size_t i) { return *base_type::operator[](i); }
    const PageData& operator[](size_t i) const { return *base_type::operator[](i); }

    template <class Archive>
    void save(Archive& ar) const {
        ar(cereal::make_size_tag(size()));
        for (const auto& p : *this) {
            ar(p);
        }
    }

    template <class Archive>
    void load(Archive& ar) {
        cereal::size_type size;
        ar(cereal::make_size_tag(size));
        clear();
        reserve(size);
        for (size_t i = 0; i < size; ++i) {
            auto p = std::make_unique<PageData>();
            ar(*p);
            push_back(std::move(p));
        }
    }
};

struct DocumentData {
    DocumentConfig config;
    PageDataList   pages;

    template <class Archive>
    void serialize(Archive& ar) {
        ar(CEREAL_NVP(config));
        ar(CEREAL_NVP(pages));
    }
};
}  // namespace croplines

// Add support for cereal serializing std::filesystem::path
namespace std::filesystem {
template <class Archive>
inline void load_minimal(const Archive&, std::filesystem::path& path, const std::string& name) {
    path = name;
}

template <class Archive>
inline std::string save_minimal(const Archive&, const std::filesystem::path& path) {
    return path.string();
}
}  // namespace std::filesystem
