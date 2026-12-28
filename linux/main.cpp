#include <poll.h>
#include <glib-unix.h>
#include <gtk4-layer-shell.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <cstdio>
#include <cstring>
#include "motion.h"
#include "draw.h"
#include "input.h"

static const char* style = "midnight";
static int size = 88;
static sockaddr_un address{};
static Motion motion;
static Reactions reactions;
static int lastX, lastY;
static bool sampled;
static bool trace;
static std::string_view lastAct;

static bool pointer(int&, int&);
static void onMouse(std::string_view key) {
    if (key=="reset") { reactions={}; return; }
    int x=lastX, y=lastY;
    if (key=="1+") pointer(x,y);
    reactions.event(key,x,y);
}
static GtkWindow* window;
static GdkMonitor* monitor;
static GMainLoop* loop;
static gint64 previous;

// Query Hyprland directly. Never spawn hyprctl per frame or open input devices.
static bool pointer(int& x, int& y) {
    int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
    if (fd < 0) return false;
    bool ok = connect(fd, reinterpret_cast<sockaddr*>(&address), sizeof address) == 0;
    constexpr char request[] = "/cursorpos";
    if (ok) ok = send(fd, request, sizeof request - 1, MSG_NOSIGNAL) == sizeof request - 1;
    char response[80]{};
    if (ok) {
        pollfd p{fd, POLLIN, 0};
        ok = poll(&p, 1, 50) > 0 && recv(fd, response, sizeof response - 1, 0) > 0;
    }
    close(fd);
    return ok && std::sscanf(response, "%d, %d", &x, &y) == 2;
}

static void paint(GtkDrawingArea*, cairo_t* cr, int w, int h, gpointer) {
    cairo_translate(cr, w*.5, h*.5);
    cairo_scale(cr, w/128., h/128.);
    draw_pet(cr, style, motion.facing, motion.speed, motion.phase, reactions.sleepTime(),
             reactions.act.data(), reactions.poseTime());
}

static void create_window(GdkMonitor* output) {
    if (window) gtk_window_destroy(window);
    g_set_object(&monitor, output);
    motion = {};
    window = GTK_WINDOW(gtk_window_new());
    gtk_window_set_decorated(window, false);
    gtk_window_set_resizable(window, false);
    gtk_window_set_default_size(window, size, size);
    gtk_layer_init_for_window(window);
    gtk_layer_set_namespace(window, "cat-cursor");
    gtk_layer_set_layer(window, GTK_LAYER_SHELL_LAYER_OVERLAY);
    gtk_layer_set_monitor(window, output);
    gtk_layer_set_exclusive_zone(window, -1);
    gtk_layer_set_keyboard_mode(window, GTK_LAYER_SHELL_KEYBOARD_MODE_NONE);
    gtk_layer_set_anchor(window, GTK_LAYER_SHELL_EDGE_LEFT, true);
    gtk_layer_set_anchor(window, GTK_LAYER_SHELL_EDGE_TOP, true);
    auto area = gtk_drawing_area_new();
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(area), paint, nullptr, nullptr);
    gtk_window_set_child(window, area);
    g_signal_connect(window, "realize", G_CALLBACK(+[](GtkWidget* widget, gpointer) {
        auto empty = cairo_region_create();
        gdk_surface_set_input_region(gtk_native_get_surface(GTK_NATIVE(widget)), empty);
        cairo_region_destroy(empty);
    }), nullptr);
    g_signal_connect(window, "destroy", G_CALLBACK(+[](GtkWidget*, gpointer) {
        window = nullptr;
    }), nullptr);
}

