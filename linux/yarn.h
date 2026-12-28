#pragma once

// Logical desktop coordinates, Y up, like Follower. GTK handles output scaling.
struct YarnMotion {
    pet::Point pos, velocity, last;
    bool grabbed = false, dismiss = false;

    void toss(pet::Point p, double scale) {
        pos = last = p;
        velocity = {pet::random(380, 620) * scale * (pet::random(0, 1) < .5 ? -1 : 1),
                    pet::random(-300, 300) * scale};
        grabbed = dismiss = false;
    }

    void release(double scale) {
        if (!grabbed) return;
        grabbed = false;
        double speed = std::hypot(velocity.x, velocity.y);
        if (speed > 1600 * scale) {
            velocity.x *= 1600 * scale / speed;
            velocity.y *= 1600 * scale / speed;
        }
    }

    double step(pet::Point p, double dt, double scale, bool held, const GdkRectangle& bounds) {
        double r = 17 * scale;
        double px = (p.x - last.x) / dt, py = (p.y - last.y) / dt;
        last = p;
        auto& [vx, vy] = velocity;
        if (grabbed) {
            double spin = (p.x - pos.x) / r;
            vx += (px - vx) * .35;
            vy += (py - vy) * .35;
            pos = p;
            return spin;
        }
        // Like the Windows overlay, the fast-moving pointer is the cat's contact point.
        double ox = pos.x - p.x, oy = pos.y - p.y;
        double distance = std::hypot(ox, oy), speed = std::hypot(px, py);
        if (!held && distance < r + 4 && speed > 420 * scale) {
            double push = std::min(700 * scale, speed * .45);
            vx = (ox * .4 / std::max(distance, 1.) + px / speed) * push;
            vy = (oy * .4 / std::max(distance, 1.) + py / speed) * push;
        }
        double spin = vx * dt / r;
        pos.x += vx * dt;
        pos.y += vy * dt;
        double friction = std::exp(-1.5 * dt);
        vx *= friction;
        vy *= friction;
        if (std::hypot(vx, vy) < 3) vx = vy = 0;
        auto bounce = [r](double& x, double& v, double edge, double length) {
            if (length <= 2 * r) {
                x = edge + length / 2;
                v = 0;
            } else if (x < edge + r) {
                x = edge + r;
                v = std::abs(v) * .7;
            } else if (x > edge + length - r) {
                x = edge + length - r;
                v = -std::abs(v) * .7;
            }
        };
        bounce(pos.x, vx, bounds.x, bounds.width);
        bounce(pos.y, vy, -bounds.y - bounds.height, bounds.height);
        return spin;
    }
};

static YarnMotion ball;

static void releaseYarn() {
    ball.release(configuredSize);
}

static void yarnInputRegion(GtkWidget* widget) {
    auto surface = gtk_native_get_surface(gtk_widget_get_native(widget));
    int w = gtk_widget_get_width(widget), h = gtk_widget_get_height(widget);
    if (!surface || !w || !h) return;
    // Only the circular body intercepts events. Transparent corners and thread pass through.
    auto region = cairo_region_create();
    double r = 17.8 * std::min(w, h) / 64.;
    for (int y = 0; y < h; ++y) {
        double dy = y + .5 - h / 2.;
        if (std::abs(dy) >= r) continue;
        int left = std::ceil(w / 2. - std::sqrt(r * r - dy * dy) - .5);
        cairo_rectangle_int_t row{left, y, w - 2 * left, 1};
        if (row.width > 0) cairo_region_union_rectangle(region, &row);
    }
    gdk_surface_set_input_region(surface, region);
    cairo_region_destroy(region);
}

