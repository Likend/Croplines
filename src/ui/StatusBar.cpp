#include "ui/StatusBar.hpp"

#include <wx/event.h>
#include <wx/gdicmn.h>
#include <wx/osx/statusbr.h>

using namespace croplines;

StatusBar::StatusBar(wxWindow* parent, wxWindowID id) : wxStatusBar(parent, id) {
    // Define fields: Field 0 for status text, Field 1 for zoom label and for slider
    static const int widths[] = {-1, 60, 150};
    SetFieldsCount(3, widths);

    // Create controls as children of the status bar
    m_zoomLabel =
        new wxStaticText(this, wxID_ANY, "100%", wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
    m_zoomSlider = new wxSlider(this, wxID_ANY, 100, 10, 400);  // 10% to 400%, default 100%
}

void StatusBar::OnSize(wxSizeEvent& event) {
    wxRect labelRect;
    if (GetFieldRect(1, labelRect)) {
        int offsetY = (labelRect.height - m_zoomLabel->GetBestSize().GetHeight()) / 2;
        m_zoomLabel->SetSize(labelRect.x + 2, labelRect.y + offsetY, labelRect.GetWidth() - 4,
                             labelRect.GetHeight());
        std::cout << "LabelRect height=" << labelRect.GetHeight() << std::endl;
    }
    wxRect sliderRect;
    if (GetFieldRect(2, sliderRect)) {
        m_zoomSlider->SetSize(sliderRect.x + 2, sliderRect.y - 1, sliderRect.GetWidth() - 4,
                              sliderRect.GetHeight() - 2);
    }
    event.Skip();
}

// clang-format off
wxBEGIN_EVENT_TABLE(StatusBar, wxStatusBar)
    EVT_SIZE(StatusBar::OnSize)
wxEND_EVENT_TABLE();