static gboolean tick(gpointer) {
    int px, py;
    static int failures = 0;
    if (!pointer(px, py)) {
        if (++failures >= 30) {
            g_printerr("Lost Hyprland cursor IPC connection.\n");
            g_main_loop_quit(loop);
            return G_SOURCE_REMOVE;
        }
    } else {
        failures = 0;
        auto outputs = gdk_display_get_monitors(gdk_display_get_default());
        for (guint i = 0; i < g_list_model_get_n_items(outputs); ++i) {
            auto output = GDK_MONITOR(g_list_model_get_item(outputs, i));
            GdkRectangle rect;
            gdk_monitor_get_geometry(output, &rect);
            if (gdk_rectangle_contains_point(&rect, px, py)) {
                if (!window || output != monitor) create_window(output);
                gint64 now = g_get_monotonic_time();
                double dt = std::clamp((now-previous)/1e6, .001, .1);
                previous = now;
                reactions.step(dt,px,py,sampled?px-lastX:0,sampled?py-lastY:0);
                lastX=px; lastY=py; sampled=true;
                if (trace && lastAct!=reactions.act) {
                    lastAct=reactions.act;
                    g_print("pose %s\n",lastAct.data());
                }
                motion.step(dt, px-rect.x, py-rect.y, rect.width, rect.height, size, reactions.dragging);
                gtk_layer_set_margin(window, GTK_LAYER_SHELL_EDGE_LEFT, std::lround(motion.x));
                gtk_layer_set_margin(window, GTK_LAYER_SHELL_EDGE_TOP, std::lround(motion.y));
                if (!gtk_widget_get_visible(GTK_WIDGET(window))) gtk_window_present(window);
                gtk_widget_queue_draw(GTK_WIDGET(window));
                g_object_unref(output);
                break;
            }
            g_object_unref(output);
        }
    }
    g_timeout_add(reactions.idle > 2 && reactions.act=="idle" ? 50 : 16, tick, nullptr);
    return G_SOURCE_REMOVE;
}

int main(int argc, char** argv) {
    const char* styles[] = {"midnight","marmalade","tuxedo","calico","siamese","smoke",nullptr};
    bool toggle = false;
    for (int i=1; i<argc; ++i) {
        if (!strcmp(argv[i],"--style") && i+1<argc && g_strv_contains(styles,argv[i+1])) {
            style = argv[++i];
        } else if (!strcmp(argv[i],"--size") && i+1<argc) {
            guint64 value;
            if (!g_ascii_string_to_unsigned(argv[++i],10,40,240,&value,nullptr)) {
                g_printerr("Expected a size from 40 to 240.\n");
                return 2;
            }
            size = value;
        } else if (!strcmp(argv[i],"--toggle")) toggle = true;
        else {
            g_print("cat-cursor [--toggle] [--size 40..240] [--style midnight|marmalade|tuxedo|calico|siamese|smoke]\n");
            return strcmp(argv[i],"--help") ? 2 : 0;
        }
    }
    const char* instance = g_getenv("HYPRLAND_INSTANCE_SIGNATURE");
    address.sun_family = AF_UNIX;
    if (!instance || snprintf(address.sun_path,sizeof address.sun_path,"%s/hypr/%s/.socket.sock",
                              g_get_user_runtime_dir(),instance) >= int(sizeof address.sun_path)) {
        g_printerr("Start cat-cursor inside Hyprland.\n");
        return 1;
    }
    auto app = g_application_new("io.github.catcursor.Linux", G_APPLICATION_DEFAULT_FLAGS);
    loop = g_main_loop_new(nullptr,false);
    g_signal_connect(app, "activate", G_CALLBACK(+[](GApplication*, gpointer) {
        g_main_loop_quit(loop);
    }), nullptr);
    GError* error = nullptr;
    if (!g_application_register(app,nullptr,&error)) {
        g_printerr("%s\n", error->message);
        return 1;
    }
    if (g_application_get_is_remote(app)) {
        if (toggle) {
            g_application_activate(app);
            g_dbus_connection_flush_sync(
                g_application_get_dbus_connection(app),nullptr,nullptr);
        } else g_printerr("Already running. Use --toggle to stop.\n");
        return 0;
    }
    gdk_set_allowed_backends("wayland");
    if (!gtk_init_check() || !gtk_layer_is_supported()) {
        g_printerr("A Wayland display with layer-shell support is required.\n");
        return 1;
    }
    auto css = gtk_css_provider_new();
    gtk_css_provider_load_from_string(css, "window { background: transparent; box-shadow: none; }");
    gtk_style_context_add_provider_for_display(gdk_display_get_default(),
        GTK_STYLE_PROVIDER(css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(css);
    auto stop = +[](gpointer) -> gboolean { g_main_loop_quit(loop); return G_SOURCE_REMOVE; };
    g_unix_signal_add(SIGTERM,stop,nullptr);
    g_unix_signal_add(SIGINT,stop,nullptr);
    trace=g_getenv("CAT_CURSOR_TRACE")!=nullptr;
    MouseInput input;
    input.start(address,onMouse);
    tick(nullptr);
    g_main_loop_run(loop);
    if (window) gtk_window_destroy(window);
    g_clear_object(&monitor);
    g_object_unref(app);
    g_main_loop_unref(loop);
    return 0;
}
