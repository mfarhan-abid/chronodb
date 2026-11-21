#include "chronodb_gui/Sections.h"

#include <cstdio>

#include "chronodb_gui/App.h"
#include "chronodb_gui/Fonts.h"
#include "chronodb_gui/Glass.h"
#include "chronodb_gui/Motion.h"
#include "chronodb_gui/Theme.h"
#include "chronodb_gui/Widgets.h"

// GUI-06: Integrity (DESIGN_SPEC §7.5), driver Shivam.
//   Verify whole history -> db.verify("all", first): node hashes re-checked once per unique node + the seal chain.
//                           The answer is computed at once; the scan animation then reveals it one block every 0.17 s
//                           (checked = solid white, forged = solid black, the scan stops there).
//   Forge v3             -> db.tamper(...) only in builds with CHRONODB_DEMO_TOOLS (the demo backdoor, D-17).
//   Blocks               -> versions().info(v): author and the first hex digits of the seal.

namespace gui {

namespace {

struct Rect {
    ImVec2 a, b;
};

const double SCAN_STEP = 0.17;

void startVerify(App& app) {
    IntegrityState& st = app.integrity;
    int first = -1;
    const Status s = app.db->verify("all", first);
    st.scanning = true;
    st.scanStarted = motion::now();
    st.checked = -1;
    st.forged = first;
    st.verified = true;
    st.status = s.message;
}

// Highest version the animation has reached (-1 before the first block).
int scanned(const App& app) {
    const IntegrityState& st = app.integrity;
    if (!st.verified) return -1;
    const int head = app.db->versions().head();
    const int stop = st.forged >= 0 ? st.forged : head;
    if (!st.scanning) return stop;
    const int reached = static_cast<int>((motion::now() - st.scanStarted) / SCAN_STEP);
    return reached > stop ? stop : reached;
}

void chainCard(App& app, ImDrawList* dl, const Rect& r) {
    const fonts::Set& f = fonts::get();
    IntegrityState& st = app.integrity;
    app.mark("seal_chain", r.a, r.b);
    glass::panel(dl, r.a, r.b, glass::Style::Light, theme::R_CARD);
    const float x = r.a.x + 24.0f, right = r.b.x - 24.0f;
    ui::text(dl, f.semibold, 18.0f, ImVec2(x, r.a.y + 28), theme::TEXT, "Seal chain");
    ui::text(dl, f.ui, 13.0f, ImVec2(right, r.a.y + 31), theme::MUTED, "each seal includes the one before it", 1.0f);

    const VersionTable& vt = app.db->versions();
    const int head = vt.head();
    const int reached = scanned(app);
    if (st.scanning && reached >= (st.forged >= 0 ? st.forged : head)) st.scanning = false;
    const int cols = 6, rows = 2, shown = cols * rows;
    int first = head + 1 <= shown ? 0 : head - shown + 1;
    if (st.forged >= 0 && st.forged < first) first = st.forged > 1 ? st.forged - 1 : 0;   // keep the forged block visible
    const float gy = r.a.y + 66.0f;
    const float bw = (right - x - 12.0f * (cols - 1)) / cols, bh = 92.0f;
    for (int i = 0; i < shown; ++i) {
        const int v = first + i;
        if (v > head) break;
        const float bx = x + (bw + 12.0f) * static_cast<float>(i % cols);
        const float by = gy + (bh + 12.0f) * static_cast<float>(i / cols);
        const ImVec2 a(bx, by), b(bx + bw, by + bh);
        const bool forged = st.verified && v == st.forged && reached >= v;
        const bool checked = st.verified && reached >= v && !forged;
        const VersionInfo& vi = vt.info(v);
        char seal[32];
        std::snprintf(seal, sizeof seal, "seal %06llx\xE2\x80\xA6", static_cast<unsigned long long>(vi.seal >> 40));
        if (forged) {
            dl->AddRectFilled(a, b, theme::INK, theme::R_TILE);
        } else {
            glass::panel(dl, a, b, checked ? glass::Style::Solid : glass::Style::Strong, theme::R_TILE, 1.0f, false);
            if (checked) dl->AddRectFilled(a, b, theme::rgba(255, 255, 255, 0.5f), theme::R_TILE);
        }
        const ImU32 fg = forged ? theme::WHITE : theme::INK;
        const ImU32 sub = forged ? theme::ON_DARK_MUTED : theme::MUTED;
        ui::text(dl, f.titleL, 26.0f, ImVec2(a.x + 16, a.y + 12), fg, "V" + std::to_string(v));
        if (checked) ui::text(dl, f.ui, 14.0f, ImVec2(b.x - 16, a.y + 18), theme::INK, fonts::icon::CHECK, 1.0f);
        if (forged) ui::text(dl, f.ui, 13.0f, ImVec2(b.x - 16, a.y + 20), theme::ON_DARK_MUTED, "forged", 1.0f);
        ui::text(dl, f.ui, 13.0f, ImVec2(a.x + 16, a.y + 48), sub, ui::ellipsize(f.ui, 13.0f, vi.author, bw - 30));
        ui::text(dl, f.mono, 13.0f, ImVec2(a.x + 16, a.y + 66), sub, seal);
    }

    // Formula insets.
    const float iy = gy + 2 * (bh + 12.0f) + 4.0f;
    const float iw = (right - x - 24.0f) / 3.0f;
    const char* icons[] = {fonts::icon::NETWORK, fonts::icon::LINK, fonts::icon::HASH};
    const char* titles[] = {"Node hash", "Version seal", "Checked once"};
    const char* formulas[] = {"H(key, value, left, right)", "H(prev seal, root, author, msg, time)", "O(versions + unique nodes)"};
    for (int i = 0; i < 3; ++i) {
        const ImVec2 a(x + (iw + 12.0f) * i, iy), b(a.x + iw, r.b.y - 22.0f);
        glass::panel(dl, a, b, glass::Style::Strong, theme::R_INSET, 1.0f, false);
        dl->AddCircleFilled(ImVec2(a.x + 32, a.y + 32), 16.0f, theme::INK, 32);
        ui::text(dl, f.ui, 14.0f, ImVec2(a.x + 32, a.y + 23), theme::WHITE, icons[i], 0.5f);
        ui::text(dl, f.semibold, 16.0f, ImVec2(a.x + 60, a.y + 22), theme::TEXT, titles[i]);
        ui::text(dl, f.mono, 13.0f, ImVec2(a.x + 18, a.y + 58), theme::MUTED, ui::ellipsize(f.mono, 13.0f, formulas[i], iw - 30));
    }
}

void verifyCard(App& app, ImDrawList* dl, const Rect& r) {
    const fonts::Set& f = fonts::get();
    IntegrityState& st = app.integrity;
    if (st.startVerify) {                                 // screenshot option (main_gui --verify / --forge-verify)
        st.startVerify = false;
#ifdef CHRONODB_DEMO_TOOLS
        if (st.forgeFirst) app.db->tamper("25k-0580:DS", "40", "@v3");
#endif
        startVerify(app);
        st.scanning = false;
    }
    glass::panel(dl, r.a, r.b, glass::Style::Dark, theme::R_CARD);
    const float cx = (r.a.x + r.b.x) * 0.5f, x = r.a.x + 24.0f, right = r.b.x - 24.0f;
    dl->AddCircleFilled(ImVec2(cx, r.a.y + 86), 46.0f, theme::rgba(255, 255, 255, 0.10f), 48);
    ui::text(dl, f.iconL, 34.0f, ImVec2(cx, r.a.y + 67), theme::ON_DARK, fonts::icon::SHIELD_CHECK, 0.5f);
    std::string title = "NOT VERIFIED YET", sub = "Check every seal and every node hash.";
    if (st.verified && st.scanning) {
        title = "CHECKING\xE2\x80\xA6";
        sub = "v" + std::to_string(scanned(app) < 0 ? 0 : scanned(app)) + " of v" + std::to_string(app.db->versions().head());
    } else if (st.verified && st.forged >= 0) {
        title = "V" + std::to_string(st.forged) + " WAS FORGED";
        sub = "Its seal no longer matches its contents.";
    } else if (st.verified) {
        const int n = app.db->versions().head() + 1;
        title = "ALL " + std::to_string(n) + " INTACT";
        sub = "Every seal matches its contents.";
    }
    ui::text(dl, f.titleL, 32.0f, ImVec2(cx, r.a.y + 150), theme::ON_DARK, ui::ellipsize(f.titleL, 32.0f, title, right - x), 0.5f);
    ui::text(dl, f.ui, 14.0f, ImVec2(cx, r.a.y + 200), theme::ON_DARK_MUTED, ui::ellipsize(f.ui, 14.0f, sub, right - x), 0.5f);
    if (ui::pill("verify", ImVec2(x, r.b.y - 128), std::string(fonts::icon::SHIELD_CHECK) + "  Verify whole history", ui::Tone::Light, true, right - x)) {
        startVerify(app);
    }
#ifdef CHRONODB_DEMO_TOOLS
    if (ui::pill("forge", ImVec2(x, r.b.y - 70), std::string(fonts::icon::ZAP) + "  Forge v3 \xC2\xB7 demo only", ui::Tone::OnDark, true, right - x)) {
        const Status s = app.db->tamper("25k-0580:DS", "40", "@v3");
        app.report(s);
        if (s.ok) {
            st.verified = false;
            st.forged = -1;
        }
    }
#else
    ui::text(dl, f.ui, 13.0f, ImVec2(cx, r.b.y - 56), theme::ON_DARK_MUTED, "Forging is only in demo builds.", 0.5f);
#endif
}

}  // namespace

void integrityVerify(App& app, bool forgeFirst) {
#ifdef CHRONODB_DEMO_TOOLS
    if (forgeFirst) app.report(app.db->tamper("25k-0580:DS", "40", "@v3"));
#else
    (void)forgeFirst;
#endif
    startVerify(app);
}

float drawIntegrity(App& app, ImVec2 origin, float width) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const fonts::Set& f = fonts::get();
    const float head = sectionHeader(app, origin, width, "04 \xC2\xB7 INTEGRITY", "HISTORY YOU CAN TRUST");
    const int sealed = app.db->versions().head() + 1;
    const std::string pill = std::string(fonts::icon::LINK) + "  " + std::to_string(sealed) + (sealed == 1 ? " version sealed" : " versions sealed");
    const float pw = ui::textWidth(f.ui, 15.0f, pill) + 44.0f;
    glass::panel(dl, ImVec2(origin.x + width - pw, origin.y + 34), ImVec2(origin.x + width, origin.y + 78), glass::Style::Solid, 22.0f, 1.0f, false);
    ui::text(dl, f.ui, 15.0f, ImVec2(origin.x + width - pw * 0.5f, origin.y + 47), theme::TEXT, pill, 0.5f);

    const float G = theme::GAP, y0 = origin.y + head, H = 386.0f;
    int order = 0;
    auto place = [&](const char* id, const Rect& r, void (*draw)(App&, ImDrawList*, const Rect&)) {
        ImGui::PushID(id);
        motion::beginReveal(dl, ImGui::GetID("card"), r.a, r.b, app.viewTop, app.viewBottom, order++);
        draw(app, dl, r);
        motion::endReveal(dl);
        ImGui::PopID();
    };
    if (app.narrow) {
        place("chain", Rect{ImVec2(origin.x, y0), ImVec2(origin.x + width, y0 + H)}, chainCard);
        place("verify", Rect{ImVec2(origin.x, y0 + H + G), ImVec2(origin.x + width, y0 + 2 * H + G)}, verifyCard);
        return head + 2 * H + G;
    }
    const float R = 340.0f;
    place("chain", Rect{ImVec2(origin.x, y0), ImVec2(origin.x + width - R - G, y0 + H)}, chainCard);
    place("verify", Rect{ImVec2(origin.x + width - R, y0), ImVec2(origin.x + width, y0 + H)}, verifyCard);
    return head + H;
}

}  // namespace gui
