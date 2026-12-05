#include "bluetooth_app.h"

#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "esp_err.h"
#include "nvs_flash.h"

#include "esp_bt.h"
#include "esp_bt_main.h"
#include "esp_bt_device.h"
#include "esp_gap_bt_api.h"
#include "esp_spp_api.h"

static const char *TAG = "BLUETOOTH";

/* Estado da conexao Bluetooth */
static bool bt_connected = false;
static bool bt_congested = false;
static uint32_t bt_handle = 0;

static portMUX_TYPE bt_mux = portMUX_INITIALIZER_UNLOCKED;


/* Callback dos eventos Bluetooth SPP */
static void bt_spp_callback(esp_spp_cb_event_t event,
                            esp_spp_cb_param_t *param)
{
    switch (event) {

    case ESP_SPP_INIT_EVT:

        ESP_LOGI(TAG, "Bluetooth SPP inicializado");

        ESP_ERROR_CHECK(
            esp_spp_start_srv(
                ESP_SPP_SEC_NONE,
                ESP_SPP_ROLE_SLAVE,
                0,
                "PCM Serial"
            )
        );

        break;

    case ESP_SPP_START_EVT:

        ESP_LOGI(TAG, "Servidor Bluetooth pronto");

        break;

    case ESP_SPP_SRV_OPEN_EVT:

        portENTER_CRITICAL(&bt_mux);

        bt_connected = true;
        bt_congested = false;
        bt_handle = param->srv_open.handle;

        portEXIT_CRITICAL(&bt_mux);

        ESP_LOGI(TAG, "Celular conectado!");

        break;

    case ESP_SPP_CLOSE_EVT:

        portENTER_CRITICAL(&bt_mux);

        bt_connected = false;
        bt_congested = false;
        bt_handle = 0;

        portEXIT_CRITICAL(&bt_mux);

        ESP_LOGW(TAG, "Celular desconectado");

        break;

    case ESP_SPP_CONG_EVT:

        portENTER_CRITICAL(&bt_mux);

        bt_congested = param->cong.cong;

        portEXIT_CRITICAL(&bt_mux);

        break;

    case ESP_SPP_WRITE_EVT:

        if (param->write.status != ESP_SPP_SUCCESS) {
            ESP_LOGE(TAG, "Falha na transmissao Bluetooth: %d",
                     param->write.status);
        }

        break;

    default:
        break;
    }
}


/*
 * Envia telemetria e estados dos botoes ao aplicativo.
 * Deve ser chamada periodicamente pela tarefa de outputs.
 */
void bluetooth_send_telemetry(int rpm, float tps, float ect,
                              bool ignition_on, bool clutch_pressed,
                              bool brake_pressed, bool cooling_active,
                              uint8_t drive_mode, bool launch_control,
                              bool can_ignition_cut, bool cruise_active,
                              uint8_t cruise_limit_kmh)
{
    bool connected;
    bool congested;
    uint32_t handle;

    portENTER_CRITICAL(&bt_mux);

    connected = bt_connected;
    congested = bt_congested;
    handle = bt_handle;

    portEXIT_CRITICAL(&bt_mux);

    if (!connected || congested) {
        return;
    }

    char message[160];

    int len = snprintf(
        message,
        sizeof(message),
        "RPM: %d | TPS: %.1f%% | ECT: %.1f C | IGN: %u | CLU: %u | BRK: %u | COOL: %u | MODE: %u | LC: %u | CAN_CUT: %u | CRUISE: %u | CRUISE_KMH: %u\r\n",
        rpm,
        (double)tps,
        (double)ect,
        ignition_on ? 1u : 0u,
        clutch_pressed ? 1u : 0u,
        brake_pressed ? 1u : 0u,
        cooling_active ? 1u : 0u,
        (unsigned)drive_mode,
        launch_control ? 1u : 0u,
        can_ignition_cut ? 1u : 0u,
        cruise_active ? 1u : 0u,
        (unsigned)cruise_limit_kmh
    );

    if (len <= 0 || len >= sizeof(message)) {
        ESP_LOGE(TAG, "Erro ao formatar telemetria");
        return;
    }

    esp_err_t err = esp_spp_write(
        handle,
        (int)len,
        (uint8_t *)message
    );

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Erro no envio SPP: %s",
                 esp_err_to_name(err));
    }
}


/* Inicializacao principal do Bluetooth */
void bluetooth_app_start(void)
{
    esp_err_t ret;

    /* Inicializa NVS */
    ret = nvs_flash_init();

    if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
        ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {

        ESP_ERROR_CHECK(nvs_flash_erase());

        ret = nvs_flash_init();
    }

    ESP_ERROR_CHECK(ret);

    /* Libera memoria BLE */
    ESP_ERROR_CHECK(
        esp_bt_controller_mem_release(ESP_BT_MODE_BLE)
    );

    /* Inicializa controlador Bluetooth */
    esp_bt_controller_config_t bt_cfg =
        BT_CONTROLLER_INIT_CONFIG_DEFAULT();

    ESP_ERROR_CHECK(
        esp_bt_controller_init(&bt_cfg)
    );

    ESP_LOGI(TAG, "Controlador Bluetooth inicializado");

    ESP_ERROR_CHECK(
        esp_bt_controller_enable(ESP_BT_MODE_CLASSIC_BT)
    );

    ESP_LOGI(TAG, "Controlador Bluetooth habilitado!");

    /* Inicializa Bluedroid */
    ESP_ERROR_CHECK(esp_bluedroid_init());
    ESP_ERROR_CHECK(esp_bluedroid_enable());

    ESP_LOGI(TAG, "Bluedroid habilitado");

    /* Nome do dispositivo */
    ESP_ERROR_CHECK(
        esp_bt_gap_set_device_name("PCM-ESP32")
    );

    /* Dispositivo detectavel e conectavel */
    ESP_ERROR_CHECK(
        esp_bt_gap_set_scan_mode(
            ESP_BT_CONNECTABLE,
            ESP_BT_GENERAL_DISCOVERABLE
        )
    );

    /* Registra callback SPP */
    ESP_ERROR_CHECK(
        esp_spp_register_callback(bt_spp_callback)
    );

    /* Configuracao SPP */
    esp_spp_cfg_t spp_cfg = {
        .mode = ESP_SPP_MODE_CB,
        .enable_l2cap_ertm = true,
        .tx_buffer_size = 0
    };

    /* Inicializa SPP */
    ESP_ERROR_CHECK(
        esp_spp_enhanced_init(&spp_cfg)
    );

    ESP_LOGI(TAG, "Bluetooth inicializado com sucesso");
}
