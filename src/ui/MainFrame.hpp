#pragma once

#include <cstddef>
#include <filesystem>
#include <limits>
#include <optional>

#include <wx/aui/framemanager.h>
#include <wx/wx.h>

#include "core/Document.hpp"
#include "core/ImageScaleModel.hpp"
#include "core/Page.hpp"
#include "ui/Canvas.hpp"
#include "ui/CommandController.hpp"
#include "ui/ConfigPanel.hpp"
#include "ui/ImageScaleController.hpp"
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

    MenuBar*     m_menuBar = new MenuBar{};
    ToolBar*     m_toolBar;
    wxStatusBar* m_statusBar;
    Canvas*      m_canvas;
    wxListBox*   m_pageListPanel;
    ConfigPanel* m_configPanel;

    std::size_t              m_currentPageIdx = std::numeric_limits<std::size_t>::max();
    Document                 m_doc;
    std::optional<ImagePage> m_currentPage;
    ImageScaleModel          m_scaleModel;
    ImageScaleController     m_scaleController{m_scaleModel};
    CommandController        m_commandController{m_doc};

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
    void SyncUIConfigPanel();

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
    void OnChnageCfgFilerPixSize(wxCommandEvent& event);
    void OnChangeCfgBorder(wxCommandEvent& event);

    // Update ui
    void OnUpdateUndo(wxUpdateUIEvent&);
    void OnUpdateRedo(wxUpdateUIEvent&);
    void OnUpdateSave(wxUpdateUIEvent&);

    wxDECLARE_EVENT_TABLE();
};
}  // namespace croplines
