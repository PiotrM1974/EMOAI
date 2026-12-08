#pragma once

#include "lvgl.h"
#include "display_bsp.h"

constexpr unsigned LVGL_DRAW_BUFFER_ROWS=24;

void Lvgl_PortInit(DisplayPort &display);
void Lvgl_Refresh(void);
esp_err_t Lvgl_lock(int timeout_ms);
void Lvgl_unlock(void);
