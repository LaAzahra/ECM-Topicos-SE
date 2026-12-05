#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "driver/twai.h"

#include "config.h"
#include "pcm_state.h"
#include "can_frames.h"

static const char *TAG = "CAN";

static void publish_can_ok(bool ok)
{
    pcm_state_t *s = pcm_state_lock();
    if (s) {
        s->can_bus_ok = ok;
        pcm_state_unlock();
    }
}

static void can_task(void *arg)
{
    (void)arg;

    TickType_t last_tx = xTaskGetTickCount();
    TickType_t last_rx = 0;
    uint8_t tx_counter = 0;
    bool received_once = false;

    for (;;) {
        /* RX: aceita 0x300. O painel deve transmitir periodicamente
         * para manter o heartbeat/rede_ok. */
        twai_message_t rx = {0};
        esp_err_t err = twai_receive(&rx, pdMS_TO_TICKS(10));

        if (err == ESP_OK && !rx.rtr && !rx.extd &&
            rx.identifier == CAN_ID_PANEL_CMD) {

            can_frame_simple_t f = {0};
            f.id = rx.identifier;
            f.dlc = rx.data_length_code;
            for (int i = 0; i < f.dlc && i < 8; ++i)
                f.data[i] = rx.data[i];

            bool corte = false;
            uint8_t limite = 0;

            if (can_parse_panel_cmd(&f, &corte, &limite)) {
                pcm_state_t *s = pcm_state_lock();
                if (s) {
                    s->can_corte_ignicao = corte;
                    s->can_cruise_limite_kmh = limite;
                    s->rede_ok = true;
                    pcm_state_unlock();
                }

                last_rx = xTaskGetTickCount();
                received_once = true;

                ESP_LOGI(TAG, "RX 0x300 corte=%d cruise=%u",
                         corte, limite);
            }
        }

        /* Timeout de comando do painel: evita deixar um comando velho
         * permanentemente aplicado. */
        if (received_once &&
            (xTaskGetTickCount() - last_rx) >
                pdMS_TO_TICKS(CAN_TIMEOUT_MS)) {

            pcm_state_t *s = pcm_state_lock();
            if (s) {
                s->can_corte_ignicao = false;
                s->can_cruise_limite_kmh = 0;
                s->rede_ok = false;
                pcm_state_unlock();
            }

            received_once = false;
            ESP_LOGW(TAG, "Timeout 0x300: comandos CAN limpos");
        }

        if ((xTaskGetTickCount() - last_tx) >=
            pdMS_TO_TICKS(CAN_PERIOD_MS)) {

            last_tx = xTaskGetTickCount();

            pcm_state_t snap = {0};
            pcm_state_t *s = pcm_state_lock();
            if (s) {
                snap = *s;
                pcm_state_unlock();
            }

            can_frame_simple_t f;
            can_build_status(
                &f,
                snap.rpm,
                snap.velocidade_kmh,
                snap.tps_pct,
                snap.temperatura_c,
                snap.injecao_ativa,
                snap.corte_giro,
                snap.superaquecendo,
                snap.launch_armado,
                snap.cruise_limitando,
                snap.mapa,
                tx_counter
            );

            twai_message_t tx = {0};
            tx.identifier = f.id;
            tx.data_length_code = f.dlc;
            for (int i = 0; i < f.dlc; ++i)
                tx.data[i] = f.data[i];

            esp_err_t tx_err = twai_transmit(&tx, pdMS_TO_TICKS(20));

            if (tx_err != ESP_OK) {
                ESP_LOGW(TAG, "TX 0x100 falhou: %s", esp_err_to_name(tx_err));
            } else if (snap.ignicao_ligada) {
                /* O contador avanca apenas quando a ignicao esta ligada
                 * e a mensagem 0x100 foi transmitida com sucesso. */
                tx_counter++;
            }
        }

        /* Recuperacao automatica de bus-off. */
        twai_status_info_t st = {0};
        if (twai_get_status_info(&st) == ESP_OK) {
            if (st.state == TWAI_STATE_BUS_OFF) {
                ESP_LOGW(TAG, "CAN BUS-OFF; iniciando recuperacao");
                twai_initiate_recovery();
            } else if (st.state == TWAI_STATE_STOPPED) {
                /* A recuperacao termina no estado STOPPED; reinicie o driver. */
                twai_start();
            }
        }
    }
}

void twai_app_start(void)
{
    twai_general_config_t g =
        TWAI_GENERAL_CONFIG_DEFAULT(PIN_CAN_TX, PIN_CAN_RX, TWAI_MODE_NORMAL);

    g.tx_queue_len = 8;
    g.rx_queue_len = 16;
    g.alerts_enabled = TWAI_ALERT_BUS_OFF | TWAI_ALERT_RX_QUEUE_FULL;

    twai_timing_config_t t = TWAI_TIMING_CONFIG_500KBITS();
    twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();

    esp_err_t err = twai_driver_install(&g, &t, &f);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Falha install TWAI: %s", esp_err_to_name(err));
        publish_can_ok(false);
        return;
    }

    err = twai_start();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Falha start TWAI: %s", esp_err_to_name(err));
        twai_driver_uninstall();
        publish_can_ok(false);
        return;
    }

    publish_can_ok(true);

    if (xTaskCreatePinnedToCore(can_task, "can", 6144,
                                NULL, 7, NULL, 1) != pdPASS) {
        ESP_LOGE(TAG, "Falha ao criar task CAN");
        twai_stop();
        twai_driver_uninstall();
        publish_can_ok(false);
        return;
    }

    ESP_LOGI(TAG, "CAN iniciado: 500 kbit/s, TX=0x100, RX=0x300");
}
