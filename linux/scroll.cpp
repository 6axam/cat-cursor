// Hyprland's mouse_up/down binds only receive SOURCE_WHEEL. This optional
// listener sees touchpad and continuous axes too. It never consumes input.
#include <hyprland/src/plugins/PluginAPI.hpp>
#include <hyprland/src/ipc/s2/S2.hpp>
#include <cmath>
#include <format>
#include <stdexcept>

#include <hyprland/src/desktop/state/FocusState.hpp>
#include <hyprland/src/desktop/view/window/Window.hpp>
#include <hyprland/src/managers/fullscreen/FullscreenController.hpp>
#include <hyprland/src/managers/SeatManager.hpp>
#include <hyprland/src/protocols/CursorShape.hpp>
#include <hyprland/src/ipc/s1/S1.hpp>

static CHyprSignalListener axis, activity, shape, focus, cursor;
static bool typed = false, waiting = false;
static SP<IPC::Socket1::SCommand> command;
static HANDLE owner;

APICALL EXPORT std::string PLUGIN_API_VERSION() { return HYPRLAND_API_VERSION; }

APICALL EXPORT PLUGIN_DESCRIPTION_INFO PLUGIN_INIT(HANDLE handle) {
    if (std::string_view(__hyprland_api_get_hash()) != __hyprland_api_get_client_hash())
        throw std::runtime_error("Rebuild cat-cursor-scroll against running Hyprland");
    owner = handle;
    // Only a coalesced activity bit. Never read, retain or send key codes.
    activity = Event::bus()->m_events.input.keyboard.key.listen(
        [](const IKeyboard::SKeyEvent&, Event::SCallbackInfo&) { typed = true; });
    if (PROTO::cursorShape)
        shape = PROTO::cursorShape->m_events.setShape.listen([](const CCursorShapeProtocol::SSetShapeEvent& e) {
            waiting = e.shape == WP_CURSOR_SHAPE_DEVICE_V1_SHAPE_WAIT ||
                      e.shape == WP_CURSOR_SHAPE_DEVICE_V1_SHAPE_PROGRESS;
        });
    focus = g_pSeatManager->m_events.pointerFocusChange.listen([] { waiting = false; });
    cursor = g_pSeatManager->m_events.setCursor.listen([](const auto&) { waiting = false; });
    command = HyprlandAPI::registerHyprCtlCommand(handle, {
        .name = "catcursorstate",
        .handler = [](const IPC::Socket1::SRequest&) -> IPC::Socket1::SResponse {
            auto w = Desktop::focusState()->window();
            bool full = w && Fullscreen::controller()->isFullscreen(w, Fullscreen::FSMODE_FULLSCREEN);
            bool menu = w && w->popupMappedTreeSize() > 0;
            int bits = int(typed) | int(waiting) << 1 | int(menu) << 2 | int(full) << 3;
            typed = false;
            return std::format("cat-state {}", bits);
        }});
    axis = Event::bus()->m_events.input.mouse.axis.listen(
        [](const IPointer::SAxisEvent& e, Event::SCallbackInfo& info) {
            // High-resolution wheels report fractions of a 120-unit detent.
            // Keep every touchpad sample, including short final movements.
            const double steps = e.source == WL_POINTER_AXIS_SOURCE_WHEEL && e.deltaDiscrete
                                     ? e.deltaDiscrete / 120.0
                                     : e.delta / 15.0;
            if (info.cancelled || !std::isfinite(steps) || steps == 0) return;
            if (auto& socket = IPC::Socket2::sock(); socket)
                socket->postEvent({"custom", std::format("cat-cursor:scroll:{}", steps)});
        });
    return {"cat-cursor-scroll", "Scroll distance and desktop state for Cat Cursor", "Cat Cursor", "0.4.0"};
}
APICALL EXPORT void PLUGIN_EXIT() {
    if (command) HyprlandAPI::unregisterHyprCtlCommand(owner, command);
    command.reset();
    activity.reset(); shape.reset(); focus.reset(); cursor.reset(); axis.reset();
}
