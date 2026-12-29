#pragma once

#include <cstddef>
#include <filesystem>
#include <limits>
#include <optional>

#include <wx/aui/framemanager.h>
#include <wx/wx.h>

#include "core/CommandController.hpp"
#include "core/Document.hpp"
#include "core/ImageScaleController.hpp"
#include "core/ImageScaleModel.hpp"
#include "core/Page.hpp"
#include "ui/Canvas.hpp"
#include "ui/ConfigPanel.hpp"
#include "ui/Defs.hpp"
#include "ui/MenuBar.hpp"
#include "ui/ToolBar.hpp"

namespace croplines {
class MainFrame final : public wxFrame {
   public:
    MainFrame(wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos,
              const wxSize& size);
    ~MainFrame() override { m_mgr.UnInit(); }

   private:
    wxAuiManager m_mgr;

    std::size_t              m_currentPageIdx = std::numeric_limits<std::size_t>::max();
    Document                 m_doc;
    std::optional<ImagePage> m_currentPage;
    ImageScaleModel          m_scaleModel;
    ImageScaleController     m_scaleController{m_scaleModel};
    CommandController        m_commandController{m_doc};

    MenuBar* m_menuBar     = new MenuBar{};
    ToolBar* m_toolBar     = new ToolBar{this, wxID_ANY};
    wxPanel* m_canvasPanel = new wxPanel{this, wxID_ANY};
    Canvas*  m_canvas = new Canvas{m_canvasPanel, wxID_ANY, m_scaleController, m_commandController};
    wxListBox* m_pageListPanel = new wxListBox{
        this, panelID_PAGE_LIST, wxDefaultPosition, wxDefaultSize, 0, nullptr, wxLB_NEEDED_SB};
    ConfigPanel* m_configPanel =
        new ConfigPanel{this, wxID_ANY, m_doc.GetConfig(), m_commandController};

    bool Load(const std::filesystem::path& path);
    bool Save();
    bool Close();
    bool IsLoaded() const { return m_doc.IsLoaded(); }

    std::size_t GetCurrentPage() const { return m_currentPageIdx; }
    void        SetCurrentPage(std::size_t);

    const ImageScaleModel& GetScaleModel() { return m_scaleModel; }
    template <typename Fn>
        requires std::is_invocable_v<Fn, ImageScaleModel&>
    void UpdateScaleModel(Fn fn) {
        if (IsLoaded()) m_scaleController.UpdateModel(fn);
    }

    void SyncUIPageListPanel();
    void SyncUIConfigPanel() { m_configPanel->SyncUI(); }

    void OnPrevPage(wxCommandEvent&) { SetCurrentPage(GetCurrentPage() - 1); }
    void OnNextPage(wxCommandEvent&) { SetCurrentPage(GetCurrentPage() + 1); }
    void OnSave(wxCommandEvent&) { Save(); }
    void OnLoad(wxCommandEvent&);
    void OnUndo(wxCommandEvent&);
    void OnRedo(wxCommandEvent&);
    void OnZoomIn(wxCommandEvent&);
    void OnZoomOut(wxCommandEvent&);
    void OnZoomFit(wxCommandEvent&);
    void OnZoom100(wxCommandEvent&);
    void OnCropCurrPage(wxCommandEvent&);
    void OnCropAllPage(wxCommandEvent&);
    void OnClose(wxCommandEvent&) { Close(); }
    void OnExit(wxCloseEvent&);
    void OnExit(wxCommandEvent&) { Close(); }
    void OnAbout(wxCommandEvent&);
    void OnClickListBox(wxCommandEvent&);

    // Update ui
    void OnUpdateUndo(wxUpdateUIEvent&);
    void OnUpdateRedo(wxUpdateUIEvent&);
    void OnUpdateSave(wxUpdateUIEvent&);

    wxDECLARE_EVENT_TABLE();
};
}  // namespace croplines
