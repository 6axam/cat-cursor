#include <poll.h>
#include <glib-unix.h>
#include <gtk4-layer-shell.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <cstdio>
#include <cstring>
#include "follower.h"
#include "renderer.h"
#include "effects.h"
#include "input.h"

static const pet::Style* style = &pet::Style::Builtins.front();
static int size = 72;
static bool trace = false, useScroll = true, failed = false;
static sockaddr_un address{};
static pet::Follower follower;
static pet::Mouse mouse;
static pet::Point pointerPos;
static pet::RigFrame frame;
static pet::Renderer renderer;
static GtkWindow* window;
static GtkWidget *gl, *marks;
static GdkMonitor* monitor;
static GMainLoop* loop;
static gint64 previous;
static const char* names[] = {"idle", "walk",    "run",      "sit",      "loading", "sleep",
                              "wake", "leftPaw", "rightPaw", "bothPaws", "drag",    "fall",
                              "purr", "stretch", "meow",     "roll",     "play"};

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

static void onMouse(std::string_view key) {
    auto p = pointerPos;
    int x, y;
    if (key == "1+" && pointer(x, y)) p = {double(x), -double(y)};
    mouse.event(key, p);
}

static GtkWindow* layer(GdkMonitor* output, const char* name, int w, int h) {
    auto win = GTK_WINDOW(gtk_window_new());
    gtk_window_set_decorated(win, false);
    gtk_window_set_resizable(win, false);
    gtk_window_set_default_size(win, w, h);
    gtk_layer_init_for_window(win);
    gtk_layer_set_namespace(win, name);
    gtk_layer_set_layer(win, GTK_LAYER_SHELL_LAYER_OVERLAY);
    gtk_layer_set_monitor(win, output);
    gtk_layer_set_exclusive_zone(win, -1);
    gtk_layer_set_keyboard_mode(win, GTK_LAYER_SHELL_KEYBOARD_MODE_NONE);
    gtk_layer_set_anchor(win, GTK_LAYER_SHELL_EDGE_LEFT, true);
    gtk_layer_set_anchor(win, GTK_LAYER_SHELL_EDGE_TOP, true);
    g_signal_connect(win, "realize", G_CALLBACK(+[](GtkWidget* widget, gpointer) {
                         auto empty = cairo_region_create();
                         gdk_surface_set_input_region(gtk_native_get_surface(GTK_NATIVE(widget)), empty);
                         cairo_region_destroy(empty);
                     }),
                     nullptr);
    return win;
}

static void clearWindows() {
    if (window) gtk_window_destroy(window);
    window = nullptr;
}

static void createWindows(GdkMonitor* output) {
    clearWindows();
    g_set_object(&monitor, output);
    window = layer(output, "cat-cursor", std::lround(pet::Rig::CanvasW * follower.size),
                   std::lround(pet::Rig::CanvasH * follower.size));
    g_object_add_weak_pointer(G_OBJECT(window), reinterpret_cast<void**>(&window));
    gl = gtk_gl_area_new();
    gtk_gl_area_set_allowed_apis(GTK_GL_AREA(gl), GDK_GL_API_GL);
    gtk_gl_area_set_required_version(GTK_GL_AREA(gl), 3, 3);
    gtk_gl_area_set_auto_render(GTK_GL_AREA(gl), false);
    g_signal_connect(gl, "render", G_CALLBACK(+[](GtkGLArea*, GdkGLContext*, gpointer) -> gboolean {
                         try {
                             GLint vp[4];
                             glGetIntegerv(GL_VIEWPORT, vp);
                             renderer.draw(frame, vp[2], vp[3]);
                         } catch (const std::exception& e) {
                             g_printerr("Cat Cursor renderer: %s\n", e.what());
                             failed = true;
                             g_main_loop_quit(loop);
                         }
                         return TRUE;
                     }),
                     nullptr);
    g_signal_connect(gl, "unrealize", G_CALLBACK(+[](GtkGLArea* area, gpointer) {
                         gtk_gl_area_make_current(area);
                         if (!gtk_gl_area_get_error(area)) renderer.release();
                     }),
                     nullptr);
    auto overlay = GTK_OVERLAY(gtk_overlay_new());
    gtk_overlay_set_child(overlay, gl);
    marks = gtk_drawing_area_new();
    gtk_drawing_area_set_draw_func(
        GTK_DRAWING_AREA(marks),
        +[](GtkDrawingArea*, cairo_t* c, int w, int h, gpointer) {
            cairo_translate(c, 0, h);
            cairo_scale(c, w / pet::Rig::CanvasW, -w / pet::Rig::CanvasW);
            pet::effects(c, follower.anim, frame, *style);
        },
        nullptr, nullptr);
    gtk_overlay_add_overlay(overlay, marks);
    gtk_window_set_child(window, GTK_WIDGET(overlay));
}

