#pragma once

#include <memory>
#include <optional>

#include <wx/event.h>
#include <wx/glcanvas.h>
#include <wx/scrolbar.h>
#include <wx/wx.h>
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
    Canvas(wxWindow* parent, wxWindowID id);
    ~Canvas() override;
    void  SetPage(Page& page);
    Page& GetPage() { return *m_page; }

    Document&           GetDocument() { return GetPage().GetDocument(); }
    wxCommandProcessor* GetProcessor() { return GetDocument().GetProcessor(); }

    void               Clear();
    [[nodiscard]] bool IsLoaded() const { return m_page != nullptr; }
    ImageScaleModel&   GetScaleModel() { return m_scaleModel.value(); }

    void ZoomIn();
    void ZoomOut();
    void ZoomFit();
    void Zoom(double scale);

   private:
    bool m_isDeleting    = false;
    bool m_isInitialized = false;

    bool                   m_isMouseCaptured = false;
    std::optional<wxPoint> m_mouseDragStartPosition;
    std::optional<wxPoint> m_mouseCurrentPosition;

    Page* m_page = nullptr;

    std::optional<ImageScaleModel> m_scaleModel;

    std::unique_ptr<wxGLContext> m_glContext;
    GLuint                       m_glTexture = 0;
    wxImage                      m_imageDst;
    bool                         m_isImageModified = false;

    wxScrollBar* m_hScrollBar = nullptr;
    wxScrollBar* m_vScrollBar = nullptr;

    int m_vscrollWidth = wxSystemSettings::GetMetric(wxSYS_VSCROLL_X, this);
    int m_hscrollWidth = wxSystemSettings::GetMetric(wxSYS_HSCROLL_Y, this);

   private:
    void LayoutScrollbars();
    void UpdateScrollbars();

    void InitGL();
    void UpdateProjection();

    void OnPaint(wxPaintEvent& event);
    void OnSize(wxSizeEvent& event);

    void OnMouseWheel(wxMouseEvent& event);
    void OnMouseLeftDown(wxMouseEvent& event);
    void OnMouseLeftUp(wxMouseEvent& event);
    void OnMouseLeftUp(wxMouseCaptureLostEvent& event);
    void OnMouseRightDown(wxMouseEvent& event);
    void OnMouseRightUp(wxMouseEvent& event);
    void OnMouseMotion(wxMouseEvent& event);

    void OnKeyDown(wxKeyEvent& event);
    void OnKeyUp(wxKeyEvent& event);

    void OnHScroll(wxScrollEvent& event);
    void OnVScroll(wxScrollEvent& event);

    void OnKillFocus(wxFocusEvent& event);

    wxDECLARE_EVENT_TABLE();
};
}  // namespace croplines
