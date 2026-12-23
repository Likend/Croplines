#pragma once

#include <type_traits>

#include <wx/wx.h>

namespace croplines {
class ValueChangeEvent;
wxDECLARE_EVENT(wxEVT_VALUE_CHANGE, ValueChangeEvent);
class ValueChangeEvent final : public wxCommandEvent {
   public:
    ValueChangeEvent() : wxCommandEvent(wxEVT_VALUE_CHANGE) {}
    wxEvent* Clone() const override { return new ValueChangeEvent(); }
};

template <typename T>
class ValueController : public wxEvtHandler {
    T& m_val;

   public:
    ValueController(T& val) : m_val(val) {}
    const T& Get() const { return m_val; }

    template <typename Fn>
        requires std::is_invocable_v<Fn, T&>
    void Update(Fn fn) {
        fn(m_val);
        ValueChangeEvent event;
        ProcessEvent(event);
    }
};
}  // namespace croplines
