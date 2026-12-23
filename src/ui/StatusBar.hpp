#pragma once

#include <wx/wx.h>

#include "core/ImageScaleController.hpp"
#include "core/ImageScaleModel.hpp"

namespace croplines {
class StatusBar : public wxStatusBar {
   public:
    StatusBar(wxWindow* parent, wxWindowID id, ImageScaleController& controller);

   private:
    wxStaticText*         m_zoomLabel;
    wxSlider*             m_zoomSlider;
    ImageScaleController& m_scaleController;

    const ImageScaleModel& GetScaleModel() { return m_scaleController.GetModel(); }

    void LayoutFields();

    void OnSize(wxSizeEvent&);
    void OnSliderChaned(wxCommandEvent&);
    void OnScaleUpdate(ImageScaleUpdateEvent&);

    wxDECLARE_EVENT_TABLE();
};
}  // namespace croplines