static void place(GtkWindow* win, int x, int y) {
    gtk_layer_set_margin(win, GTK_LAYER_SHELL_EDGE_LEFT, x);
    gtk_layer_set_margin(win, GTK_LAYER_SHELL_EDGE_TOP, y);
    if (!gtk_widget_get_visible(GTK_WIDGET(win))) gtk_window_present(win);
}

static gboolean tick(gpointer) {
    int px, py;
    static int failures = 0;
    static int lastAct = -1;
    static gint64 lastDraw = 0;
    if (!pointer(px, py)) {
        if (++failures >= 30) {
            g_printerr("Lost Hyprland cursor IPC connection.\n");
            failed = true;
            g_main_loop_quit(loop);
            return G_SOURCE_REMOVE;
        }
    } else {
        failures = 0;
        pointerPos = {double(px), -double(py)};
        auto outputs = gdk_display_get_monitors(gdk_display_get_default());
        for (guint i = 0; i < g_list_model_get_n_items(outputs); ++i) {
            auto output = GDK_MONITOR(g_list_model_get_item(outputs, i));
            GdkRectangle rect;
            gdk_monitor_get_geometry(output, &rect);
            if (gdk_rectangle_contains_point(&rect, px, py)) {
                if (!window || output != monitor) {
                    createWindows(output);
                    follower.jump(pointerPos);
                }
                gint64 now = g_get_monotonic_time();
                double dt = std::clamp((now - previous) / 1e6, .001, .05);
                previous = now;
                follower.step(dt, pointerPos, mouse);
                if (trace && lastAct != int(follower.anim.act)) {
                    lastAct = int(follower.anim.act);
                    g_print("pose %s\n", names[lastAct]);
                }
                // Reduce GPU work during naps without delaying a click.
                const auto act = follower.anim.act;
                const bool quiet = follower.idle > 1.5 && (act == pet::Act::idle || act == pet::Act::sit);
                const auto interval = act == pet::Act::sleep ? 80000 : quiet ? 40000 : 0;
                if (gtk_widget_get_visible(GTK_WIDGET(window)) && now - lastDraw < interval) {
                    g_object_unref(output);
                    break;
                }
                lastDraw = now;
                frame = pet::buildFrame(follower.anim, *style);
                double k = follower.size;
                place(window, std::lround(follower.pos.x - rect.x - pet::Rig::OriginX * k),
                      std::lround(-follower.pos.y - rect.y - (pet::Rig::CanvasH - pet::Rig::OriginY) * k));
                if (auto error = gtk_gl_area_get_error(GTK_GL_AREA(gl))) {
                    g_printerr("OpenGL unavailable: %s\n", error->message);
                    failed = true;
                    g_main_loop_quit(loop);
                } else {
                    gtk_gl_area_queue_render(GTK_GL_AREA(gl));
                    gtk_widget_queue_draw(marks);
                }
                g_object_unref(output);
                break;
            }
            g_object_unref(output);
        }
    }
    g_timeout_add(follower.idle > 1.5 ? 16 : 12, tick, nullptr);
    return G_SOURCE_REMOVE;
}
int main(int argc, char** argv) {
    const char* toys[] = {"none", "yarn", "mouse", "feather", "fish", "any", nullptr};
    bool toggle = false;
    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--style") && i + 1 < argc) {
            ++i;
            auto& styles = pet::Style::Builtins;
            auto it = std::find_if(styles.begin(), styles.end(), [&](auto& s) {
                return s.id == argv[i] && s.animal != pet::Animal::picture;
            });
            if (it == styles.end()) {
                g_printerr("Unknown style.\n");
                return 2;
            }
            style = &*it;
        } else if (!strcmp(argv[i], "--toy") && i + 1 < argc && g_strv_contains(toys, argv[i + 1])) {
            follower.toy = pet::Toys::Read(argv[++i]);
        } else if (!strcmp(argv[i], "--wheel-only")) {
            useScroll = false;
        } else if (!strcmp(argv[i], "--size") && i + 1 < argc) {
            guint64 value;
            if (!g_ascii_string_to_unsigned(argv[++i], 10, 40, 240, &value, nullptr)) {
                g_printerr("Expected a size from 40 to 240.\n");
                return 2;
            }
            size = value;
        } else if (!strcmp(argv[i], "--toggle"))
            toggle = true;
        else {
            g_print("cat-cursor [--toggle] [--wheel-only] [--size 40..240] [--style "
                    "midnight|marmalade|tuxedo|calico|siamese|smoke|fox|bunny|bear|puppy|santa] [--toy "
                    "yarn|mouse|fish|feather|any|none]\n");
            return strcmp(argv[i], "--help") ? 2 : 0;
        }
    }
    const char* instance = g_getenv("HYPRLAND_INSTANCE_SIGNATURE");
    address.sun_family = AF_UNIX;
    if (!instance || snprintf(address.sun_path, sizeof address.sun_path, "%s/hypr/%s/.socket.sock",
                              g_get_user_runtime_dir(), instance) >= int(sizeof address.sun_path)) {
        g_printerr("Start cat-cursor inside Hyprland.\n");
        return 1;
    }
    auto app = g_application_new("io.github.catcursor.Linux", G_APPLICATION_DEFAULT_FLAGS);
    loop = g_main_loop_new(nullptr, false);
    g_signal_connect(app, "activate", G_CALLBACK(+[](GApplication*, gpointer) { g_main_loop_quit(loop); }),
                     nullptr);
    GError* error = nullptr;
    if (!g_application_register(app, nullptr, &error)) {
        g_printerr("%s\n", error->message);
        return 1;
    }
    if (g_application_get_is_remote(app)) {
        if (toggle) {
            g_application_activate(app);
            g_dbus_connection_flush_sync(g_application_get_dbus_connection(app), nullptr, nullptr);
        } else
            g_printerr("Already running. Use --toggle to stop.\n");
        return 0;
    }
    gdk_set_allowed_backends("wayland");
    if (!gtk_init_check() || !gtk_layer_is_supported()) {
        g_printerr("A Wayland display with layer-shell support is required.\n");
        return 1;
    }
    auto css = gtk_css_provider_new();
    gtk_css_provider_load_from_string(css, "window { background: transparent; box-shadow: none; }");
    gtk_style_context_add_provider_for_display(gdk_display_get_default(), GTK_STYLE_PROVIDER(css),
                                               GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(css);
    auto stop = +[](gpointer) -> gboolean {
        g_main_loop_quit(loop);
        return G_SOURCE_REMOVE;
    };
    g_unix_signal_add(SIGTERM, stop, nullptr);
    g_unix_signal_add(SIGINT, stop, nullptr);
    trace = g_getenv("CAT_CURSOR_TRACE") != nullptr;
    MouseInput input;
    follower.size = size / 100.;
    input.useScroll = useScroll;
    input.start(address, onMouse);
    tick(nullptr);
    if (!failed) g_main_loop_run(loop);
    clearWindows();
    g_clear_object(&monitor);
    g_object_unref(app);
    g_main_loop_unref(loop);
    return failed ? 1 : 0;
}
