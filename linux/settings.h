#pragma once
#include "rig.h"
#include <glib.h>
#include <algorithm>
#include <cmath>

inline pet::Style readStyle(GKeyFile* file) {
    pet::Style s;
    auto str = [&](const char* key, std::string& value, bool color = false) {
        auto text = g_key_file_get_string(file, "style", key, nullptr);
        if (text && (!color || (strlen(text) == 6 && strspn(text,"0123456789abcdefABCDEF") == 6)))
            value = text;
        g_free(text);
    };
    auto num = [&](const char* key, double old, double lo, double hi) {
        GError* error = nullptr;
        double x = g_key_file_get_double(file, "style", key, &error);
        if (error || !std::isfinite(x)) x = old;
        g_clear_error(&error);
        return std::clamp(x, lo, hi);
    };
    str("id",s.id); str("name",s.name); str("word",s.word);
    str("imageFile",s.imageFile);
    if (!s.imageFile.empty()) s.emoji.clear();
    str("emoji",s.emoji);
    s.animal = pet::Animal(int(num("animal",0,0,5)));
    s.pattern = pet::Pattern(int(num("pattern",0,0,5)));
    s.accessory = pet::Accessory(int(num("accessory",0,0,3)));
    s.nose = g_key_file_get_boolean(file,"style","nose",nullptr);
#define COLOR(x) str(#x,s.x,true)
    COLOR(fur); COLOR(fur2); COLOR(inner); COLOR(eye); COLOR(pupil);
    COLOR(outline); COLOR(accent); COLOR(accessoryColor);
#undef COLOR
#define RANGE(x,lo,hi) s.x = num(#x,s.x,lo,hi)
    RANGE(pupilSize,.3,.95); RANGE(eyeSize,.6,1.4); RANGE(outlineWidth,0,2);
    RANGE(chub,.8,1.35); RANGE(head,.8,1.25); RANGE(ears,.5,1.5);
    RANGE(tail,.4,1.3); RANGE(fluff,.8,3);
#undef RANGE
    return s;
}
