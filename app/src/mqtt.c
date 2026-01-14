#include "mqtt_client.h"
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/net/mqtt.h>
#include <zephyr/net/net_ip.h>
#include <zephyr/net/socket.h>

LOG_MODULE_REGISTER(mqtt_driver, LOG_LEVEL_INF);

/* --- Definiciones de MQTT --- */
#define BROKER_IP_ADDR "192.168.7.226"
#define BROKER_PORT    1883
#define MQTT_CLIENTID  "esp32_client"
#define MQTT_USERNAME  "admin"
#define MQTT_PASSWORD  "InnCotapos745"
#define TOPIC          "esp32"

/* --- Globales --- */
static struct mqtt_client client;
static struct sockaddr_storage broker;
static uint8_t rx_buffer[256];
static uint8_t tx_buffer[256];
static bool mqtt_connected = false;

/* --- Funciones internas --- */
static void broker_init(void)
{
    struct sockaddr_in *broker4 = (struct sockaddr_in *)&broker;
    broker4->sin_family = AF_INET;
    broker4->sin_port = htons(BROKER_PORT);

    if (net_addr_pton(AF_INET, BROKER_IP_ADDR, &broker4->sin_addr) < 0) {
        LOG_ERR("Error al parsear IP del broker");
    } else {
        LOG_INF("Broker configurado: %s:%d", BROKER_IP_ADDR, BROKER_PORT);
    }
}

static void mqtt_event_handler(struct mqtt_client *const c, const struct mqtt_evt *evt)
{
    switch (evt->type) {
        case MQTT_EVT_CONNACK:
            if (evt->result == 0) {
                LOG_INF("MQTT conectado exitosamente!");
                mqtt_connected = true;
            } else {
                LOG_ERR("MQTT CONNACK error: %d", evt->result);
            }
            break;

        case MQTT_EVT_DISCONNECT:
            LOG_WRN("MQTT desconectado, razón: %d", evt->result);
            mqtt_connected = false;
            break;

        case MQTT_EVT_PUBACK:
            LOG_DBG("PUBACK recibido");
            break;

        default:
            LOG_DBG("Evento MQTT: %d", evt->type);
            break;
    }
}

/* --- Funciones públicas --- */
int app_mqtt_connect(void)
{
    if (mqtt_connected) {
        return 0;
    }

    memset(&client, 0, sizeof(client));
    broker_init();

    static struct mqtt_utf8 user = {.utf8 = (uint8_t *)MQTT_USERNAME, .size = sizeof(MQTT_USERNAME) - 1};

    static struct mqtt_utf8 pass = {.utf8 = (uint8_t *)MQTT_PASSWORD, .size = sizeof(MQTT_PASSWORD) - 1};

    client.broker = &broker;
    client.evt_cb = mqtt_event_handler;
    client.client_id.utf8 = (uint8_t *)MQTT_CLIENTID;
    client.client_id.size = strlen(MQTT_CLIENTID);
    client.user_name = &user;
    client.password = &pass;
    client.protocol_version = MQTT_VERSION_3_1_1;
    client.rx_buf = rx_buffer;
    client.rx_buf_size = sizeof(rx_buffer);
    client.tx_buf = tx_buffer;
    client.tx_buf_size = sizeof(tx_buffer);
    client.transport.type = MQTT_TRANSPORT_NON_SECURE;
    client.keepalive = 60;

    LOG_INF("Intentando conectar a MQTT...");

    int intentos = 0;
    int err = -1;

    while (intentos < 5) {
        err = mqtt_connect(&client);
        if (err) {
            LOG_ERR("mqtt_connect falló: %d", err);
            intentos++;
            k_sleep(K_SECONDS(3));
            continue;
        }

        LOG_INF("Esperando CONNACK...");
        for (int i = 0; i < 20; i++) {
            mqtt_input(&client);
            if (mqtt_connected) {
                return 0;
            }
            k_sleep(K_MSEC(100));
        }

        LOG_WRN("Timeout esperando CONNACK. Reintentando...");
        mqtt_abort(&client);
        intentos++;
    }

    LOG_ERR("No se pudo conectar a MQTT después de 5 intentos");
    return -1;
}

int app_mqtt_publish(const char *payload)
{
    if (!mqtt_connected) {
        LOG_ERR("No se puede publicar, MQTT desconectado.");
        return -1;
    }

    struct mqtt_publish_param param;
    param.message.topic.topic.utf8 = (uint8_t *)TOPIC;
    param.message.topic.topic.size = strlen(TOPIC);
    param.message.topic.qos = MQTT_QOS_0_AT_MOST_ONCE;
    param.message.payload.data = (uint8_t *)payload;
    param.message.payload.len = strlen(payload);
    param.message_id = 1U;
    param.dup_flag = 0U;
    param.retain_flag = 0U;

    int ret = mqtt_publish(&client, &param);
    if (ret) {
        LOG_ERR("mqtt_publish error: %d", ret);
    } else {
        LOG_INF("Mensaje publicado en topic '%s'", TOPIC);
        LOG_INF("Payload: %s", (const char *)payload);
    }

    mqtt_input(&client);
    k_sleep(K_MSEC(100));
    return ret;
}

void app_mqtt_disconnect(void)
{
    if (mqtt_connected) {
        mqtt_abort(&client);
        mqtt_connected = false;
        LOG_INF("MQTT Desconectado (abortado).");
    }
}
