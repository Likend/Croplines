#pragma once

#include <wx/cmdproc.h>

#include "core/Page.hpp"

namespace croplines {
struct CroplineCommand : public wxCommand {
    Page& page;
    int   line;

    CroplineCommand(Page& page, int line, bool canUndoIt = false,
                    const wxString& name = wxEmptyString)
        : wxCommand(canUndoIt, name), page(page), line(line) {}
};

struct EraseLineCommand final : public CroplineCommand {
    EraseLineCommand(Page& page, int line) : CroplineCommand(page, line, true, wxT("删除直线")) {}
    bool Do() override { return page.EraseLine(line); }
    bool Undo() override { return page.InsertLine(line); }
};

struct InsertLineCommand final : public CroplineCommand {
    InsertLineCommand(Page& page, int line) : CroplineCommand(page, line, true, wxT("添加直线")) {}
    bool Do() override { return page.InsertLine(line); }
    bool Undo() override { return page.EraseLine(line); }
};
}  // namespace croplines
