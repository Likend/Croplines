#include "core/Document.hpp"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>

#include <cereal/archives/json.hpp>
#include <cereal/cereal.hpp>
#include <cereal_optional/optional_json.hpp>

#include "core/DocumentData.hpp"
#include "core/Page.hpp"
#include "utils/Compare.hpp"

using namespace croplines;
namespace fs = std::filesystem;

bool Document::Load(const fs::path& path) {
    m_cwd = path;

    if (!fs::exists(path)) return false;
    fs::current_path(path);

    const fs::path prj_path = path / PROJECT_FILE_NAME;
    if (fs::is_regular_file(prj_path)) {
        std::ifstream file(prj_path);
        DocumentData  data;

        cereal::JSONInputArchive archive(file);
        archive(cereal::make_nvp("prj", data));

        m_config = data.config;
        m_pages.reserve(data.pages.size());
        std::ranges::transform(data.pages, std::back_inserter(m_pages),
                               [this](PageData data) { return Page(*this, std::move(data)); });
        SetModified(false);
        return true;
    }
    // Initialize empty project
    auto extensionFilter = [](const fs::directory_entry& entry) {
        return entry.is_regular_file() &&
               std::ranges::find(VALID_EXTENSION, entry.path().extension().string()) !=
                   std::end(VALID_EXTENSION);
    };
    for (auto const& entry : fs::directory_iterator(m_cwd) | std::views::filter(extensionFilter)) {
        fs::path relativePath = fs::relative(entry.path(), m_cwd);
        PageData pageData{std::move(relativePath)};
        m_pages.emplace_back(*this, std::move(pageData));
    }

    // Sort pages
    auto pred = [](const Page& page) -> std::string { return page.GetImagePath().string(); };
    auto comp = [](std::string_view s1, std::string_view s2) { return NaturalCompare(s1, s2) < 0; };
    m_pages.sort(comp, pred);

    SetModified();
    return true;
}

bool Document::Save() {
    assert(IsLoaded() && "Project not loaded!");
    const fs::path prj_path = m_cwd / PROJECT_FILE_NAME;

    DocumentData data;
    data.config = GetConfig();
    data.pages.reserve(PagesSize());
    std::ranges::transform(m_pages, std::back_inserter(data.pages),
                           [](const Page& page) -> PageData { return page.GetData(); });

    std::ofstream             file(prj_path);
    cereal::JSONOutputArchive archive(file);
    archive(cereal::make_nvp("prj", data));
    m_modified = false;
    return true;
}

bool Document::Close() {
    assert(IsLoaded() && "Project not loaded!");
    m_modified = false;
    m_config   = {};
    m_processor->ClearCommands();
    m_pages.clear();
    m_cwd.clear();
    return true;
}

ImagePage Document::LoadImagePage(size_t index) {
    assert(index < PagesSize() && "indx out of range");
    return ImagePage{m_pages[index]};
}
