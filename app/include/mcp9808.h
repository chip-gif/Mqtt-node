#ifndef MCP9808_H_
#define MCP9808_H_

/**
 * @brief Inicializa el driver I2C y comprueba la presencia del sensor MCP9808.
 * * Debe llamarse una sola vez al inicio de la aplicación.
 * * @return 0 en éxito, un valor negativo (< 0) en caso de error de inicialización
 * o si el dispositivo no es encontrado.
 */
int mcp9808_init(void);

/**
 * @brief Lee la temperatura actual del sensor MCP9808.
 * * Si el sensor no está inicializado o hay un error de comunicación I2C,
 * retornará un valor de error.
 * * @return La temperatura medida en grados Celsius (°C).
 * Retorna -999.0f si ocurre un error durante la lectura.
 */
float mcp9808_get_temp(void);

#endif /* MCP9808_H_ */
