#pragma once
#include <pulse/glib-mainloop.h>
#include <pulse/pulseaudio.h>
#include <optional>
#include <cmath>

// Subscribe to the default output only. No recording streams or per-frame subprocesses.
class OutputVolume {
    pa_glib_mainloop* loop = pa_glib_mainloop_new(nullptr);
    pa_context* ctx = nullptr;
    std::optional<float> last;
    guint retry = 0;
    static void drop(pa_operation* op) { if (op) pa_operation_unref(op); }
    void sample() {
        drop(pa_context_get_sink_info_by_name(ctx, "@DEFAULT_SINK@", [](pa_context*,const pa_sink_info* i,int end,void* data){
            if (end || !i) return;
            auto& self = *static_cast<OutputVolume*>(data);
            float level = i->mute ? 0.f : float(pa_cvolume_max(&i->volume))/PA_VOLUME_NORM;
            if (self.last && std::abs(*self.last-level) > .004f) self.changed = std::min(1.f,level);
            self.last = level;
        },this));
    }
    void clear() {
        if (!ctx) return;
        pa_context_set_state_callback(ctx,nullptr,nullptr);
        pa_context_disconnect(ctx);
        pa_context_unref(ctx);
        ctx = nullptr;
        last.reset();
    }
    void reconnect() {
        if (!retry) retry = g_timeout_add_seconds(5,[](gpointer p)->gboolean {
            auto& self = *static_cast<OutputVolume*>(p);
            self.retry = 0;
            self.start();
            return G_SOURCE_REMOVE;
        },this);
    }
public:
    std::optional<float> changed;
    void start() {
        clear();
        if (!loop) return;
        ctx = pa_context_new(pa_glib_mainloop_get_api(loop),"Cat Cursor");
        if (!ctx) return;
        pa_context_set_state_callback(ctx,[](pa_context* c,void* p){
            auto& self = *static_cast<OutputVolume*>(p);
            switch(pa_context_get_state(c)) {
            case PA_CONTEXT_READY:
                pa_context_set_subscribe_callback(c,[](pa_context*,pa_subscription_event_type_t,uint32_t,void* d){
                    static_cast<OutputVolume*>(d)->sample();
                },p);
                drop(pa_context_subscribe(c,pa_subscription_mask_t(PA_SUBSCRIPTION_MASK_SINK|PA_SUBSCRIPTION_MASK_SERVER),nullptr,nullptr));
                self.sample();
                break;
            case PA_CONTEXT_FAILED: case PA_CONTEXT_TERMINATED: self.reconnect(); break;
            default: break;
            }
        },this);
        if (pa_context_connect(ctx,nullptr,PA_CONTEXT_NOAUTOSPAWN,nullptr)<0) reconnect();
    }
    ~OutputVolume() {
        if (retry) g_source_remove(retry);
        clear();
        if (loop) pa_glib_mainloop_free(loop);
    }
};
