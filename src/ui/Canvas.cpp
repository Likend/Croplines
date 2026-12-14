#include "ui/Canvas.hpp"

#include <cmath>
#include <optional>
#include <stop_token>
#include <thread>
#include <utility>
#include <vector>

#include <wx/gdicmn.h>
#include <wx/glcanvas.h>
#include <wx/scrolbar.h>
#include <wx/wx.h>
#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

#include "core/ImageScaleModel.hpp"
#include "core/Page.hpp"
#include "utils/Views.hpp"

using namespace croplines;

namespace {
enum {
    scrollbarID_H = 2000,
    scrollbarID_V,
};
}

Canvas::Canvas(wxWindow* parent, wxWindowID id)
    : wxGLCanvas(parent, id, nullptr, wxDefaultPosition, wxDefaultSize,
                 /*style=*/wxFULL_REPAINT_ON_RESIZE),
      m_hScrollBar(
          new wxScrollBar(this, scrollbarID_H, wxDefaultPosition, wxDefaultSize, wxSB_HORIZONTAL)),
      m_vScrollBar(
          new wxScrollBar(this, scrollbarID_V, wxDefaultPosition, wxDefaultSize, wxSB_VERTICAL)) {
    LayoutScrollbars();
    UpdateScrollbars();
    InitGL();
}

Canvas::~Canvas() {
    if (m_glTexture) glDeleteTextures(1, &m_glTexture);
}

static void SetTextrue(GLuint texture, void* pixels, int width, int height) {
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);  // 解决 glTexImage2D 崩溃问题
    glTexImage2D(GL_TEXTURE_2D, 0, 3, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels);
}

void Canvas::SetPage(ImagePage& page) {
    wxImage img = page.GetImage();
    if (!img.IsOk()) return;

    if (IsLoaded()) {
        GetScaleModel().OnImageResize(img.GetSize());
    } else {
        m_scaleModel = ImageScaleModel{img.GetSize(), GetContentSize()};
    }
    m_page = &page;
    ClearSelectArea();
    UpdateSelectArea();

    SetCurrent(m_glContext);
    if (m_glTexture) glDeleteTextures(1, &m_glTexture);
    glGenTextures(1, &m_glTexture);
    SetTextrue(m_glTexture, img.GetData(), img.GetWidth(), img.GetHeight());
    Paint();
}

wxSize Canvas::GetContentSize() const {
    return GetClientSize() - wxSize{m_vscrollWidth, m_hscrollHeight};
}

void Canvas::Clear() {
    if (m_glTexture) glDeleteTextures(1, &m_glTexture);
    m_page = nullptr;
    m_scaleModel.reset();
    StopUpdateSelectArea();
    Paint();
}

void Canvas::ZoomIn() {
    if (!IsLoaded()) return;
    GetScaleModel().ScaleBy(ImageScaleModel::ZOOM_IN_RATE);
    Paint();
}

void Canvas::ZoomOut() {
    if (!IsLoaded()) return;
    GetScaleModel().ScaleBy(ImageScaleModel::ZOOM_OUT_RATE);
    Paint();
}

void Canvas::ZoomFit() {
    if (!IsLoaded()) return;
    GetScaleModel().ScaleTo(GetScaleModel().GetScaleSuitesPage());
    GetScaleModel().MoveToCenter();
    Paint();
}

void Canvas::Zoom(double scale) {
    if (IsLoaded()) {
        GetScaleModel().ScaleTo(scale);
        Paint();
    }
}

void Canvas::LayoutScrollbars() {
    const wxSize size = GetContentSize();

    m_hScrollBar->SetSize(
        /*x     =*/0,
        /*y     =*/size.GetHeight(),
        /*width =*/size.GetWidth(),
        /*height=*/m_hscrollHeight);
    m_vScrollBar->SetSize(
        /*x     =*/size.GetWidth(),
        /*y     =*/0,
        /*width =*/m_vscrollWidth,
        /*height=*/size.GetHeight());
}

void Canvas::UpdateScrollbars() {
    if (!IsLoaded()) {
        m_hScrollBar->Disable();
        m_vScrollBar->Disable();
        return;
    }
    auto& model = GetScaleModel();
    if (model.GetScaledWidth() > model.GetWindowWidth()) {
        m_hScrollBar->SetScrollbar(
            /*position=*/-model.GetOffsetX(),
            /*thumbSize=*/model.GetWindowWidth(),
            /*range    =*/model.GetScaledWidth(),
            /*pageSize =*/model.GetWindowWidth());
        m_hScrollBar->Enable();
    } else {
        m_hScrollBar->Disable();
    }
    if (model.GetScaledHeight() > model.GetWindowHeight()) {
        m_vScrollBar->SetScrollbar(
            /*position=*/-model.GetOffsetY(),
            /*thumbSize=*/model.GetWindowHeight(),
            /*range    =*/model.GetScaledHeight(),
            /*pageSize =*/model.GetWindowHeight());
        m_vScrollBar->Enable();
    } else {
        m_vScrollBar->Disable();
    }
}

