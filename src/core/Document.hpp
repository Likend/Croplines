#pragma once

#include <cstddef>
#include <filesystem>

#include <wx/cmdproc.h>

#include "core/DocumentData.hpp"
#include "core/Page.hpp"
#include "utils/BoxedVector.hpp"

namespace croplines {

class Document {
   public:
    constexpr static const char* VALID_EXTENSION[] = {".png",  ".jpg", ".jpeg", ".bmp",
                                                      ".tiff", ".tif", ".webp"};
    constexpr static const char* PROJECT_FILE_NAME = "croplines.json";

    bool Load(const std::filesystem::path& path);
    bool Save();
    bool Close();
    bool IsLoaded() const { return !m_pages.empty(); };

   public:
    const std::filesystem::path& GetPath() const { return m_cwd; }
    wxCommandProcessor*          GetProcessor() const { return m_processor; }

    bool IsModified() const { return m_modified; }
    void SetModified(bool modified = true) { m_modified = modified; }
    void UpdateModified(bool modified = true) { m_modified |= modified; }

    const BoxedVector<Page>& GetPages() const { return m_pages; }
    size_t                   PagesSize() const { return m_pages.size(); };
    ImagePage                LoadImagePage(size_t index);

    DocumentConfig& GetConfig() { return m_config; }

   private:
    DocumentConfig        m_config;
    BoxedVector<Page>     m_pages;
    std::filesystem::path m_cwd;
    bool                  m_modified  = false;
    wxCommandProcessor*   m_processor = new wxCommandProcessor();
};

}  // namespace croplines
