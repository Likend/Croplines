#pragma once

#include <wx/notebook.h>
#include <wx/panel.h>
#include <wx/wx.h>

#include "core/CommandController.hpp"
#include "core/DocumentData.hpp"
#include "ui/components/SliderWithSpin.hpp"
#include "ui/Defs.hpp"

namespace croplines {
class ConfigPanel : public wxNotebook {
   public:
    ConfigPanel(wxWindow* parent, wxWindowID id, DocumentConfig& config,
                CommandController& commandController);

    void SyncUI();

   private:
    DocumentConfig&    m_config;
    CommandController& m_cmdController;

    wxPanel* m_processPage = new wxPanel{this, wxID_ANY};
    wxPanel* m_outputPage  = new wxPanel{this, wxID_ANY};

    SliderWithSpin* m_sliderPixFilter =
        new SliderWithSpin{m_processPage, sliderID_cfg_PIX_FILTER, wxT("忽略斑点直径"), 8, 0, 50};
    SliderWithSpin* m_sliderBorder =
        new SliderWithSpin{m_outputPage, sliderID_cfg_BORDER, wxT("空白边距"), 10, 0, 100};

    void OnSliderEvent(wxCommandEvent&);

    wxDECLARE_EVENT_TABLE();
};
}  // namespace croplines
