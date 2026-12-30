#pragma once

#include <wx/wx.h>

namespace croplines {

class ImageScaleModel {
   public:
    constexpr static double ZOOM_IN_RATE  = 1.2;
    constexpr static double ZOOM_OUT_RATE = 1 / ZOOM_IN_RATE;
    constexpr static double ZOOM_MIN      = 0.1;
    constexpr static double ZOOM_MAX      = 100;

    ImageScaleModel() : ImageScaleModel({}, {}, 1) {};
    ImageScaleModel(wxSize imageSize, wxSize windowSize, double scale);
    ImageScaleModel(wxSize imageSize, wxSize windowSize);

    // clang-format off
    wxSize  GetImageSize()    const { return m_imageSize; }
    int     GetImageWidth()   const { return GetImageSize().GetWidth(); }
    int     GetImageHeight()  const { return GetImageSize().GetHeight(); }
    wxSize  GetWindowSize()   const { return m_windowSize; }
    int     GetWindowWidth()  const { return GetWindowSize().GetWidth(); }
    int     GetWindowHeight() const { return GetWindowSize().GetHeight(); }
    wxSize  GetScaledSize()   const { return m_scaledSize; }
    int     GetScaledWidth()  const { return GetScaledSize().GetWidth(); }
    int     GetScaledHeight() const { return GetScaledSize().GetHeight(); }
    double  GetScale()        const { return m_scale; }
    wxPoint GetOffset()       const { return m_offset; }
    int     GetOffsetX()      const { return GetOffset().x; }
    int     GetOffsetY()      const { return GetOffset().y; }
    // clang-format on

    void ScaleBy(double factor, wxPoint center);
    void ScaleBy(double factor) { ScaleBy(factor, wxPoint{} + GetWindowSize() / 2); }
    void ScaleTo(double scale, wxPoint center);
    void ScaleTo(double scale) { ScaleTo(scale, wxPoint{} + GetWindowSize() / 2); }
    void Move(wxPoint dr);
    void MoveToCenter();
    void OnWindowResize(wxSize windowSizeNew);
    void OnImageResize(wxSize imageSizeNew);

    double GetScaleSuitesPage() const;
    double GetScaleSuitesWidth() const;
    double GetScaleSuitesHeight() const;

    wxRealPoint Transform(wxRealPoint point) const;
    double      TransformX(double x) const { return GetScale() * x + GetOffsetX(); }
    double      TransformY(double y) const { return GetScale() * y + GetOffsetY(); }
    wxRealPoint ReverseTransform(wxRealPoint point) const {
        return (point - wxRealPoint(GetOffset())) / GetScale();
    }
    double ReverseTransformX(double x) const { return (x - GetOffsetX()) / GetScale(); }
    double ReverseTransformY(double y) const { return (y - GetOffsetY()) / GetScale(); }

    bool IsInsideImage(wxRealPoint worldPoint) const;

    bool operator==(this const ImageScaleModel& self, const ImageScaleModel& other) {
        return self.GetImageSize() == other.GetImageSize() &&
               self.GetWindowSize() == other.GetWindowSize() &&
               self.GetScale() == other.GetScale() && self.GetOffset() == other.GetOffset();
    }

   private:
    wxSize m_imageSize;
    wxSize m_windowSize;
    wxSize m_scaledSize;  // keep sync with `imageSize * scale` by `UpdateScaledSize()`
    // Transform matrix:
    // [[scale,  0,      offset.x,
    //   0,      scale,  offset.y ]]
    double  m_scale;
    wxPoint m_offset;

    void ClampOffset();
    void UpdateScaledSize() { m_scaledSize = GetImageSize() * GetScale(); }

    // clang-format off
    void SetWindowSize(wxSize windowSize) { m_windowSize = windowSize; }
    void SetImageSize(wxSize imageSize)   { m_imageSize  = imageSize;  UpdateScaledSize(); }
    void SetScale(double scale)           { m_scale      = scale;      UpdateScaledSize(); }
    void SetOffset(wxPoint offset)        { m_offset     = offset; }
    // clang-format on
};
}  // namespace croplines
