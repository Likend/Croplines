#pragma once

#include <filesystem>
#include <optional>
#include <set>
#include <stop_token>
#include <utility>
#include <vector>

#include <wx/wx.h>

#include "core/DocumentData.hpp"

namespace croplines {

class Document;

class Page {
   public:
    Page(Document& doc, PageData data) : m_doc(doc), m_pageData(std::move(data)) {}

    Document&                    GetDocument() const { return m_doc; }
    DocumentConfig&              GetConfig() const;
    const PageData&              GetData() const { return m_pageData; }
    const std::filesystem::path& GetImagePath() const { return GetData().path; }
    const std::set<int>&         GetCropLines() const { return GetData().crop_lines; }

    bool InsertLine(int line);
    bool EraseLine(int line);

    std::optional<int> SearchNearestLine(int searchPosition, int threshold) const;

   private:
    Document& m_doc;
    PageData  m_pageData;
};

class ImagePage {
   public:
    ~ImagePage() { m_image.Destroy(); }

    Page&    GetRef() const { return m_ref; }
    wxImage& GetImage() { return m_image; }

    std::vector<wxRect> CalculateSelectAreas(std::stop_token = {}) const;

    bool SaveCrops(const std::vector<wxRect>& selectAreas);

   private:
    friend class Document;

    ImagePage(Page& page) : m_ref(page) { LoadImageFromFile(); }

    Page&   m_ref;
    wxImage m_image;
    void    LoadImageFromFile() { m_image.LoadFile(wxString(GetRef().GetImagePath())); }
};
}  // namespace croplines
