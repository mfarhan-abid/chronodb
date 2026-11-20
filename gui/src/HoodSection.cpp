#include "chronodb_gui/Sections.h"

#include "chronodb_gui/App.h"
#include "chronodb_gui/Fonts.h"
#include "chronodb_gui/Glass.h"
#include "chronodb_gui/Motion.h"
#include "chronodb_gui/Theme.h"
#include "chronodb_gui/Widgets.h"

// GUI-05: Under the Hood (DESIGN_SPEC §7.4). Phase GUI-02 draws only the section frame; the cards arrive in GUI-05.

namespace gui {

float drawHood(App& app, ImVec2 origin, float width) {
    const float head = sectionHeader(app, origin, width, "03 \xC2\xB7 UNDER THE HOOD", "SEE THE DATA STRUCTURES");
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 a(origin.x, origin.y + head), b(origin.x + width, origin.y + head + 530.0f);
    motion::beginReveal(dl, ImGui::GetID("frame"), a, b, app.viewTop, app.viewBottom, 0);
    glass::panel(dl, a, b, glass::Style::Light, theme::R_CARD);
    ui::text(dl, fonts::get().ui, 15.0f, ImVec2((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f - 8.0f), theme::FAINT, "SEE THE DATA STRUCTURES \xC2\xB7 coming in GUI-05", 0.5f);
    motion::endReveal(dl);
    return head + 530.0f;
}

}  // namespace gui
