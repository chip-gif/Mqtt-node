#include "mcp9808.h"
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(mcp9808, LOG_LEVEL_INF);

#define MCP9808_I2C_ADDR 0x18
#define MCP9808_REG_TEMP 0x05

// Obtenemos el dispositivo I2C desde el overlay
static const struct device *i2c_dev = DEVICE_DT_GET(DT_NODELABEL(i2c0));

int mcp9808_init(void)
{
    if (!device_is_ready(i2c_dev)) {
        LOG_ERR("Dispositivo I2C (i2c0) no está listo.");
        return -1;
    }
    LOG_INF("Sensor MCP9808 listo en i2c0.");
    return 0;
}

float mcp9808_get_temp(void)
{
    uint8_t reg = MCP9808_REG_TEMP;
    uint8_t buf[2];

    int ret = i2c_write_read(i2c_dev, MCP9808_I2C_ADDR, &reg, 1, buf, 2);

    if (ret != 0) {
        LOG_ERR("Fallo al leer I2C (ret: %d)", ret);
        return -999.0f; // Valor de error
    }

    uint16_t raw = ((uint16_t)buf[0] << 8) | buf[1];

    // Procesa la temperatura (lógica de tu sample)
    raw &= 0x1FFF; // Limpia los bits de flag

    float temp;
    if (raw & 0x1000) { // Temperatura negativa
        temp = (raw & 0x0FFF) - 4096;
    } else { // Temperatura positiva
        temp = raw;
    }

    temp *= 0.0625f;

    return temp;
}
