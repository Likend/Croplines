#include "core/ImageScaleController.hpp"

#include <wx/event.h>
#include <wx/wx.h>

using namespace croplines;

wxDEFINE_EVENT(croplines::wxEVT_IMAGE_SCALE_UPDATE, ImageScaleUpdateEvent);
