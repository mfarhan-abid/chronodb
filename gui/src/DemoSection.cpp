#include "chronodb_gui/Sections.h"

#include "chronodb_gui/App.h"
#include "chronodb_gui/Fonts.h"
#include "chronodb_gui/Glass.h"
#include "chronodb_gui/Motion.h"
#include "chronodb_gui/Theme.h"
#include "chronodb_gui/Widgets.h"

// GUI-07: Guided Demo (DESIGN_SPEC §7.6). Phase GUI-02 draws only the section frame; the cards arrive in GUI-07.

namespace gui {

float drawDemo(App& app, ImVec2 origin, float width) {
    const float head = sectionHeader(app, origin, width, "05 \xC2\xB7 GUIDED DEMO", "WHO CHANGED THE MARK?");
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 a(origin.x, origin.y + head), b(origin.x + width, origin.y + head + 510.0f);
    motion::beginReveal(dl, ImGui::GetID("frame"), a, b, app.viewTop, app.viewBottom, 0);
    glass::panel(dl, a, b, glass::Style::Light, theme::R_CARD);
    ui::text(dl, fonts::get().ui, 15.0f, ImVec2((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f - 8.0f), theme::FAINT, "WHO CHANGED THE MARK? \xC2\xB7 coming in GUI-07", 0.5f);
    motion::endReveal(dl);
    return head + 510.0f;
}

}  // namespace gui
