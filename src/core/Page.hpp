#pragma once

#include <filesystem>
#include <optional>
#include <set>
#include <stop_token>
#include <vector>

#include <wx/wx.h>

#include "core/DocumentData.hpp"

namespace croplines {

class Document;

class Page {
   public:
    ~Page() { m_image.Destroy(); }

    Document&                    GetDocument() const { return m_doc; }
    DocumentConfig&              GetConfig() const;
    const std::filesystem::path& GetImagePath() const { return m_pageData.path; }
    const std::set<int>&         GetCropLines() const { return m_pageData.crop_lines; }
    wxImage&                     GetImage() { return m_image; }

    bool InsertLine(int line);
    bool EraseLine(int line);

    std::optional<int>  SearchNearestLine(int searchPosition, int threshold) const;
    std::vector<wxRect> CalculateSelectAreas(std::stop_token = {}) const;

    bool SaveCrops(const std::vector<wxRect>& selectAreas);

   private:
    friend class Document;

    Page(Document& doc, PageData& data) : m_doc(doc), m_pageData(data) { LoadImageFromFile(); }

    Document& m_doc;
    PageData& m_pageData;

    wxImage m_image;
    void    LoadImageFromFile() { m_image.LoadFile(wxString(GetImagePath())); }
};
}  // namespace croplines
