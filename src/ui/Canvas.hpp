#pragma once

#include <optional>
#include <stop_token>
#include <vector>

#include <wx/event.h>
#include <wx/glcanvas.h>
#include <wx/scrolbar.h>
#include <wx/vector.h>
#include <wx/wx.h>

#include "ui/ImageScaleController.hpp"
// include wx before gl
#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

#include "core/Document.hpp"
#include "core/ImageScaleModel.hpp"
#include "core/Page.hpp"

namespace croplines {
class Canvas : public wxGLCanvas {
   public:
    Canvas(wxWindow* parent, wxWindowID id, ImageScaleController& controller);
    ~Canvas() override;
    void       SetPage(ImagePage& page);
    ImagePage& GetPage() { return *m_page; }

    wxSize GetContentSize() const;

    Document&           GetDocument() { return GetPage().GetRef().GetDocument(); }
    wxCommandProcessor* GetProcessor() { return GetDocument().GetProcessor(); }

    void Clear();
    bool IsLoaded() const { return m_page != nullptr; }

   private:
    ImageScaleController& m_scaleController;

    bool               m_isDeleting = false;
    std::optional<int> m_deletingLine;

    bool                   m_isMouseCaptured = false;
    std::optional<wxPoint> m_mouseDragStartPosition;
    std::optional<wxPoint> m_mouseCurrentPosition;

    ImagePage* m_page = nullptr;

    wxGLContext m_glContext{this};
    GLuint      m_glTexture = 0;
    wxImage     m_imageDst;
    bool        m_isImageModified = false;

    wxScrollBar* m_hScrollBar;
    wxScrollBar* m_vScrollBar;

    const int m_vscrollWidth  = wxSystemSettings::GetMetric(wxSYS_VSCROLL_X, this);
    const int m_hscrollHeight = wxSystemSettings::GetMetric(wxSYS_HSCROLL_Y, this);

    const ImageScaleModel& GetScaleModel() { return m_scaleController.GetModel(); }
    template <typename Fn>
        requires std::is_invocable_v<Fn, ImageScaleModel&>
    void UpdateScaleModel(Fn fn) const {
        m_scaleController.UpdateModel(fn);
    }

    void LayoutScrollbars();
    void UpdateScrollbars();

    void InitGL();
    void UpdateSize();
    void Paint();
    void PaintHorizonLine(int width, double y);

    void SetDeleting(bool isDeleting);
    void SetDeletingLine(int mousePositionY);

    std::vector<wxRect>        m_selectAreas;
    std::stop_source           m_selectAreasStopSource;
    void                       ClearSelectArea() { m_selectAreas.clear(); }
    void                       UpdateSelectArea();
    void                       StopUpdateSelectArea();
    const std::vector<wxRect>& GetSelectAreas() { return m_selectAreas; }

    void OnPaint(wxPaintEvent&) { Paint(); };
    void OnSize(wxSizeEvent&) { UpdateSize(); };
    void OnScaleUpdate(ImageScaleUpdateEvent&) {
        UpdateScrollbars();
        Paint();
    };

    void OnMouseWheel(wxMouseEvent&);
    void OnMouseLeftDown(wxMouseEvent&);
    void OnMouseLeftUp(wxMouseEvent&);
    void OnMouseLeftUp(wxMouseCaptureLostEvent&);
    void OnMouseRightDown(wxMouseEvent&);
    void OnMouseRightUp(wxMouseEvent&);
    void OnMouseMotion(wxMouseEvent&);
    void OnMouseLeave(wxMouseEvent&);

    void OnKeyDown(wxKeyEvent&);
    void OnKeyUp(wxKeyEvent&);

    void OnHScroll(wxScrollEvent&);
    void OnVScroll(wxScrollEvent&);

    void OnKillFocus(wxFocusEvent&);

    wxDECLARE_EVENT_TABLE();
};
}  // namespace croplines
