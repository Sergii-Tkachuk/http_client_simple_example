#include <stdio.h>
#include "esp_http_client.h"
#include "nvs_flash.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "esp_log.h"
#include "rom/ets_sys.h"

#define BUF_SIZE 128
#define SSID_LEN 32
#define PASSWORD_LEN 64
#define WIFI_ROUTE_SSID "ROUTE_SSID" // please enter ssid
#define WIFI_ROUTE_PASSWORD "ROUTE_PASSWORD" // please enter password
#define URL "http://" // please enter url
static const char *TAG = "wifi";
static int s_retry_num = 0;
static int bitStart = 0;


static void event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) 
    {
        esp_wifi_connect();
    } 
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) 
    {
        if (s_retry_num < 5) 
        {
            esp_wifi_connect();
            s_retry_num++;
            ESP_LOGI(TAG, "retry to connect to the AP");
        }
        ESP_LOGI(TAG, "connect to the AP fail");
    } 
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_CONNECTED)
    {
        ESP_LOGI(TAG, "connect to the AP");
    }
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) 
    {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *) event_data;
        ESP_LOGI(TAG, "got ip:" IPSTR, IP2STR(&event->ip_info.ip));
        s_retry_num = 0;
        bitStart = 1;
    }
}


static void wifi_init_sta(esp_netif_t *wifi_netif, char *ssid, char *password)
{
    wifi_config_t wifi_config = {};
    strncpy((char *)wifi_config.sta.ssid, ssid, sizeof(wifi_config.sta.ssid));
    strncpy((char *)wifi_config.sta.password, password, sizeof(wifi_config.sta.password));
    ESP_ERROR_CHECK(esp_wifi_set_config(ESP_IF_WIFI_STA, &wifi_config));

    ESP_LOGI(TAG, "wifi_init_sta finished.");
    ESP_LOGI(TAG, "connect to ap SSID:%s password:%s", ssid, password);
}

void app_main(void)
{
    printf("Start\n");
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
      ESP_ERROR_CHECK(nvs_flash_erase());
      ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    esp_netif_t *wifi_sta_netif = esp_netif_create_default_wifi_sta();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    // Create default event loop needed by the  main app
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    char sta_ssid[SSID_LEN] = WIFI_ROUTE_SSID;
    char sta_passwd[PASSWORD_LEN] = WIFI_ROUTE_PASSWORD;
    wifi_init_sta(wifi_sta_netif, sta_ssid, sta_passwd);
    ESP_ERROR_CHECK(esp_wifi_start());
    while (bitStart == 0)
    {
        vTaskDelay(100);
    }
    

    esp_http_client_config_t http_conf = {
        .url = URL
    };
    esp_http_client_handle_t http_client = esp_http_client_init(&http_conf);
    esp_http_client_open(http_client, BUF_SIZE);
    esp_http_client_fetch_headers(http_client);
    printf("Start read data\n");
    char buffer[BUF_SIZE] = {};
    esp_http_client_read(http_client, buffer, BUF_SIZE);
    printf("%s\n", buffer);
    esp_http_client_close(http_client);
    esp_http_client_cleanup(http_client);
    printf("Finish\n");
}