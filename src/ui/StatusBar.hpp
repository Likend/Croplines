#pragma once

#include <wx/wx.h>

namespace croplines {
class StatusBar : public wxStatusBar {
   public:
    StatusBar(wxWindow* parent, wxWindowID id = wxID_ANY);

   private:
    wxStaticText* m_zoomLabel;
    wxSlider*     m_zoomSlider;

    void OnSize(wxSizeEvent&);

    wxDECLARE_EVENT_TABLE();
};
}  // namespace croplines