void Canvas::InitGL() {
    SetCurrent(m_glContext);
    // 设置 OpenGL 状态
    glClearColor(0.0F, 0.0F, 0.0F, 1.0F);
    glEnable(GL_DEPTH_TEST);
    // 设置深度测试函数
    glDepthFunc(GL_LEQUAL);
    // GL_SMOOTH(光滑着色)/GL_FLAT(恒定着色)
    glShadeModel(GL_SMOOTH);
    // 开启混合
    glEnable(GL_BLEND);
    // 设置混合函数
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_ALPHA_TEST);  // 启用 Alpha 测试
    // 设置 Alpha 测试条件为大于 0.05 则通过
    glAlphaFunc(GL_GREATER, 0.05);
    // 设置逆时针索引为正面（GL_CCW/GL_CW）
    glFrontFace(GL_CW);
    // 开启线段反走样
    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
}

void Canvas::UpdateSize() {
    SetCurrent(m_glContext);
    if (IsLoaded()) GetScaleModel().OnWindowResize(GetContentSize());
    LayoutScrollbars();
    Paint();
}

/**
 * Multiple pixel systems would be used in following contents:
 *   - Physical pixels:
 *     Device real pixel, the same unit of OpenGL frame buffer.
 *   - Logical pixels:
 *     Pixel unit in wxWidgets.
 *   - DIP (Device Independent Pixel):
 *     Abstract unit fixed to 1/96 inch.
 *
 * Relationships among pixel systems:
 *   - PhysicalPixels = LogicalPixels * wxGLCanvas::GetContentScaleFactor()
 *   - LogicalPixels  = wxWindow::FromDIP(DIP)
 *
 * Coordindates systems:
 * - OpenGL:
 *   Start from left-bottom of the window (0, 0) to right-top of the window (1, 1).
 * - wxWidgets:
 *   Start from left-top of the window (0, 0)
 *   to right-bottom of the window (clientWidth, clientHeight).
 * - Image:
 *   Start from left-top of the image (0, 0)
 *   to right-bottom of the image (imageWidth, imageHeight).
 *   Images could have offsets and scales related to their client window.
 *
 * The whole coordindates transformation includes 2 steps:
 * 1. Transform OpenGL coordinates to wxWidgets coordinates, using `glOrtho`
 * 2. Transform wxWidgets coordinates to an image one, using `glTranslated` and `glScaled`.
 *    Paramaters such as offsets and scales are monitored by helper class `ImageScaleModel`.
 */
