#pragma once

#include <cstddef>
#include <filesystem>
#include <optional>
#include <stop_token>

#include <wx/cmdproc.h>

#include "core/DocumentData.hpp"
#include "core/Page.hpp"

namespace croplines {

class Document {
   public:
    constexpr static const char* VALID_EXTENSION[] = {".png",  ".jpg", ".jpeg", ".bmp",
                                                      ".tiff", ".tif", ".webp"};
    constexpr static const char* PROJECT_FILE_NAME = "croplines.json";

    bool Load(const std::filesystem::path& path);
    bool Save();
    bool Close();
    bool IsLoad() const { return m_data.has_value(); };

    const std::filesystem::path& GetPath() const { return cwd; }

    wxCommandProcessor* GetProcessor() const { return m_processor; }

    bool IsModified() const { return m_modified; }
    void SetModified(bool modified = true) { m_modified = modified; }
    void UpdateModified(bool modified = true) { m_modified |= modified; }

    size_t PagesSize() const { return m_data->pages.size(); };
    Page   LoadPage(size_t index);

    bool SaveAllCrops(std::stop_token = {});

    DocumentData&   GetData() { return m_data.value(); }
    DocumentConfig& GetConfig() { return GetData().config; }

   private:
    bool m_modified = false;

    std::optional<DocumentData> m_data;

    std::filesystem::path cwd;

    wxCommandProcessor* m_processor = new wxCommandProcessor();

    void InitializeEmptyProject();
};

}  // namespace croplines
