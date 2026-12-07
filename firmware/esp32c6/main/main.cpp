#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_system.h"
#include "driver/gpio.h"
#include "lvgl_bsp.h"
#include "power_bsp.h"
#include "interaction.hpp"
#include "ambient.hpp"
#include "eyes.hpp"

static I2cMasterBus bus(7,8,0);
static iskra::Eyes eyes;
static iskra::Interaction interaction;
static void render(lv_timer_t *) { eyes.draw(uint32_t(esp_timer_get_time()/1000)); }

extern "C" void app_main() {
    ESP_LOGI("EMOAI", "Native bring-up; network/audio integration pending; heap=%lu", (unsigned long)esp_get_free_heap_size());
    Custom_PmicPortInit(&bus,0x34);
    auto display = new DisplayPort(bus,480,480);
    display->DisplayPort_TouchInit();
    Lvgl_PortInit(*display);
    if (Lvgl_lock(-1)==ESP_OK) {
        eyes.init();
        lv_timer_create(render,33,nullptr);
        Lvgl_unlock();
    }
    // This bring-up entry point is not released/flashed as the finished product.
    for (;;) vTaskDelay(pdMS_TO_TICKS(1000));
}
