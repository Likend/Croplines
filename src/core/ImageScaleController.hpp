#pragma once

#include <type_traits>

#include <wx/event.h>
#include <wx/wx.h>

#include "core/ImageScaleModel.hpp"

namespace croplines {

class ImageScaleUpdateEvent;
wxDECLARE_EVENT(wxEVT_IMAGE_SCALE_UPDATE, ImageScaleUpdateEvent);
class ImageScaleUpdateEvent final : public wxCommandEvent {
   public:
    ImageScaleUpdateEvent() : wxCommandEvent(wxEVT_IMAGE_SCALE_UPDATE) {}
    wxEvent* Clone() const override { return new ImageScaleUpdateEvent{}; };
};

class ImageScaleController : public wxEvtHandler {
   public:
    ImageScaleController(ImageScaleModel& model) : m_model(model) {}

    const ImageScaleModel& GetModel() const { return m_model; }

    template <typename Fn>
        requires std::is_invocable_v<Fn, ImageScaleModel&>
    void UpdateModel(Fn fn) {
        fn(m_model);
        ImageScaleUpdateEvent event{};
        ProcessEvent(event);
    }

   private:
    ImageScaleModel& m_model;
};
}  // namespace croplines
