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
    ImageScaleController(ImageScaleModel& model) : m_model(&model) {}

    const ImageScaleModel& GetModel() const { return *m_model; }
    void                   SetModel(ImageScaleModel& model) { m_model = &model; }

    template <typename Fn>
        requires std::is_invocable_v<Fn, ImageScaleModel&>
    void UpdateModel(Fn fn) {
        fn(*m_model);
        SendEvent();
    }

   private:
    ImageScaleModel* m_model;

    void SendEvent();
};
}  // namespace croplines
