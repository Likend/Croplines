#include "ui/ImageScaleController.hpp"

#include <wx/event.h>
#include <wx/wx.h>

using namespace croplines;

wxDEFINE_EVENT(croplines::wxEVT_IMAGE_SCALE_UPDATE, ImageScaleUpdateEvent);

void croplines::ImageScaleController::SendEvent() {
    ImageScaleUpdateEvent event{};
    wxPostEvent(this, event);
}
