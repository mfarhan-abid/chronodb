#include "chronodb_gui/Sections.h"

#include "chronodb_gui/App.h"
#include "chronodb_gui/Fonts.h"
#include "chronodb_gui/Glass.h"
#include "chronodb_gui/Motion.h"
#include "chronodb_gui/Theme.h"
#include "chronodb_gui/Widgets.h"

// GUI-02: the shared section header and footer, and the Overview frame (its cards arrive in GUI-03).

namespace gui {

float sectionHeader(App& app, ImVec2 origin, float width, const char* eyebrow, const char* title) {
    (void)app;
    (void)width;
    const fonts::Set& f = fonts::get();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ui::spacedText(dl, f.label, 14.0f, origin, theme::MUTED, eyebrow, 1.6f);
    ui::text(dl, f.section, 56.0f, ImVec2(origin.x - 2.0f, origin.y + 14.0f), theme::INK, title);
    return 104.0f;
}

float drawFooter(App& app, ImVec2 origin, float width) {
    (void)app;
    const fonts::Set& f = fonts::get();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const char* team[] = {"Hamza Safdar \xC2\xB7 25k-0801", "Shivam Kumar \xC2\xB7 25k-0580", "M. Farhan Abid \xC2\xB7 25k-0799"};
    float x = origin.x;
    for (const char* name : team) {
        const float w = ui::textWidth(f.ui, 14.0f, name) + 30.0f;
        dl->AddRectFilled(ImVec2(x, origin.y), ImVec2(x + w, origin.y + 34), theme::rgba(255, 255, 255, 0.55f), 17.0f);
        ui::text(dl, f.ui, 14.0f, ImVec2(x + 15, origin.y + 9), theme::TEXT, name);
        x += w + 10.0f;
    }
    ui::text(dl, f.ui, 14.0f, ImVec2(origin.x + width, origin.y + 9), theme::MUTED,
             "Data Structures \xC2\xB7 FAST-NUCES Karachi \xC2\xB7 Section B", 1.0f);
    return 60.0f;
}

float drawOverview(App& app, ImVec2 origin, float width) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float height = 860.0f;
    const ImVec2 a(origin.x, origin.y), b(origin.x + width, origin.y + height);
    motion::beginReveal(dl, ImGui::GetID("frame"), a, b, app.viewTop, app.viewBottom, 0);
    glass::panel(dl, a, b, glass::Style::Light, theme::R_CARD);
    ui::text(dl, fonts::get().ui, 15.0f, ImVec2((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f), theme::FAINT, "Overview \xC2\xB7 coming in GUI-03", 0.5f);
    motion::endReveal(dl);
    return height;
}

}  // namespace gui