static void drawYarn(GtkDrawingArea*, cairo_t* c, int w, int h, gpointer) {
    cairo_translate(c, w / 2., h / 2.);
    cairo_scale(c, w / 64., h / 64.);
    cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
    cairo_save(c);
    cairo_translate(c, 4, 15);
    cairo_scale(c, 17, 5.5);
    cairo_arc(c, 0, 0, 1, 0, 2 * pet::PI);
    cairo_set_source_rgba(c, 0, 0, 0, .14);
    cairo_fill(c);
    cairo_restore(c);
    for (bool outline : {true, false}) {
        if (outline) cairo_set_source_rgb(c, 1, 1, 1);
        else cairo_set_source_rgb(c, .761, .227, .329);
        cairo_set_line_width(c, outline ? 4.6 : 2.);
        cairo_move_to(c, 6, 14);
        cairo_curve_to(c, 16, 24, 20, 10, 29, 17);
        cairo_stroke(c);
        cairo_arc(c, 0, 0, outline ? 17.8 : 16., 0, 2 * pet::PI);
        cairo_fill(c);
    }
    cairo_arc(c, 0, 0, 15.6, 0, 2 * pet::PI);
    cairo_clip(c);
    cairo_set_source_rgb(c, .557, .133, .224);
    cairo_set_line_width(c, 1.1);
    for (double turn : {.5, -1., 2.2}) {
        cairo_save(c);
        cairo_rotate(c, ballAngle - turn);
        for (int i = 0; i < (turn == .5 ? 5 : 4); ++i) {
            double q = 3 + i * 3.2;
            cairo_move_to(c, -16, 5 - q);
            cairo_curve_to(c, -16. / 3, -q - 3, 3.68, -q - 3.7, 11.2, 3 - q);
            cairo_stroke(c);
        }
        cairo_restore(c);
    }
}

static gboolean yarnEvent(GtkEventControllerLegacy*, GdkEvent* event, gpointer) {
    auto type = gdk_event_get_event_type(event);
    if (type != GDK_BUTTON_PRESS && type != GDK_BUTTON_RELEASE) return FALSE;
    auto button = gdk_button_event_get_button(event);
    if (button == GDK_BUTTON_PRIMARY) {
        if (type == GDK_BUTTON_RELEASE) releaseYarn();
        else {
            ball.grabbed = true;
            ball.velocity = {};
            ball.last = pointerPos;
        }
    } else if (button == GDK_BUTTON_SECONDARY && type == GDK_BUTTON_PRESS)
        ball.dismiss = true;
    return TRUE;
}

static std::optional<pet::Point> moveBall(const GdkRectangle& rect, double dt) {
    if (!yarn) return {};
    double k = configuredSize;
    int width = std::ceil(64 * k);
    if (!ballWindow) {
        ball.toss(pointerPos, k);
        ballWindow = layer(monitor, "cat-cursor-yarn", width, width);
        g_object_add_weak_pointer(G_OBJECT(ballWindow), reinterpret_cast<void**>(&ballWindow));
        gtk_widget_set_opacity(GTK_WIDGET(ballWindow), opacity);
        auto area = gtk_drawing_area_new();
        gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(area), drawYarn, nullptr, nullptr);
        g_signal_connect(area, "resize", G_CALLBACK(+[](GtkDrawingArea* area, int, int, gpointer) {
            yarnInputRegion(GTK_WIDGET(area));
        }), nullptr);
        g_signal_connect(area, "map", G_CALLBACK(+[](GtkWidget* area, gpointer) {
            yarnInputRegion(area);
        }), nullptr);
        auto controller = gtk_event_controller_legacy_new();
        g_signal_connect(controller, "event", G_CALLBACK(yarnEvent), nullptr);
        gtk_widget_add_controller(area, controller);
        gtk_window_set_child(ballWindow, area);
    }
    if (ball.dismiss) {
        destroyLayer(ballWindow);
        yarn = false;
        auto path = std::string(g_get_user_config_dir()) + "/cat-cursor/settings.ini";
        g_autoptr(GKeyFile) config = g_key_file_new();
        if (g_key_file_load_from_file(config, path.c_str(), G_KEY_FILE_KEEP_COMMENTS, nullptr)) {
            g_key_file_set_boolean(config, "cursor", "yarn", false);
            if (!g_key_file_save_to_file(config, path.c_str(), nullptr))
                g_warning("Could not save yarn setting");
        }
        return {};
    }
    auto output = gtk_layer_get_monitor(ballWindow);
    if (!output || !gdk_monitor_is_valid(output) || (ball.grabbed && output != monitor)) {
        output = monitor;
        gtk_layer_set_monitor(ballWindow, output);
    }
    GdkRectangle bounds = rect;
    if (output != monitor) gdk_monitor_get_geometry(output, &bounds);
    double spin = ball.step(pointerPos, dt, k, mouse.held & 1, bounds);
    if (spin) {
        ballAngle = std::remainder(ballAngle + spin, 2 * pet::PI);
        gtk_widget_queue_draw(gtk_window_get_child(ballWindow));
    }
    place(ballWindow, std::lround(ball.pos.x - bounds.x - width / 2.),
          std::lround(-ball.pos.y - bounds.y - width / 2.));
    if (output != monitor) return {};
    return ball.pos;
}
