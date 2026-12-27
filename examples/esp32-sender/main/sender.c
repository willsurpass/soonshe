#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "cJSON.h"
#include "driver/gpio.h"
#include "esp_crt_bundle.h"
#include "esp_event.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_random.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "nvs_flash.h"

#if __has_include("device_config.h")
#include "device_config.h"
#else
#include "device_config.h.example"
#endif
#ifndef SOONSHE_API_KEY
#define SOONSHE_API_KEY SOONSHE_DEVICE_KEY
#endif
#ifndef SOONSHE_RECIPIENT_ACCOUNT_ID
#define SOONSHE_RECIPIENT_ACCOUNT_ID ""
#endif

static const char *TAG = "soonshe";
static const EventBits_t wifi_ready = BIT0;
static EventGroupHandle_t network;

static void on_network_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        xEventGroupClearBits(network, wifi_ready);
        esp_wifi_connect();
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        xEventGroupSetBits(network, wifi_ready);
    }
}

static void start_wifi(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());
    network = xEventGroupCreate();
    ESP_ERROR_CHECK(network ? ESP_OK : ESP_ERR_NO_MEM);

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    ESP_ERROR_CHECK(esp_netif_create_default_wifi_sta() ? ESP_OK : ESP_ERR_NO_MEM);
    wifi_init_config_t defaults = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&defaults));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_network_event, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_network_event, NULL));

    wifi_config_t station = {
        .sta = {
            .ssid = SOONSHE_WIFI_SSID,
            .password = SOONSHE_WIFI_PASSWORD,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &station));
    ESP_ERROR_CHECK(esp_wifi_start());
}

static char *message_body(void)
{
    uint32_t random[4];
    char client_id[33];
    esp_fill_random(random, sizeof(random));
    snprintf(client_id, sizeof(client_id), "%08" PRIx32 "%08" PRIx32 "%08" PRIx32 "%08" PRIx32,
             random[0], random[1], random[2], random[3]);

    cJSON *payload = cJSON_CreateObject();
    if (!payload) {
        return NULL;
    }
    char *body = NULL;
    if (cJSON_AddStringToObject(payload, "body", SOONSHE_BUTTON_TEXT) &&
        cJSON_AddStringToObject(payload, "client_id", client_id) &&
        (sizeof(SOONSHE_RECIPIENT_ACCOUNT_ID) == 1 ||
         cJSON_AddStringToObject(payload, "recipient_account_id", SOONSHE_RECIPIENT_ACCOUNT_ID))) {
        body = cJSON_PrintUnformatted(payload);
    }
    cJSON_Delete(payload);
    return body;
}

static esp_err_t post_message(const char *body, int *status)
{
    esp_http_client_config_t config = {
        .url = SOONSHE_API_BASE "/device/messages",
        .method = HTTP_METHOD_POST,
        .timeout_ms = 8000,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .disable_auto_redirect = true,
    };
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (!client) {
        return ESP_ERR_NO_MEM;
    }
    esp_err_t result = esp_http_client_set_header(client, "Authorization", "Bearer " SOONSHE_API_KEY);
    if (result == ESP_OK) {
        result = esp_http_client_set_header(client, "Content-Type", "application/json");
    }
    if (result == ESP_OK) {
        result = esp_http_client_set_post_field(client, body, strlen(body));
    }
    if (result == ESP_OK) {
        result = esp_http_client_perform(client);
    }
    *status = esp_http_client_get_status_code(client);
    esp_http_client_cleanup(client);
    return result;
}

static void send_message(void)
{
    if (!(xEventGroupGetBits(network) & wifi_ready)) {
        ESP_LOGW(TAG, "Wi-Fi disconnected");
        return;
    }

    // An accurate clock is needed to validate the HTTPS certificate.
    if (time(NULL) < 1700000000 && esp_netif_sntp_sync_wait(pdMS_TO_TICKS(8000)) != ESP_OK) {
        ESP_LOGW(TAG, "Waiting for clock synchronization");
        return;
    }

    char *body = message_body();
    if (!body) {
        ESP_LOGE(TAG, "Could not construct message");
        return;
    }
    int status = 0;
    esp_err_t result = post_message(body, &status);
    if (result != ESP_OK && (xEventGroupGetBits(network) & wifi_ready)) {
        vTaskDelay(pdMS_TO_TICKS(400));
        // A retry carries the same client_id even if the server already accepted the first attempt.
        result = post_message(body, &status);
    }
    cJSON_free(body);

    if (result != ESP_OK) {
        ESP_LOGW(TAG, "HTTPS request failed: %s", esp_err_to_name(result));
    } else if (status == 201) {
        ESP_LOGI(TAG, "Message accepted");
    } else {
        ESP_LOGW(TAG, "Message rejected: HTTP %d", status);
    }
}

void app_main(void)
{
    if (sizeof(SOONSHE_WIFI_SSID) < 2 || sizeof(SOONSHE_API_KEY) < 16 ||
        strncmp(SOONSHE_API_BASE, "https://", sizeof("https://") - 1) != 0) {
        ESP_LOGE(TAG, "Configure Wi-Fi, the HTTPS API base and the API key in main/device_config.h");
        return;
    }

    gpio_num_t pin = (gpio_num_t)SOONSHE_BUTTON_GPIO;
    ESP_ERROR_CHECK(GPIO_IS_VALID_OUTPUT_GPIO(pin) ? ESP_OK : ESP_ERR_INVALID_ARG);
    gpio_config_t button = {
        .pin_bit_mask = UINT64_C(1) << pin,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&button));

    start_wifi();
    xEventGroupWaitBits(network, wifi_ready, pdFALSE, pdTRUE, portMAX_DELAY);
    esp_sntp_config_t clock = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
    ESP_ERROR_CHECK(esp_netif_sntp_init(&clock));
    ESP_LOGI(TAG, "Ready. Press the button to send a message.");

    int stable = 1, previous = 1;
    unsigned int samples = 0;
    while (true) {
        int level = gpio_get_level(pin);
        if (level != previous) {
            previous = level;
            samples = 0;
        } else if (samples < 3 && ++samples == 3 && level != stable) {
            stable = level;
            if (!stable) {
                send_message();
            }
        }
        vTaskDelay(pdMS_TO_TICKS(15));
    }
}
