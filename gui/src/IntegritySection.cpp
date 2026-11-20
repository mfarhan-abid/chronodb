#include "chronodb_gui/Sections.h"

#include "chronodb_gui/App.h"
#include "chronodb_gui/Fonts.h"
#include "chronodb_gui/Glass.h"
#include "chronodb_gui/Motion.h"
#include "chronodb_gui/Theme.h"
#include "chronodb_gui/Widgets.h"

// GUI-06: Integrity (DESIGN_SPEC §7.5). Phase GUI-02 draws only the section frame; the cards arrive in GUI-06.

namespace gui {

float drawIntegrity(App& app, ImVec2 origin, float width) {
    const float head = sectionHeader(app, origin, width, "04 \xC2\xB7 INTEGRITY", "HISTORY YOU CAN TRUST");
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 a(origin.x, origin.y + head), b(origin.x + width, origin.y + head + 390.0f);
    motion::beginReveal(dl, ImGui::GetID("frame"), a, b, app.viewTop, app.viewBottom, 0);
    glass::panel(dl, a, b, glass::Style::Light, theme::R_CARD);
    ui::text(dl, fonts::get().ui, 15.0f, ImVec2((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f - 8.0f), theme::FAINT, "HISTORY YOU CAN TRUST \xC2\xB7 coming in GUI-06", 0.5f);
    motion::endReveal(dl);
    return head + 390.0f;
}

}  // namespace gui