void Canvas::Paint() {
    SetCurrent(m_glContext);

    // 清除缓冲区
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (IsLoaded()) {
        wxSize logicalSize = GetClientSize();
        if (logicalSize.GetWidth() <= 0 || logicalSize.GetHeight() <= 0) return;

        wxSize physicalSize          = logicalSize * GetContentScaleFactor();
        int    physicalHScrollHeight = static_cast<int>(m_hscrollHeight * GetContentScaleFactor());
        int    physicalVScrollWidth  = static_cast<int>(m_vscrollWidth * GetContentScaleFactor());

        glViewport(0, 0, physicalSize.GetWidth(), physicalSize.GetHeight());

        // 裁剪掉滑动条所在区域
        glEnable(GL_SCISSOR_TEST);
        glScissor(
            /*x     =*/0,
            /*y     =*/physicalHScrollHeight,
            /*width =*/physicalSize.GetWidth() - physicalVScrollWidth,
            /*height=*/physicalSize.GetHeight() - physicalHScrollHeight);
        // From here we don't need to use physical pixel any more

        // 设置正交投影（模拟视口坐标系）
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(
            /*left  =*/0,
            /*right =*/logicalSize.GetWidth(),
            /*bottom=*/logicalSize.GetHeight(),
            /*top   =*/0,  // Up side down
            /*zNear =*/-1,
            /*zFar  =*/1);

        // 设置投影（透视投影）
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glTranslated(GetScaleModel().GetOffsetX(), GetScaleModel().GetOffsetY(), 0);
        glScaled(GetScaleModel().GetScale(), GetScaleModel().GetScale(), 1.0);

        // 绑定纹理
        wxSize size = GetScaleModel().GetImageSize();
        glEnable(GL_TEXTURE_2D);
        glBegin(GL_QUADS);
        glColor3d(1.0, 1.0, 1.0);
        glBindTexture(GL_TEXTURE_2D, m_glTexture);
        glTexCoord2d(0, 0);
        glVertex2d(0, 0);
        glTexCoord2d(1, 0);
        glVertex2d(size.GetWidth(), 0);
        glTexCoord2d(1, 1);
        glVertex2d(size.GetWidth(), size.GetHeight());
        glTexCoord2d(0, 1);
        glVertex2d(0, size.GetHeight());
        glEnd();
        glDisable(GL_TEXTURE_2D);

        UpdateScrollbars();

        glColor4d(0.8, 0.84, 0.8, 0.25);
        for (const wxRect& area : GetSelectAreas()) {
            glBegin(GL_QUADS);
            glVertex2d(area.GetLeft(), area.GetTop());
            glVertex2d(area.GetLeft(), area.GetBottom());
            glVertex2d(area.GetRight(), area.GetBottom());
            glVertex2d(area.GetRight(), area.GetTop());
            glEnd();
        }

        auto DrawLine = [&size, this](int width, double line_y) {
            double w = FromDIP(width) / GetScaleModel().GetScale();
            glBegin(GL_QUADS);
            glVertex2d(0, line_y - w);
            glVertex2d(0, line_y + w);
            glVertex2d(size.GetWidth(), line_y + w);
            glVertex2d(size.GetWidth(), line_y - w);
            glEnd();
        };

        // Draw cropped lines
        std::optional<int> deleting_line;
        if (m_isDeleting && m_mouseCurrentPosition) {
            int y = m_mouseCurrentPosition->y;
            y     = static_cast<int>(std::lround(GetScaleModel().ReverseTransformY(y)));

            auto search_line = m_page->GetRef().SearchNearestLine(
                y, FromDIP(static_cast<int>(5.0 / GetScaleModel().GetScale()) + 1));
            if (search_line.has_value()) {
                deleting_line = *search_line;
                glColor4d(0.15, 0.58, 0.36, 0.5);
                DrawLine(4, *deleting_line);
            }
        }

        glColor4d(0.30, 0.74, 0.52, 0.5);
        for (int line : m_page->GetRef().GetCropLines() | views::ignore(deleting_line)) {
            DrawLine(2, line);
        }

        // Draw mouse-hovering lines
        if (m_mouseCurrentPosition) {
            if (m_isDeleting)
                glColor4d(0.90, 0.08, 0, 0.5);
            else
                glColor4d(0.34, 0.61, 0.84, 0.5);
            double y = GetScaleModel().ReverseTransformY(m_mouseCurrentPosition->y);
            DrawLine(2, y);
        }
    }

    SwapBuffers();
}

void Canvas::UpdateSelectArea() {
    StopUpdateSelectArea();
    std::thread([this, stopToken = m_selectAreasStopSource.get_token()]() {
        std::vector<wxRect> result = m_page->CalculateSelectAreas(stopToken);
        if (stopToken.stop_requested()) return;
        m_selectAreas = std::move(result);
        CallAfter(&Canvas::Paint);
    }).detach();
}

void Canvas::StopUpdateSelectArea() {
    m_selectAreasStopSource.request_stop();
    m_selectAreasStopSource = {};
}

void Canvas::OnMouseWheel(wxMouseEvent& event) {
    if (!IsLoaded()) return;

    double factor;
    if (event.GetWheelRotation() > 0) {  // zoom in
        factor = ImageScaleModel::ZOOM_IN_RATE;
    } else {  // zoom out
        factor = ImageScaleModel::ZOOM_OUT_RATE;
    }
    GetScaleModel().ScaleBy(factor, event.GetPosition());
    Paint();
}

void Canvas::OnMouseLeftDown(wxMouseEvent& event) {
    if (!IsLoaded()) return;

    if (!m_isMouseCaptured) {
        CaptureMouse();
        m_isMouseCaptured = true;
    }
    // m_parent->GetParent()->SetFocus();
    SetFocus();
    m_mouseDragStartPosition = event.GetPosition();
}

void Canvas::OnMouseLeftUp(wxMouseEvent&) {
    if (!IsLoaded()) return;

    if (m_isMouseCaptured) {
        ReleaseMouse();
        m_isMouseCaptured = false;
    }
    m_mouseDragStartPosition.reset();
}

void Canvas::OnMouseLeftUp(wxMouseCaptureLostEvent&) {
    if (!IsLoaded()) return;

    if (m_isMouseCaptured) {
        ReleaseMouse();
        m_isMouseCaptured = false;
    }
    m_mouseDragStartPosition.reset();
}

void Canvas::OnMouseRightDown(wxMouseEvent& event) {
    if (!IsLoaded()) return;

    SetFocus();
    event.Skip();
}

namespace {
struct EraseLineCommand final : public wxCommand {
    Page& page;
    int   line;
    EraseLineCommand(Page& page, int line)
        : wxCommand(true, wxT("删除直线")), page(page), line(line) {}
    bool Do() override { return page.EraseLine(line); }
    bool Undo() override { return page.InsertLine(line); }
};

struct InsertLineCommand final : public wxCommand {
    Page& page;
    int   line;
    InsertLineCommand(Page& page, int line)
        : wxCommand(true, wxT("添加直线")), page(page), line(line) {}
    bool Do() override { return page.InsertLine(line); }
    bool Undo() override { return page.EraseLine(line); }
};
}  // namespace

