#include "setup_screen.hpp"
#include "esp_log.h"
#include <cstdio>
#include <cstring>
namespace iskra {
static lv_obj_t *qr=nullptr,*heading=nullptr,*button_text=nullptr;
static bool url_page=false;
static char wifi_payload[96]{};
static void update(){
    const char *payload=url_page?"http://192.168.4.1":wifi_payload;
    if(lv_qrcode_update(qr,payload,strlen(payload))!=LV_RESULT_OK){
        lv_label_set_text(heading,"Blad generowania QR");
        ESP_LOGE("EMOAI","Setup QR generation failed");return;
    }
    lv_label_set_text(heading,url_page?"2. Zeskanuj: ustawienia":"1. Zeskanuj: Wi-Fi");
    lv_label_set_text(button_text,url_page?"Wroc do QR Wi-Fi":"Pokaz QR ustawien");
    ESP_LOGI("EMOAI","Setup QR ready: %s",url_page?"configuration URL":"Wi-Fi");
}
static void change(lv_event_t*){url_page=!url_page;update();}
lv_obj_t *create_setup_screen(const char *password){
    // Both SSID and password have a controlled alphabet, so Wi-Fi QR escaping
    // is unnecessary here. Never use arbitrary user SSIDs in this format.
    snprintf(wifi_payload,sizeof wifi_payload,"WIFI:T:WPA;S:ISKRA-SETUP;P:%s;;",password);
    url_page=false;
    auto panel=lv_obj_create(lv_screen_active());lv_obj_remove_style_all(panel);
    lv_obj_set_size(panel,480,480);lv_obj_center(panel);
    lv_obj_set_style_bg_color(panel,lv_color_hex(0x101820),0);
    lv_obj_set_style_bg_opa(panel,LV_OPA_COVER,0);lv_obj_remove_flag(panel,LV_OBJ_FLAG_SCROLLABLE);
    heading=lv_label_create(panel);lv_obj_set_style_text_color(heading,lv_color_white(),0);
    lv_obj_set_style_text_font(heading,&lv_font_montserrat_20,0);
    lv_obj_align(heading,LV_ALIGN_TOP_MID,0,26);
    qr=lv_qrcode_create(panel);lv_qrcode_set_size(qr,300);
    lv_qrcode_set_dark_color(qr,lv_color_black());lv_qrcode_set_light_color(qr,lv_color_white());
    lv_qrcode_set_quiet_zone(qr,true);lv_obj_align(qr,LV_ALIGN_CENTER,0,-16);
    auto button=lv_button_create(panel);lv_obj_set_size(button,260,44);lv_obj_set_pos(button,110,390);
    lv_obj_set_style_bg_color(button,lv_color_hex(0x54eaff),0);
    button_text=lv_label_create(button);lv_obj_set_style_text_color(button_text,lv_color_black(),0);
    lv_obj_set_style_text_font(button_text,&lv_font_montserrat_20,0);lv_obj_center(button_text);
    lv_obj_add_event_cb(button,change,LV_EVENT_CLICKED,nullptr);
    auto help=lv_label_create(panel);lv_label_set_text(help,"KEY: podglad oczu");
    lv_obj_set_style_text_color(help,lv_color_hex(0xb9cbd0),0);lv_obj_align(help,LV_ALIGN_BOTTOM_MID,0,-24);
    update();return panel;
}
}
