
#ifndef RTC_H
#define RTC_H

#include "stm32f4xx_hal.h"

struct RtcTime {
    int year;
    int month;
    int day;
    int hour;
    int min;
    int sec;
};

class Rtc {
private:
    I2C_HandleTypeDef *hi2c;

    uint8_t rx_buffer[7];

    bool i2c_reg_read(uint8_t addr, uint8_t reg, uint8_t *buf, uint16_t len);
    bool i2c_reg_write(uint8_t addr, uint8_t reg, uint8_t *buf, uint16_t len);
    bool i2c_wait();
    void i2c_reset();

public:
    volatile bool read_pending;
    volatile bool read_ready;

    Rtc(I2C_HandleTypeDef *hi2c_value);

    bool init(GPIO_TypeDef *port, uint32_t pin_scl, uint32_t pin_sda);
    bool request_time();
    bool get_time(RtcTime *t);
    bool set_time(const RtcTime *t);

    void on_read_complete();
    void on_read_error();
    void on_write_complete();
};

#endif
