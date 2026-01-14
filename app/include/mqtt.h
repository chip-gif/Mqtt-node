#ifndef MQTT_CLIENT_H_
#define MQTT_CLIENT_H_

#include <stdbool.h>

/**
 * @brief Inicializa el cliente MQTT y se conecta al broker.
 * @return 0 en éxito, < 0 en caso de error.
 */
int app_mqtt_connect(void);

/**
 * @brief Publica un mensaje en el tópico MQTT predefinido.
 * @param payload El mensaje (cadena de caracteres) a publicar.
 * @return 0 en éxito, < 0 en caso de error.
 */
int app_mqtt_publish(const char *payload);

/**
 * @brief Desconecta el cliente del broker MQTT.
 */
void app_mqtt_disconnect(void);

#endif /* MQTT_CLIENT_H_ */
