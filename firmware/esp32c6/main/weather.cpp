#include "weather.hpp"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "cJSON.h"
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <cmath>
namespace iskra {
bool Weather::start(const char *call,uint32_t session,unsigned requested_period){
    if(busy_.exchange(true))return false;
    done_=false;generation=session;period=requested_period;snprintf(call_id,sizeof call_id,"%s",call);
    if(xTaskCreate(worker,"iskra_weather",8192,this,4,nullptr)!=pdPASS){busy_=false;return false;}
    return true;
}
void Weather::worker(void *arg){
    auto self=static_cast<Weather*>(arg);self->fetch();
    // Main releases busy_ only after consuming the completed result.
    self->done_=true;vTaskDelete(nullptr);
}
void Weather::fetch(){
    strcpy(result,"{\"ok\":false,\"reason\":\"weather_unavailable\",\"city\":\"Warszawa, Polska\"}");
    // Fixed destination and user-approved default city. No credentials sent.
    static const char url[]="https://api.open-meteo.com/v1/forecast?latitude=52.2297&longitude=21.0122&current=temperature_2m,apparent_temperature,relative_humidity_2m,precipitation,weather_code,cloud_cover,wind_speed_10m,is_day&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max&forecast_days=2&timezone=Europe%2FWarsaw&timeformat=unixtime";
    auto body=static_cast<char*>(malloc(4097));if(!body)return;
    esp_http_client_config_t cfg{};cfg.url=url;cfg.crt_bundle_attach=esp_crt_bundle_attach;
    cfg.timeout_ms=8000;cfg.buffer_size=1024;cfg.buffer_size_tx=1024;
    cfg.disable_auto_redirect=true;
    auto client=esp_http_client_init(&cfg);
    size_t have=0;bool ok=client&&esp_http_client_open(client,0)==ESP_OK;
    if(ok){esp_http_client_fetch_headers(client);ok=esp_http_client_get_status_code(client)==200;}
    const TickType_t deadline=xTaskGetTickCount()+pdMS_TO_TICKS(12000);
    while(ok&&have<4096){
        int n=esp_http_client_read(client,body+have,4096-have);
        if(n<0){ok=false;break;}if(!n)break;have+=n;
        if(int32_t(xTaskGetTickCount()-deadline)>=0){ok=false;break;}
    }
    if(client){ok=ok&&esp_http_client_is_complete_data_received(client);esp_http_client_close(client);esp_http_client_cleanup(client);}
    body[have]=0;cJSON *root=ok?cJSON_Parse(body):nullptr;free(body);
    if(!root){ESP_LOGW("EMOAI","Weather fetch failed");return;}
    auto current=cJSON_GetObjectItemCaseSensitive(root,"current");
    auto timestamp=cJSON_GetObjectItemCaseSensitive(current,"time");
    const time_t now=time(nullptr);
    ok=cJSON_IsNumber(timestamp)&&timestamp->valuedouble<=now+900&&timestamp->valuedouble>=now-7200;
    auto output=cJSON_CreateObject();
    if(!output){cJSON_Delete(root);return;}
    cJSON_AddBoolToObject(output,"ok",true);cJSON_AddStringToObject(output,"city","Warszawa, Polska");
    cJSON_AddStringToObject(output,"display_period",period==2?"tomorrow":period==1?"today":"current");
    cJSON_AddStringToObject(output,"source","Open-Meteo (weather model data)");
    cJSON_AddStringToObject(output,"source_url","https://open-meteo.com/");
    cJSON_AddStringToObject(output,"units","temperature Celsius; wind km/h; precipitation mm; weather_code WMO; timestamps Unix seconds; local timezone Europe/Warsaw");
    cJSON_AddNumberToObject(output,"retrieved_at",double(now));
    auto values=cJSON_AddObjectToObject(output,"current");
    const char *fields[]={"time","temperature_2m","apparent_temperature","relative_humidity_2m","precipitation","weather_code","cloud_cover","wind_speed_10m","is_day"};
    for(auto field:fields){auto v=cJSON_GetObjectItemCaseSensitive(current,field);if(!cJSON_IsNumber(v)||!std::isfinite(v->valuedouble))ok=false;else cJSON_AddNumberToObject(values,field,v->valuedouble);}
    auto daily=cJSON_GetObjectItemCaseSensitive(root,"daily");auto days=cJSON_AddArrayToObject(output,"daily");
    const char *daily_fields[]={"time","weather_code","temperature_2m_max","temperature_2m_min","precipitation_probability_max"};
    for(int i=0;i<2;++i){auto day=cJSON_CreateObject();cJSON_AddItemToArray(days,day);
        for(auto field:daily_fields){auto v=cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(daily,field),i);if(!cJSON_IsNumber(v)||!std::isfinite(v->valuedouble))ok=false;else cJSON_AddNumberToObject(day,field,v->valuedouble);}
    }
    if(ok){char rendered[2300];if(cJSON_PrintPreallocated(output,rendered,sizeof rendered,false))strcpy(result,rendered);}
    cJSON_Delete(output);cJSON_Delete(root);
    ESP_LOGI("EMOAI","Weather result prepared; valid=%d",int(ok));
}
}
