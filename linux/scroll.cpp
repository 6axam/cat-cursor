// Hyprland's mouse_up/down binds only receive SOURCE_WHEEL. This optional
// listener sees touchpad and continuous axes too. It never consumes input.
#include <hyprland/src/plugins/PluginAPI.hpp>
#include <hyprland/src/ipc/s2/S2.hpp>
#include <cmath>
#include <stdexcept>

static CHyprSignalListener axis;
APICALL EXPORT std::string PLUGIN_API_VERSION() { return HYPRLAND_API_VERSION; }

APICALL EXPORT PLUGIN_DESCRIPTION_INFO PLUGIN_INIT(HANDLE) {
    if (std::string_view(__hyprland_api_get_hash()) != __hyprland_api_get_client_hash())
        throw std::runtime_error("Rebuild cat-cursor-scroll against running Hyprland");
    axis = Event::bus()->m_events.input.mouse.axis.listen(
        [](const IPointer::SAxisEvent& e, Event::SCallbackInfo& info) {
            if (info.cancelled || !std::isfinite(e.delta) || e.delta == 0) return;
            // A single swipe produces many samples. Coalesce them without
            // delaying the first frame or a change of direction.
            static uint32_t last = 0;
            static int direction = 0;
            int sign = e.delta < 0 ? -1 : 1;
            if (direction == sign && uint32_t(e.timeMs - last) < 32) return;
            last = e.timeMs;
            direction = sign;
            if (auto& socket = IPC::Socket2::sock(); socket)
                socket->postEvent({"custom", sign < 0 ? "cat-cursor:up" : "cat-cursor:down"});
        });
    return {"cat-cursor-scroll", "Pass wheel and touchpad direction to Cat Cursor", "Cat Cursor", "0.3.0"};
}
APICALL EXPORT void PLUGIN_EXIT() { axis.reset(); }
