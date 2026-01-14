#include "wifi.h"
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/net/net_if.h>
#include <zephyr/net/net_ip.h>
#include <zephyr/net/net_mgmt.h>
#include <zephyr/net/wifi_mgmt.h>

LOG_MODULE_REGISTER(wifi_driver, LOG_LEVEL_INF);

/* --- Definiciones de WiFi --- */
#define WIFI_SSID "INNOVEX"
#define WIFI_PSK  "InnCotapos745"

/* --- Globales --- */
static struct wifi_connect_req_params wifi_config = {
    .ssid = WIFI_SSID,
    .ssid_length = sizeof(WIFI_SSID) - 1,
    .psk = WIFI_PSK,
    .psk_length = sizeof(WIFI_PSK) - 1,
    .security = WIFI_SECURITY_TYPE_PSK,
    .channel = WIFI_CHANNEL_ANY,
    .band = WIFI_FREQ_BAND_2_4_GHZ,
    .mfp = WIFI_MFP_OPTIONAL,
};

static struct net_mgmt_event_callback wifi_cb;
static struct net_mgmt_event_callback dhcp_cb;
static K_SEM_DEFINE(wifi_connected, 0, 1);

static void dhcp_event_handler(struct net_mgmt_event_callback *cb, uint64_t mgmt_event, struct net_if *iface)
{
    if (mgmt_event == NET_EVENT_IPV4_DHCP_BOUND) {
        LOG_INF("DHCP completado, IP asignada.");
        k_sem_give(&wifi_connected);
    }
}

static void wifi_event_handler(struct net_mgmt_event_callback *cb, uint64_t mgmt_event, struct net_if *iface)
{
    switch (mgmt_event) {
        case NET_EVENT_WIFI_CONNECT_RESULT:
            LOG_INF("Wi-Fi conectado exitosamente");
            k_sem_give(&wifi_connected); // ← AÑADE ESTA LÍNEA
            break;
        case NET_EVENT_WIFI_DISCONNECT_RESULT:
            LOG_WRN("Wi-Fi desconectado");
            break;
        default:
            break;
    }
}

int wifi_connect(void)
{
    struct net_if *iface = net_if_get_default();
    if (!iface) {
        LOG_ERR("No se encontró interfaz de red");
        return -1;
    }

    net_mgmt_init_event_callback(
        &wifi_cb, wifi_event_handler, NET_EVENT_WIFI_CONNECT_RESULT | NET_EVENT_WIFI_DISCONNECT_RESULT);
    net_mgmt_add_event_callback(&wifi_cb);

    net_mgmt_init_event_callback(&dhcp_cb, dhcp_event_handler, NET_EVENT_IPV4_DHCP_BOUND);
    net_mgmt_add_event_callback(&dhcp_cb);

    LOG_INF("Conectando a WiFi SSID: %s", WIFI_SSID);

    int ret = net_mgmt(NET_REQUEST_WIFI_CONNECT, iface, &wifi_config, sizeof(wifi_config));
    if (ret) {
        LOG_ERR("Fallo al iniciar conexión WiFi: %d", ret);
        return -1;
    }

    if (k_sem_take(&wifi_connected, K_SECONDS(30)) != 0) {
        LOG_ERR("Timeout esperando conexión WiFi y DHCP");
        return -1;
    }

    LOG_INF("=== Conexión WiFi establecida ===");
    return 0;
}
