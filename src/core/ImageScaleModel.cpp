#include "core/ImageScaleModel.hpp"

#include <algorithm>

#include <wx/wx.h>

using namespace croplines;

ImageScaleModel::ImageScaleModel(wxSize imageSize, wxSize windowSize, double scale)
    : m_imageSize(imageSize), m_windowSize(windowSize), m_scale(scale) {
    UpdateScaledSize();
    MoveToCenter();
}

ImageScaleModel::ImageScaleModel(wxSize imageSize, wxSize windowSize)
    : m_imageSize(imageSize), m_windowSize(windowSize), m_scale(GetScaleSuitesPage()) {
    UpdateScaledSize();
    MoveToCenter();
}

void ImageScaleModel::ClampOffset() {
    wxSize border = GetWindowSize() - GetScaledSize();
    if (border.x < 0) {
        m_offset.x = std::clamp(GetOffsetX(), border.x, 0);
    } else {
        m_offset.x = std::clamp(GetOffsetX(), 0, border.x);
    }
    if (border.y < 0) {
        m_offset.y = std::clamp(GetOffsetY(), border.y, 0);
    } else {
        m_offset.y = std::clamp(GetOffsetY(), 0, border.y);
    }
}

void ImageScaleModel::ScaleBy(double factor, wxPoint center) {
    double scaleNew = GetScale() * factor;
    if (scaleNew > ZOOM_MAX) {
        factor = ZOOM_MAX / GetScale();
    } else if (scaleNew < ZOOM_MIN) {
        factor = ZOOM_MIN / GetScale();
    }
    SetScale(GetScale() * factor);
    SetOffset(center + factor * (GetOffset() - center));
    ClampOffset();
}

void ImageScaleModel::ScaleTo(double scale, wxPoint center) {
    scale         = std::clamp(scale, ZOOM_MIN, ZOOM_MAX);
    double factor = scale / GetScale();
    SetScale(scale);
    SetOffset(center + factor * (GetOffset() - center));
    ClampOffset();
}

void ImageScaleModel::Move(wxPoint dr) {
    SetOffset(GetOffset() + dr);
    ClampOffset();
}

void ImageScaleModel::MoveToCenter() {
    SetOffset(wxPoint{} + (GetWindowSize() - GetScaledSize()) / 2);
}

void ImageScaleModel::OnWindowResize(wxSize windowSizeNew) {
    SetOffset(GetOffset() + (windowSizeNew - GetWindowSize()) / 2);
    SetWindowSize(windowSizeNew);
    ClampOffset();
}

void ImageScaleModel::OnImageResize(wxSize imageSizeNew) {
    SetOffset(GetOffset() + (GetImageSize() - imageSizeNew) / 2 * GetScale());
    SetImageSize(imageSizeNew);
    ClampOffset();
}

double ImageScaleModel::GetScaleSuitesWidth() const {
    return static_cast<double>(GetWindowWidth()) / GetImageWidth();
}

double ImageScaleModel::GetScaleSuitesHeight() const {
    return static_cast<double>(GetWindowHeight()) / GetImageHeight();
}

double ImageScaleModel::GetScaleSuitesPage() const {
    return std::min(GetScaleSuitesWidth(), GetScaleSuitesHeight());
}

bool ImageScaleModel::IsInsideImage(wxRealPoint worldPoint) const {
    wxRealPoint imagePoint = ReverseTransform(worldPoint);
    return 0 <= imagePoint.x && imagePoint.x <= GetImageWidth() &&  // linebreak
           0 <= imagePoint.y && imagePoint.y <= GetImageHeight();
}

wxRealPoint ImageScaleModel::Transform(wxRealPoint point) const {
    return GetScale() * point + wxRealPoint(GetOffset());
}
