// Hyprland's mouse_up/down binds only receive SOURCE_WHEEL. This optional
// listener sees touchpad and continuous axes too. It never consumes input.
#include <hyprland/src/plugins/PluginAPI.hpp>
#include <hyprland/src/ipc/s2/S2.hpp>
#include <cmath>
#include <format>
#include <stdexcept>

static CHyprSignalListener axis;
APICALL EXPORT std::string PLUGIN_API_VERSION() { return HYPRLAND_API_VERSION; }

APICALL EXPORT PLUGIN_DESCRIPTION_INFO PLUGIN_INIT(HANDLE) {
    if (std::string_view(__hyprland_api_get_hash()) != __hyprland_api_get_client_hash())
        throw std::runtime_error("Rebuild cat-cursor-scroll against running Hyprland");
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
    return {"cat-cursor-scroll", "Pass wheel and touchpad distance to Cat Cursor", "Cat Cursor", "0.3.1"};
}
APICALL EXPORT void PLUGIN_EXIT() { axis.reset(); }
