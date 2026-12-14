#include "core/Document.hpp"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <ranges>
#include <stop_token>
#include <string>
#include <string_view>
#include <utility>

#include <cereal/archives/json.hpp>
#include <cereal/cereal.hpp>

#include "core/DocumentData.hpp"
#include "core/Page.hpp"
#include "utils/Compare.hpp"

using namespace croplines;
namespace fs = std::filesystem;

bool Document::Load(const fs::path& path) {
    cwd = path;

    if (!fs::exists(path)) return false;
    fs::current_path(path);

    m_data.emplace();

    const fs::path prj_path = path / PROJECT_FILE_NAME;
    if (fs::exists(prj_path) && fs::is_regular_file(prj_path)) {
        std::ifstream file(prj_path);
        if (file) {
            cereal::JSONInputArchive archive(file);
            archive(cereal::make_nvp("prj", GetData()));
            m_modified = false;
            return true;
        }
    }
    InitializeEmptyProject();
    return true;
}

void Document::InitializeEmptyProject() {
    auto extensionFilter = [](const fs::directory_entry& entry) {
        return entry.is_regular_file() &&
               std::ranges::find(VALID_EXTENSION, entry.path().extension().string()) !=
                   std::end(VALID_EXTENSION);
    };
    for (auto const& entry : fs::directory_iterator(cwd) | std::views::filter(extensionFilter)) {
        fs::path relativePath = fs::relative(entry.path(), cwd);
        m_data->pages.emplace_back(std::move(relativePath));
    }

    // sort pages
    auto pred = [](const auto& page) { return page.path.filename().string(); };
    auto comp = [](std::string_view s1, std::string_view s2) { return NaturalCompare(s1, s2) < 0; };
    std::ranges::sort(m_data->pages, comp, pred);

    SetModified();
}

bool Document::Save() {
    assert(IsLoad() && "Project not loaded!");
    const fs::path prj_path = cwd / PROJECT_FILE_NAME;

    std::ofstream             file(prj_path);
    cereal::JSONOutputArchive archive(file);
    archive(cereal::make_nvp("prj", GetData()));
    m_modified = false;
    return true;
}

bool Document::Close() {
    assert(IsLoad() && "Project not loaded!");
    m_modified = false;
    m_data.reset();
    m_processor->ClearCommands();
    return true;
}

Page Document::LoadPage(size_t index) {
    assert(index < PagesSize() && "indx out of range");
    auto& pageData = m_data->pages[index];
    return Page{*this, pageData};
}

bool Document::SaveAllCrops(std::stop_token stopToken) {
    assert(IsLoad() && "Project not loaded!");
    bool success = true;
    for (size_t i = 0; i < PagesSize(); i++) {
        if (stopToken.stop_requested()) return false;
        Page page = LoadPage(i);
        success &= page.SaveCrops(page.CalculateSelectAreas(stopToken));
    }
    return success;
}
