#include "ui/StatusBar.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <format>

#include <wx/event.h>
#include <wx/wx.h>

#include "core/ImageScaleModel.hpp"
#include "ui/ImageScaleController.hpp"

using namespace croplines;

static constexpr int SLIDER_ZOOM_IN_LEVEL  = 25;
static constexpr int SLIDER_ZOOM_OUT_LEVEL = 12;

static consteval auto GenerateSliderMap() {
    std::array<double, SLIDER_ZOOM_IN_LEVEL + SLIDER_ZOOM_OUT_LEVEL + 1> arr{};
    arr[SLIDER_ZOOM_OUT_LEVEL] = 1;
    for (std::size_t i = 1; i <= SLIDER_ZOOM_IN_LEVEL; i++) {
        double pow = 1;
        for (std::size_t j = 0; j < i; j++) {
            pow *= ImageScaleModel::ZOOM_IN_RATE;
        }
        arr[SLIDER_ZOOM_OUT_LEVEL + i] = pow;
    }
    for (std::size_t i = 1; i <= SLIDER_ZOOM_OUT_LEVEL; i++) {
        double pow = 1;
        for (std::size_t j = 0; j < i; j++) {
            pow *= ImageScaleModel::ZOOM_OUT_RATE;
        }
        arr[SLIDER_ZOOM_OUT_LEVEL - i] = pow;
    }
    arr[0]                                            = ImageScaleModel::ZOOM_MIN;
    arr[SLIDER_ZOOM_IN_LEVEL + SLIDER_ZOOM_OUT_LEVEL] = ImageScaleModel::ZOOM_MAX;
    return arr;
}

static constexpr auto SLIDER_MAP = GenerateSliderMap();

static constexpr double MapSliderLevelToValue(int level) {
    return SLIDER_MAP[SLIDER_ZOOM_OUT_LEVEL + level];
}

static int MapValueToSliderLevel(double value) {
    if (value > 1.0) {
        return static_cast<int>(
            std::round(std::log(value) / std::log(ImageScaleModel::ZOOM_IN_RATE)));
    } else if (value < 1.0) {
        return -static_cast<int>(
            std::round(std::log(value) / std::log(ImageScaleModel::ZOOM_OUT_RATE)));
    } else {
        return 0;
    }
}

static constexpr wxWindowID wxID_ZOOM_SLIDER = 3000;

StatusBar::StatusBar(wxWindow* parent, wxWindowID id, ImageScaleController& controller)
    : wxStatusBar(parent, id), m_scaleController(controller) {
    // Define fields: Field 0 for status text, Field 1 for zoom label and for slider
    static const int widths[] = {-1, 60, 150};
    SetFieldsCount(3, widths);

    // Create controls as children of the status bar
    m_zoomLabel =
        new wxStaticText(this, wxID_ANY, "100%", wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
    m_zoomSlider = new wxSlider(this, wxID_ZOOM_SLIDER, 0, -SLIDER_ZOOM_OUT_LEVEL,
                                SLIDER_ZOOM_IN_LEVEL);  // 10% to 400%, default 100%

    m_scaleController.Bind(wxEVT_IMAGE_SCALE_UPDATE, &StatusBar::OnScaleUpdate, this);

    AddFieldControl(1, m_zoomLabel);
    AddFieldControl(2, m_zoomSlider);

    // macOS 上第一次 EVT_SIZE 时状态栏高度还没最终确定（wxStatusBarMac 在
    // 基类缓存完字段布局后才切换成小字体 variant），所以等 frame 完成首次
    // 布局后再重新定位一次。
    CallAfter(&StatusBar::LayoutFields);
}

void StatusBar::LayoutFields() {
    wxRect labelRect;
    if (GetFieldRect(1, labelRect)) {
        int offsetY = (labelRect.height - m_zoomLabel->GetBestSize().GetHeight()) / 2;
        m_zoomLabel->SetSize(labelRect.x + 2, labelRect.y + offsetY, labelRect.GetWidth() - 4,
                             labelRect.GetHeight());
    }
    wxRect sliderRect;
    if (GetFieldRect(2, sliderRect)) {
        m_zoomSlider->SetSize(sliderRect.x + 2, sliderRect.y - 1, sliderRect.GetWidth() - 4,
                              sliderRect.GetHeight() - 2);
    }
}

void StatusBar::OnSize(wxSizeEvent& event) {
    event.Skip();
    LayoutFields();
}

void StatusBar::OnSliderChaned(wxCommandEvent&) {
    int    level = m_zoomSlider->GetValue();
    double scale = MapSliderLevelToValue(level);
    m_scaleController.UpdateModel([scale](auto& model) { model.ScaleTo(scale); });
}

void StatusBar::OnScaleUpdate(ImageScaleUpdateEvent& event) {
    event.Skip();
    m_zoomLabel->SetLabel(std::format("{}%", static_cast<int>(100 * GetScaleModel().GetScale())));
    m_zoomSlider->SetValue(MapValueToSliderLevel(GetScaleModel().GetScale()));
    LayoutFields();
}

// clang-format off
wxBEGIN_EVENT_TABLE(StatusBar, wxStatusBar)
    EVT_SIZE(StatusBar::OnSize)
    EVT_SLIDER(wxID_ZOOM_SLIDER, StatusBar::OnSliderChaned)
wxEND_EVENT_TABLE();
