#ifndef WIFI_H_
#define WIFI_H_

/**
 * @brief Se conecta a la red WiFi configurada.
 * Esta función es BLOQUEANTE. Esperará hasta 30 segundos
 * por la conexión y la asignación de IP (DHCP).
 *
 * @return 0 en éxito, < 0 en error.
 */
int wifi_connect(void);

#endif /* WIFI_H_ */
