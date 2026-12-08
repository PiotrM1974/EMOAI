#pragma once
#include "lvgl.h"
namespace iskra {
// Call while holding the LVGL lock. Password is local, never logged.
lv_obj_t *create_setup_screen(const char *password,lv_event_cb_t on_back,void *back_context);
}
