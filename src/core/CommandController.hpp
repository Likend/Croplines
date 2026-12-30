#pragma once

#include <concepts>
#include <utility>

#include <wx/cmdproc.h>

#include "core/Document.hpp"

namespace croplines {
class CommandEvent;
wxDECLARE_EVENT(wxEVT_COMMAND, CommandEvent);
class CommandEvent final : public wxCommandEvent {
   public:
    CommandEvent(const wxCommand& command, bool isUndo = false)
        : wxCommandEvent(wxEVT_COMMAND), command(&command), isUndo(isUndo) {}
    CommandEvent*    Clone() const override { return new CommandEvent(GetCommand()); }
    const wxCommand& GetCommand() const { return *command; }
    bool             IsUndo() const { return isUndo; }

   private:
    const wxCommand* command;
    bool             isUndo;
};

template <typename C>
concept Command = std::derived_from<C, wxCommand>;

class CommandController;

/// A Wrapper for wxCommand.
/// Every time `Do` or `Undo` method is called, it will post a `CommandEvent` to `CommandController`
template <Command Cmd>
class CommandWrapper final : public wxCommand {
    Cmd                command;
    CommandController& controller;

   public:
    template <typename... Args>
        requires std::constructible_from<Cmd, Args...>
    CommandWrapper(CommandController& controller, Args&&... args)
        : command(std::forward<Args>(args)...), controller(controller) {}

    bool     Do() override;
    bool     Undo() override;
    bool     CanUndo() const override { return command.CanUndo(); }
    wxString GetName() const override { return command.GetName(); }
};

class CommandController : public wxEvtHandler {
   public:
    CommandController(Document& document) : document(document) {}

    Document&           GetDocument() { return document; }
    wxCommandProcessor* GetProcessor() { return GetDocument().GetProcessor(); }

    template <Command Cmd>
    void Submit(CommandWrapper<Cmd>* command, bool storeIt = true) {
        GetProcessor()->Submit(command, storeIt);
        CommandEvent event{*command};
    }

    template <Command Cmd, typename... Args>
        requires std::constructible_from<Cmd, Args...>
    void Submit(bool storeIt, Args&&... args) {
        auto* command = new CommandWrapper<Cmd>{*this, std::forward<Args>(args)...};
        Submit(command, storeIt);
    }

   private:
    Document& document;
};

template <Command Cmd>
bool CommandWrapper<Cmd>::Do() {
    bool         ret = command.Do();
    CommandEvent event{command, false};
    controller.ProcessEvent(event);
    return ret;
}
template <Command Cmd>
bool CommandWrapper<Cmd>::Undo() {
    bool         ret = command.Undo();
    CommandEvent event{command, true};
    controller.ProcessEvent(event);
    return ret;
}
}  // namespace croplines
