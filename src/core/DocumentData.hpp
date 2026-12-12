#pragma once

#include <cstddef>
#include <filesystem>
#include <set>
#include <string>
#include <utility>

#include <cereal/cereal.hpp>
#include <cereal/details/helpers.hpp>
#include <cereal/types/set.hpp>
#include <cereal/types/vector.hpp>

#include "utils/BoxedVector.hpp"

namespace croplines {
struct DocumentConfig {
    constexpr static const char* DEFAULT_OUTPUT_DIR = "out";

    std::filesystem::path output_dir        = DEFAULT_OUTPUT_DIR;
    int                   border            = 10;
    int                   filter_noise_size = 8;

    template <class Archive>
    void serialize(Archive& archive) {
        archive(CEREAL_NVP(border));
        archive(CEREAL_NVP(filter_noise_size));
        archive(CEREAL_NVP(output_dir));
    }
};

struct PageData {
    std::filesystem::path path;
    std::set<int>         crop_lines;

    PageData() = default;
    PageData(std::filesystem::path path) : path(std::move(path)) {}

    template <class Archive>
    void serialize(Archive& archive) {
        archive(CEREAL_NVP(path));
        archive(CEREAL_NVP(crop_lines));
    }
};

class PageList : public BoxedVector<PageData> {
   public:
    PageList(size_t capacity = 0) { reserve(capacity); }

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
            ar(emplace_back());
        }
    }
};

struct DocumentData {
    DocumentConfig config;
    PageList       pages;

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
