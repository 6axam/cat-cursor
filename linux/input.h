#pragma once
#include <glib-unix.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <string>
#include <cstring>
#include <cerrno>
#include <string_view>
#include <filesystem>

// Temporary, non-consuming callbacks in the current Hyprland Lua session.
// Keep handles so we never unbind a user's own mouse shortcuts.
struct MouseInput {
    bool useScroll = true, plugin = false;
    std::string ownedPlugin;
    int fd = -1;
    guint watch = 0;
    std::string pending;
    void (*notify)(std::string_view) = nullptr;
    static constexpr auto cleanup = R"(
if _cat_cursor_linux then
    for _,bind in ipairs(_cat_cursor_linux) do bind:unbind() end
    _cat_cursor_linux=nil
end
)";
    static constexpr auto setup = R"(
_cat_cursor_linux={}
local function listen(key, action, release)
    local bind=hl.bind(key, hl.dsp.event("cat-cursor:"..action),
        {non_consuming=true, ignore_mods=true, release=release, description="Cat Cursor "..action})
    table.insert(_cat_cursor_linux,bind)
end
for i=1,3 do
    listen("mouse:"..(271+i), i.."+",false)
    listen("mouse:"..(271+i), i.."-",true)
end
)";
    static constexpr auto wheel = R"(
listen("mouse_up","up",false)
listen("mouse_down","down",false)
listen("mouse_left","up",false)
listen("mouse_right","down",false)
)";
    static std::string hyprctl(const char* command, const char* arg = nullptr) {
        const char* args[] = {"hyprctl", "plugin", command, arg, nullptr};
        gchar* output = nullptr;
        int status = 0;
        bool ok = g_spawn_sync(nullptr, const_cast<char**>(args), nullptr, G_SPAWN_SEARCH_PATH, nullptr,
                               nullptr, &output, nullptr, &status, nullptr);
        std::string result = ok && !status && output ? output : "";
        g_free(output);
        return result;
    }
    static bool loaded() { return hyprctl("list").find("Plugin cat-cursor-scroll by ") != std::string::npos; }
    void startScroll() {
        if (!useScroll) return;
        std::error_code ec;
        auto exe = std::filesystem::read_symlink("/proc/self/exe", ec);
        if (ec || exe.parent_path().filename() != "bin") return;
        auto file = exe.parent_path().parent_path() / "lib" / "cat-cursor" / "scroll.so";
        if (!std::filesystem::is_regular_file(file, ec)) return;
        if (loaded()) {
            plugin = true;
            return;
        }
        auto result = hyprctl("load", file.c_str());
        plugin = loaded();
        if (plugin)
            ownedPlugin = file.string();
        else
            g_warning("Cat Cursor scroll module unavailable, using wheel bindings: %s", result.c_str());
    }
    void configure(bool enable) {
        std::string code = cleanup;
        if (enable) code += setup;
        if (enable && !plugin) code += wheel;
        const char* args[] = {"hyprctl", "eval", code.c_str(), nullptr};
        gchar* result = nullptr;
        int status = 0;
        if (!g_spawn_sync(nullptr, const_cast<char**>(args), nullptr, G_SPAWN_SEARCH_PATH, nullptr, nullptr,
                          &result, nullptr, &status, nullptr) ||
            status || !result || !g_str_has_prefix(result, "ok"))
            g_warning("Hyprland mouse callbacks unavailable: %s", result ? result : "hyprctl failed");
        g_free(result);
    }
    void line(std::string_view msg) {
        constexpr std::string_view prefix = "custom>>cat-cursor:";
        if (msg.substr(0, prefix.size()) == prefix)
            notify(msg.substr(prefix.size()));
        else if (msg == "configreloaded>>") {
            notify("reset");
            configure(true);
        }
    }
    static gboolean readEvents(gint socket, GIOCondition, gpointer data) {
        auto& self = *static_cast<MouseInput*>(data);
        char buf[4096];
        auto n = recv(socket, buf, sizeof buf, 0);
        if (n < 0 && (errno == EAGAIN || errno == EINTR)) return G_SOURCE_CONTINUE;
        if (n <= 0) {
            self.watch = 0;
            self.notify("reset");
            g_warning("Hyprland event connection closed");
            return G_SOURCE_REMOVE;
        }
        self.pending.append(buf, n);
        size_t end;
        while ((end = self.pending.find('\n')) != std::string::npos) {
            self.line(std::string_view(self.pending).substr(0, end));
            self.pending.erase(0, end + 1);
        }
        return G_SOURCE_CONTINUE;
    }
    void start(sockaddr_un address, void (*callback)(std::string_view)) {
        notify = callback;
        std::string path = address.sun_path;
        path.insert(path.size() - 5, "2");
        if (path.size() >= sizeof address.sun_path) return;
        std::strcpy(address.sun_path, path.c_str());
        fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
        if (fd < 0 || connect(fd, reinterpret_cast<sockaddr*>(&address), sizeof address) < 0) {
            g_warning("Cannot connect to Hyprland event socket");
            if (fd >= 0) close(fd);
            fd = -1;
            return;
        }
        watch = g_unix_fd_add(fd, GIOCondition(G_IO_IN | G_IO_HUP | G_IO_ERR), readEvents, this);
        startScroll();
        configure(true);
    }
    ~MouseInput() {
        if (watch) g_source_remove(watch);
        if (fd >= 0) {
            close(fd);
            configure(false);
            if (!ownedPlugin.empty()) hyprctl("unload", ownedPlugin.c_str());
        }
    }
};
