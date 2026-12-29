#include "ui/ConfigPanel.hpp"

#include <wx/chartype.h>
#include <wx/event.h>
#include <wx/notebook.h>
#include <wx/wx.h>

#include "core/CommandController.hpp"
#include "core/Commands.hpp"
#include "core/DocumentData.hpp"
#include "ui/Defs.hpp"

using namespace croplines;

ConfigPanel::ConfigPanel(wxWindow* parent, wxWindowID id, DocumentConfig& config,
                         CommandController& commandController)
    : wxNotebook(parent, id), m_config(config), m_cmdController(commandController) {
    m_processPage->SetSizerAndFit(new wxBoxSizer{wxVERTICAL});
    m_processPage->GetSizer()->Add(m_sliderPixFilter, 0, wxEXPAND, 5);
    m_outputPage->SetSizerAndFit(new wxBoxSizer{wxVERTICAL});
    m_outputPage->GetSizer()->Add(m_sliderBorder, 0, wxEXPAND, 5);

    AddPage(m_processPage, wxT("处理"));
    AddPage(m_outputPage, wxT("输出"));

    m_cmdController.Bind(wxEVT_COMMAND, [this](CommandEvent& event) {
        if (dynamic_cast<const ChangeConfigCommand*>(&event.GetCommand())) {
            SyncUI();
        }
        event.Skip();
    });
}

void ConfigPanel::SyncUI() {
    m_sliderBorder->SetValue(m_config.border);
    m_sliderPixFilter->SetValue(m_config.filter_noise_size);
}

void ConfigPanel::OnSliderEvent(wxCommandEvent& event) {
    auto SubmitModify = [this, &event](int& target, const wxString& name) {
        m_cmdController.Submit<ChangeConfigCommand>(true, event.GetId(), target, event.GetInt(),
                                                    name);
    };

    switch (event.GetId()) {
        case sliderID_cfg_BORDER:
            SubmitModify(m_config.border, wxT("修改空白边距"));
            return;
        case sliderID_cfg_PIX_FILTER:
            SubmitModify(m_config.filter_noise_size, wxT("修改忽略斑点直径"));
            return;
    }
}

// clang-format off
wxBEGIN_EVENT_TABLE(ConfigPanel, wxNotebook)
    EVT_SLIDER(wxID_ANY, ConfigPanel::OnSliderEvent)
wxEND_EVENT_TABLE();
