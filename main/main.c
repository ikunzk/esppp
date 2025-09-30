/*
 * @Author: yhy
 * @Date: 2025-09-29 17:58:16
 * @LastEditTime: 2025-10-01 03:00:40
 * @LastEditors: your name
 * @Description: 
 * @FilePath: \sntp\main\main.c
 * 可以输入预定的版权声明、个性签名、空行等
 */
#include <stdio.h>
#include <time.h>
#include "esp32_s3_szp.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include "esp_err.h"
#include "esp_sntp.h"
#include "esp_netif_sntp.h"
#include "esp_sleep.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "main";

#define EXAMPLE_ESP_MAXIMUM_RETRY 5 //最大重试次数
static int s_retry_num;//重试次数

/**
 * @description: wifi回调事件处理函数
 * @param {void*} arg
 * @param {esp_event_base_t} event_base,事件类型
 * @param {int32_t} event_id,事件ID
 * @param {void*} event_data,事件数据
 * @return {*}
 * @note:处理了连接失败和连接成功事件，连接失败会进行重连，重连次数达到最大值则停止重连，成功会打印IP地址
 * @author: yhy
 */
static void event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED)//wifi连接失败了
    {
        if (s_retry_num < EXAMPLE_ESP_MAXIMUM_RETRY)//尝试重新连接
        {
            esp_wifi_connect();
            s_retry_num++;
            ESP_LOGI(TAG, "retry to connect to the AP");
        } 
        else//达到最大重试次数  
        {
            ESP_LOGI(TAG, "reach max retry limit, stop connecting");
        }
        ESP_LOGI(TAG,"connect to the AP fail");
    } 
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP)//如果获取IP地址成功
    {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "got ip:" IPSTR, IP2STR(&event->ip_info.ip));
        ESP_LOGI(TAG, "connect to the AP success");
        s_retry_num = 0;
    }
}

/**
 * @description: wifi连接函数
 * @return {*}
 * @note: 开启wifi连接
 * @author: yhy
 */
void wifi_connect(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_t *sta_netif = esp_netif_create_default_wifi_sta();

    //注册wifi事件处理函数
    esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, &event_handler, NULL);
    esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &event_handler, NULL);

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    wifi_config_t wifi_config = {
        .sta = {
            .ssid = "esppp",
            .password = "88888888",
            },
    };

    ESP_ERROR_CHECK(esp_wifi_start());

    esp_wifi_connect();
    ESP_LOGI("WIFI", "Connecting to successful");
}

/**
 * @description: sntp网络授时回调函数
 * @param {timeval} *tv
 * @return {*}
 * @note: 每次获取时间成功都会调用这个函数
 * @author: yhy
 */
void time_sync_notification_cb(struct timeval *tv)
{
    ESP_LOGI(TAG, "Notification of a time synchronization event");
    
    // Print the current time
    time_t now = tv->tv_sec;
    struct tm timeinfo;
    char strftime_buf[64];
    
    localtime_r(&now, &timeinfo);
    strftime(strftime_buf, sizeof(strftime_buf), "%c", &timeinfo);
    ESP_LOGI(TAG, "Current time: %s", strftime_buf);
}

/**
 * @description: 获取时间函数
 * @return {*}
 * @note: 获取时间并设置本地时间
 * @author: yhy
 */
void obtain_time(void)
{
    setenv("TZ", "CST-8", 1);
    tzset();

    esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
    config.sync_cb = time_sync_notification_cb;
    esp_netif_sntp_init(&config);
    
    // Set sync interval to 20 seconds (minimum is 15 seconds according to documentation)
    sntp_set_sync_interval(20000);  // 20 seconds in milliseconds
    sntp_restart();  // Restart SNTP to apply the new sync interval
    
    ESP_LOGE(TAG, "Waiting for initial time synchronization...");
    esp_netif_sntp_sync_wait(portMAX_DELAY);

    ESP_LOGE(TAG, "Initial synchronization complete. SNTP will continue polling every 20s.");
}

/**
 * @description: 主函数
 * @return {*}
 * @note: 初始化，连接wifi，获取时间
 * @author: yhy
 */
void app_main(void)
{
    wifi_connect(); // 连接WiFi
    obtain_time(); // 获取时间 更新本地时间
}

/*
 *                        _oo0oo_
 *                       o8888888o
 *                       88" . "88
 *                       (| -_- |)
 *                       0\  =  /0
 *                     ___/`---'\___
 *                   .' \\|     |// '.
 *                  / \\|||  :  |||// \
 *                 / _||||| -:- |||||- \
 *                |   | \\\  - /// |   |
 *                | \_|  ''\---/''  |_/ |
 *                \  .-\__  '-'  ___/-. /
 *              ___'. .'  /--.--\  `. .'___
 *           ."" '<  `.___\_<|>_/___.' >' "".
 *          | | :  `- \`.;`\ _ /`;.`/ - ` : | |
 *          \  \ `_.   \_ __\ /__ _/   .-` /  /
 *      =====`-.____`.___ \_____/___.-`___.-'=====
 *                        `=---='
 * 
 * 
 *      ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
 * 
 *            佛祖保佑     永不宕机     永无BUG
 * 
 */
