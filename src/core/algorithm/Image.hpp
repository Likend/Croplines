#pragma once

#include <cstddef>
#include <cstdint>
#include <generator>
#include <memory>

#include <wx/wx.h>

namespace croplines {
std::unique_ptr<std::uint8_t[]> ConvertToGrayscale(const std::uint8_t* img, int width, int height);
std::unique_ptr<std::uint8_t[]> ThresholdOstu(const std::uint8_t* gray_img, int width, int height);

struct FillArea {
    std::size_t area{};
    wxRect      range;
};

std::generator<FillArea> FloodFillArea(const std::uint8_t* binary_img, int width, int height);
}  // namespace croplines
