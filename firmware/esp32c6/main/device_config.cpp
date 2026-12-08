#include "device_config.hpp"
#include "runtime_policy.hpp"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_http_server.h"
#include "esp_sntp.h"
#include "esp_random.h"
#include "esp_check.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "cJSON.h"
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <ctime>

namespace iskra {
static constexpr char page[]=R"HTML(<!doctype html><html lang="pl"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>ISKRA — konfiguracja</title><style>body{background:#101820;color:#eef;font:18px system-ui;max-width:520px;margin:32px auto;padding:20px}input,button{box-sizing:border-box;width:100%;padding:12px;margin:8px 0 20px;font:inherit;border-radius:8px}button{background:#54eaff;border:0}label{display:block}input[type=checkbox]{width:auto}small{color:#abc}</style><h1>ISKRA</h1><p>Połącz urządzenie z Wi-Fi 2,4 GHz. Klucz API wpisz tylko wtedy, gdy chcesz go zmienić; przy pierwszej konfiguracji jest wymagany.</p><form id=f><label>Nazwa sieci<input name=ssid required maxlength=32 autocomplete=off></label><label>Hasło Wi-Fi<input name=password type=password maxlength=63 autocomplete=new-password></label><label>Klucz API OpenAI<input name=api_key type=password minlength=20 maxlength=255 autocomplete=new-password placeholder="Puste pole zachowa zapisany klucz"></label><label>Model Realtime<input name=model value=gpt-realtime required maxlength=47></label><label><input name=proactive type=checkbox checked> Samodzielne zaczepki (poza 22:00–08:00)</label><small>W czuwaniu dźwięk jest analizowany lokalnie. Klucz pozostaje w pamięci urządzenia; ta wersja testowa nie szyfruje pamięci Flash.</small><button>Zapisz i uruchom</button></form><p id=s></p><script>f.onsubmit=async e=>{e.preventDefault();s.textContent='Zapisywanie…';try{let c=await(await fetch('/token')).json();let d=Object.fromEntries(new FormData(f));d.proactive=f.proactive.checked;let r=await fetch('/save',{method:'POST',headers:{'Content-Type':'application/json','X-Iskra-Token':c.token},body:JSON.stringify(d)});s.textContent=await r.text();if(r.ok)f.reset()}catch(e){s.textContent='Brak połączenia. Pozostań w sieci ISKRA-SETUP.'}};</script></html>)HTML";
static void no_cache(httpd_req_t *r) {
    httpd_resp_set_hdr(r,"Cache-Control","no-store");
    httpd_resp_set_hdr(r,"X-Content-Type-Options","nosniff");
    httpd_resp_set_hdr(r,"X-Frame-Options","DENY");
}
static esp_err_t root(httpd_req_t *r) { no_cache(r); httpd_resp_set_type(r,"text/html; charset=utf-8"); return httpd_resp_send(r,page,HTTPD_RESP_USE_STRLEN); }
static esp_err_t token(httpd_req_t *r) {
    no_cache(r); char body[64]; auto self=static_cast<DeviceConfig*>(r->user_ctx);
    snprintf(body,sizeof body,"{\"token\":\"%s\"}",self->csrf);
    httpd_resp_set_type(r,"application/json");return httpd_resp_send(r,body,HTTPD_RESP_USE_STRLEN);
}
static bool copy_field(cJSON *json,const char *name,char *out,size_t cap,bool allow_empty=false) {
    auto v=cJSON_GetObjectItemCaseSensitive(json,name);
    if(!cJSON_IsString(v) || (!allow_empty && !*v->valuestring) || strlen(v->valuestring)>=cap) return false;
    strcpy(out,v->valuestring);return true;
}
static esp_err_t save(httpd_req_t *r) {
    auto self=static_cast<DeviceConfig*>(r->user_ctx); no_cache(r);
    char proof[40]{};
    if(httpd_req_get_hdr_value_str(r,"X-Iskra-Token",proof,sizeof proof)!=ESP_OK || strcmp(proof,self->csrf))
        return httpd_resp_send_err(r,HTTPD_403_FORBIDDEN,"Brak tokenu konfiguracji.");
    if(r->content_len<=0 || r->content_len>1024) return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"Nieprawidlowy rozmiar.");
    char body[1025]{}; size_t have=0;
    while(have<r->content_len) {
        int n=httpd_req_recv(r,body+have,r->content_len-have);
        if(n<=0) return ESP_FAIL;
        have+=n;
    }
    cJSON *j=cJSON_ParseWithLength(body,have);
    Settings next=self->settings;
    auto key=j?cJSON_GetObjectItemCaseSensitive(j,"api_key"):nullptr;
    bool key_ok=!key || (cJSON_IsString(key) && key->valuestring && strlen(key->valuestring)<sizeof next.api_key);
    if(key_ok && cJSON_IsString(key) && *key->valuestring) strcpy(next.api_key,key->valuestring);
    bool valid=j && copy_field(j,"ssid",next.ssid,sizeof next.ssid)
        && copy_field(j,"password",next.password,sizeof next.password,true)
        && key_ok
        && copy_field(j,"model",next.model,sizeof next.model)
        && strlen(next.api_key)>=20 && valid_token(next.api_key)
        && (!*next.password || (strlen(next.password)>=8 && strlen(next.password)<=63));
    for(const char *p=next.model;*p;++p) if(!((*p>='a'&&*p<='z')||(*p>='0'&&*p<='9')||*p=='-'||*p=='.')) valid=false;
    next.proactive=j && cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(j,"proactive"));
    cJSON_Delete(j); memset(body,0,sizeof body);
    if(!valid) { memset(next.api_key,0,sizeof next.api_key); return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"Sprawdz nazwe sieci, haslo, klucz i model."); }
    nvs_handle_t nvs; esp_err_t err=nvs_open("iskra",NVS_READWRITE,&nvs);
    if(err==ESP_OK) {
        err=nvs_set_blob(nvs,"settings_v1",&next,sizeof next);
        if(err==ESP_OK) err=nvs_commit(nvs);
        nvs_close(nvs);
    }
    memset(next.api_key,0,sizeof next.api_key);memset(next.password,0,sizeof next.password);
    if(err!=ESP_OK) return httpd_resp_send_err(r,HTTPD_500_INTERNAL_SERVER_ERROR,"Blad zapisu ustawien.");
    httpd_resp_set_type(r,"text/plain; charset=utf-8");
    auto result=httpd_resp_sendstr(r,"Zapisano. ISKRA uruchomi się ponownie. Wróć do swojej sieci Wi-Fi.");
    self->restart_requested=true; return result;
}
static void on_network_event(void *arg,esp_event_base_t base,int32_t id,void *data) {
    auto self=static_cast<DeviceConfig*>(arg);
    if(base==IP_EVENT && id==IP_EVENT_STA_GOT_IP) {
        self->connected=true;
        self->network_event=DeviceConfig::NetworkEvent::Online;
        ESP_LOGI("config","Wi-Fi connected; DHCP complete");
    }
    else if(base==WIFI_EVENT && id==WIFI_EVENT_STA_DISCONNECTED) {
        self->connected=false;
        auto event=static_cast<wifi_event_sta_disconnected_t*>(data);
        ESP_LOGW("config","Wi-Fi disconnected: reason=%u; scheduling retry",unsigned(event->reason));
        self->network_event=DeviceConfig::NetworkEvent::Offline;
    } else if(base==WIFI_EVENT && id==WIFI_EVENT_STA_START) {
        self->network_event=DeviceConfig::NetworkEvent::Started;
    } else if(base==WIFI_EVENT && id==WIFI_EVENT_STA_CONNECTED) {
        self->network_event=DeviceConfig::NetworkEvent::Linked;
    } else if(base==IP_EVENT && id==IP_EVENT_STA_LOST_IP) {
        self->connected=false;
        self->network_event=DeviceConfig::NetworkEvent::LostIp;
    } else if(base==WIFI_EVENT && id==WIFI_EVENT_STA_STOP) {
        self->connected=false;
        self->network_event=DeviceConfig::NetworkEvent::Stopped;
    }
}
void DeviceConfig::tick_network(uint64_t now) {
    if(setup) return;
    switch(network_event.exchange(NetworkEvent::None)) {
        case NetworkEvent::Started: wifi_retry.start(now); break;
        case NetworkEvent::Online: wifi_retry.online(); break;
        case NetworkEvent::Offline: wifi_retry.failed(now); break;
        case NetworkEvent::Linked:
        case NetworkEvent::LostIp: wifi_retry.awaiting_ip(now); break;
        case NetworkEvent::Stopped: wifi_retry.phase=WifiRetry::Phase::Stopped; break;
        case NetworkEvent::None: break;
    }
    // A freshly published GOT_IP must never be torn down by an old deadline.
    if(connected) { wifi_retry.online(); return; }
    const auto action=wifi_retry.poll(now);
    if(action==WifiRetry::Action::Connect) {
        const auto err=esp_wifi_connect();
        ESP_LOGI("config","Wi-Fi retry: result=%s failures=%u",esp_err_to_name(err),wifi_retry.failures);
        if(err!=ESP_OK) wifi_retry.failed(now);
    } else if(action==WifiRetry::Action::Disconnect) {
        const auto err=esp_wifi_disconnect();
        ESP_LOGW("config","Wi-Fi connection/DHCP deadline; reset link result=%s",esp_err_to_name(err));
    }
}
esp_err_t DeviceConfig::start(bool force_setup) {
    // Never erase all NVS on errors: preserve the owner's stored data.
    ESP_RETURN_ON_ERROR(nvs_flash_init(),"config","NVS init failed");
    nvs_handle_t nvs; size_t size=sizeof settings;
    bool loaded=false;
    if(nvs_open("iskra",NVS_READONLY,&nvs)==ESP_OK) {
        loaded=nvs_get_blob(nvs,"settings_v1",&settings,&size)==ESP_OK && size==sizeof settings;
        nvs_close(nvs);
    }
    settings.ssid[32]=0; settings.password[64]=0; settings.api_key[255]=0; settings.model[47]=0;
    setup=force_setup || !loaded || !*settings.ssid || !valid_token(settings.api_key);
    ESP_RETURN_ON_ERROR(esp_netif_init(),"config","netif failed");
    ESP_RETURN_ON_ERROR(esp_event_loop_create_default(),"config","event loop failed");
    if(setup) esp_netif_create_default_wifi_ap(); else esp_netif_create_default_wifi_sta();
    wifi_init_config_t init=WIFI_INIT_CONFIG_DEFAULT();
    ESP_RETURN_ON_ERROR(esp_wifi_init(&init),"config","Wi-Fi init failed");
    ESP_RETURN_ON_ERROR(esp_wifi_set_storage(WIFI_STORAGE_RAM),"config","Wi-Fi storage failed");
    ESP_RETURN_ON_ERROR(esp_event_handler_register(WIFI_EVENT,ESP_EVENT_ANY_ID,on_network_event,this),"config","Wi-Fi events failed");
    ESP_RETURN_ON_ERROR(esp_event_handler_register(IP_EVENT,IP_EVENT_STA_GOT_IP,on_network_event,this),"config","IP events failed");
    ESP_RETURN_ON_ERROR(esp_event_handler_register(IP_EVENT,IP_EVENT_STA_LOST_IP,on_network_event,this),"config","IP lost events failed");
    wifi_config_t cfg{};
    if(setup) {
        snprintf(setup_password,sizeof setup_password,"%08lx%08lx",(unsigned long)esp_random(),(unsigned long)esp_random());
        snprintf(csrf,sizeof csrf,"%08lx%08lx%08lx%08lx",(unsigned long)esp_random(),(unsigned long)esp_random(),(unsigned long)esp_random(),(unsigned long)esp_random());
        strcpy(reinterpret_cast<char*>(cfg.ap.ssid),"ISKRA-SETUP"); cfg.ap.ssid_len=11;
        strcpy(reinterpret_cast<char*>(cfg.ap.password),setup_password);
        cfg.ap.authmode=WIFI_AUTH_WPA2_PSK; cfg.ap.max_connection=1; cfg.ap.channel=1;
        ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_AP),"config","AP mode failed");
        ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_AP,&cfg),"config","AP config failed");
    } else {
        memcpy(cfg.sta.ssid,settings.ssid,strlen(settings.ssid));
        memcpy(cfg.sta.password,settings.password,strlen(settings.password));
        cfg.sta.scan_method=WIFI_ALL_CHANNEL_SCAN;
        cfg.sta.sort_method=WIFI_CONNECT_AP_BY_SIGNAL;
        cfg.sta.pmf_cfg.capable=true;
        ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_STA),"config","STA mode failed");
        ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_STA,&cfg),"config","STA config failed");
    }
    ESP_RETURN_ON_ERROR(esp_wifi_start(),"config","Wi-Fi start failed");
    if(setup) {
        httpd_config_t h=HTTPD_DEFAULT_CONFIG(); h.stack_size=6144; h.max_open_sockets=2; h.lru_purge_enable=true;
        httpd_handle_t server=nullptr;
        ESP_RETURN_ON_ERROR(httpd_start(&server,&h),"config","HTTP start failed");
        httpd_uri_t u{}; u.uri="/";u.method=HTTP_GET;u.handler=root;u.user_ctx=this;httpd_register_uri_handler(server,&u);
        u.uri="/token";u.handler=token;httpd_register_uri_handler(server,&u);
        u.uri="/save";u.method=HTTP_POST;u.handler=save;httpd_register_uri_handler(server,&u);
    } else {
        setenv("TZ","CET-1CEST,M3.5.0,M10.5.0/3",1);tzset();
        esp_sntp_setoperatingmode(SNTP_OPMODE_POLL);
        esp_sntp_setservername(0,"pool.ntp.org");esp_sntp_init();
    }
    return ESP_OK;
}
bool DeviceConfig::time_ready() const { return wall_clock_ready(time(nullptr)); }
bool DeviceConfig::read_local_time(char (&date_time)[17]) const {
    const time_t now=time(nullptr);
    struct tm local{};
    return wall_clock_ready(now) && localtime_r(&now,&local)
        && strftime(date_time,sizeof date_time,"%Y-%m-%d %H:%M",&local)==sizeof date_time-1;
}
bool DeviceConfig::quiet_now() const {
    if(!time_ready()) return true;
    time_t now=time(nullptr); struct tm local{};localtime_r(&now,&local);
    return local.tm_hour>=22 || local.tm_hour<8;
}
int DeviceConfig::day_key() const {
    time_t now=time(nullptr); struct tm local{};localtime_r(&now,&local);
    return local.tm_year*366+local.tm_yday;
}
}