void Canvas::OnMouseRightUp(wxMouseEvent& event) {
    if (!IsLoaded()) return;

    wxPoint mousePosition = event.GetPosition();
    if (!GetScaleModel().IsInsideImage(mousePosition)) return;

    int y = mousePosition.y;
    y     = static_cast<int>(std::lround(GetScaleModel().ReverseTransformY(y)));
    if (m_isDeleting) {
        int  threshold = static_cast<int>(5.0 / GetScaleModel().GetScale()) + 1;
        auto line      = m_page->GetRef().SearchNearestLine(y, FromDIP(threshold));
        if (line.has_value())
            GetProcessor()->Submit(new EraseLineCommand{GetPage().GetRef(), *line});
    } else {
        GetProcessor()->Submit(new InsertLineCommand{GetPage().GetRef(), y});
    }
    UpdateSelectArea();
    Paint();
}

void Canvas::OnMouseMotion(wxMouseEvent& event) {
    if (!IsLoaded()) return;

    wxPoint mouse_drag = event.GetPosition();
    if (m_mouseDragStartPosition && event.Dragging()) {
        auto dr = mouse_drag - *m_mouseDragStartPosition;
        GetScaleModel().Move(dr);
        *m_mouseDragStartPosition = mouse_drag;
        Paint();
    }

    // if mouse inside image
    wxPoint mouse_position = event.GetPosition();
    if (GetScaleModel().IsInsideImage(mouse_position)) {
        m_mouseCurrentPosition = mouse_position;
        Paint();
    } else if (m_mouseCurrentPosition) {
        m_mouseCurrentPosition = std::nullopt;
        Paint();
    }
}

void Canvas::OnMouseLeave(wxMouseEvent&) {
    m_mouseCurrentPosition = std::nullopt;
    Paint();
}

void Canvas::OnKeyUp(wxKeyEvent& event) {
    if (!IsLoaded()) return;

    switch (event.GetKeyCode()) {
        case 'D':
            if (m_isDeleting) {
                m_isDeleting = false;
                Paint();
            }
            break;
    }
}

void Canvas::OnKeyDown(wxKeyEvent& event) {
    if (!IsLoaded()) return;

    switch (event.GetKeyCode()) {
        case 'D':
            if (!m_isDeleting) {
                m_isDeleting = true;
                Paint();
            }
            break;
    }
}

void Canvas::OnKillFocus(wxFocusEvent& event) {
    if (!IsLoaded()) return;

    if (m_isDeleting) {
        m_isDeleting = false;
        Paint();
    }
    if (m_isMouseCaptured) {
        ReleaseMouse();
        m_isMouseCaptured = false;
    }
    event.Skip();
}

void Canvas::OnHScroll(wxScrollEvent& event) {
    if (!IsLoaded()) return;
    int newOffsetX = -event.GetPosition();
    GetScaleModel().Move(wxPoint(newOffsetX - GetScaleModel().GetOffsetX(), 0));
    Paint();
}

void Canvas::OnVScroll(wxScrollEvent& event) {
    if (!IsLoaded()) return;
    int newOffsetY = -event.GetPosition();
    GetScaleModel().Move(wxPoint(0, newOffsetY - GetScaleModel().GetOffsetY()));
    Paint();
}

// clang-format off
wxBEGIN_EVENT_TABLE(Canvas, wxPanel)
    EVT_PAINT(Canvas::OnPaint)
    EVT_SIZE(Canvas::OnSize)

    EVT_MOUSEWHEEL(Canvas::OnMouseWheel)
    EVT_LEFT_DOWN(Canvas::OnMouseLeftDown)
    EVT_LEFT_UP(Canvas::OnMouseLeftUp)
    EVT_RIGHT_DOWN(Canvas::OnMouseRightDown)
    EVT_RIGHT_UP(Canvas::OnMouseRightUp)
    EVT_MOUSE_CAPTURE_LOST(Canvas::OnMouseLeftUp)
    EVT_MOTION(Canvas::OnMouseMotion)
    EVT_LEAVE_WINDOW(Canvas::OnMouseLeave)

    EVT_KEY_DOWN(Canvas::OnKeyDown)
    EVT_KEY_UP(Canvas::OnKeyUp)

    EVT_COMMAND_SCROLL(scrollbarID_H, Canvas::OnHScroll)
    EVT_COMMAND_SCROLL(scrollbarID_V, Canvas::OnVScroll)

    EVT_KILL_FOCUS(Canvas::OnKillFocus)
wxEND_EVENT_TABLE();
