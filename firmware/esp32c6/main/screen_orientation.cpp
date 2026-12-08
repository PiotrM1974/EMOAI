#include "screen_orientation.hpp"
#include "lvgl_bsp.h"
#include "esp_log.h"

namespace iskra {
namespace {
constexpr int32_t panel_size=480;
constexpr size_t max_pixels=size_t(panel_size)*LVGL_DRAW_BUFFER_ROWS;
uint8_t visited[(max_pixels+7)/8]{};
lv_display_t *screen=nullptr;

void rotate_flush(lv_event_t *event) {
    const auto degrees=lv_display_get_rotation(screen);
    if(degrees==LV_DISPLAY_ROTATION_0)return;
    auto *area=static_cast<lv_area_t*>(lv_event_get_param(event));
    auto *buffer=lv_display_get_buf_active(screen);
    const auto width=lv_area_get_width(area),height=lv_area_get_height(area);
    const size_t pixels=size_t(width)*height;
    if(pixels>max_pixels||buffer->header.stride!=size_t(width)*sizeof(uint16_t)) {
        ESP_LOGE("EMOAI","Display rotation received an unexpected draw buffer");
        return;
    }
    const auto rotation=degrees==LV_DISPLAY_ROTATION_90?ScreenRotation::Left90:
                        degrees==LV_DISPLAY_ROTATION_180?ScreenRotation::Inverted:ScreenRotation::Right90;
    rotate_rgb565(reinterpret_cast<uint16_t*>(buffer->data),width,height,rotation,visited);
    lv_display_rotate_area(screen,area);
}
}

bool init_screen_rotation() {
    auto *display=lv_display_get_default();
    if(!display)return false;
    const auto format=lv_display_get_color_format(display);
    if(lv_display_get_render_mode(display)!=LV_DISPLAY_RENDER_MODE_PARTIAL||
       lv_display_get_original_horizontal_resolution(display)!=panel_size||
       lv_display_get_original_vertical_resolution(display)!=panel_size||
       (format!=LV_COLOR_FORMAT_RGB565&&format!=LV_COLOR_FORMAT_RGB565_SWAPPED)) {
        ESP_LOGW("EMOAI","Automatic display rotation needs a 480x480 partial RGB565 display");
        return false;
    }
    screen=display;
    lv_display_add_event_cb(screen,rotate_flush,LV_EVENT_FLUSH_START,nullptr);
    return true;
}

bool set_screen_rotation(ScreenRotation rotation) {
    if(!screen||rotation==ScreenRotation::Unknown||Lvgl_lock(0)!=ESP_OK)return false;
    for(auto *input=lv_indev_get_next(nullptr);input;input=lv_indev_get_next(input)){
        if(lv_indev_get_display(input)==screen&&lv_indev_get_type(input)==LV_INDEV_TYPE_POINTER&&
           lv_indev_get_state(input)==LV_INDEV_STATE_PRESSED){
            Lvgl_unlock();
            return false;
        }
    }
    const auto degrees=rotation==ScreenRotation::Left90?LV_DISPLAY_ROTATION_90:
                       rotation==ScreenRotation::Inverted?LV_DISPLAY_ROTATION_180:
                       rotation==ScreenRotation::Right90?LV_DISPLAY_ROTATION_270:LV_DISPLAY_ROTATION_0;
    lv_display_set_rotation(screen,degrees);
    Lvgl_unlock();
    ESP_LOGI("EMOAI","Display rotation: %u degrees",static_cast<unsigned>(degrees)*90);
    return true;
}
}
