#include "dl/rtc.h"

#define RTC_ADDR    0x68
#define I2C_TIMEOUT 1000

enum I2C_State { I2C_IDLE, I2C_BUSY, I2C_DONE, I2C_ERROR };

static volatile I2C_State i2c_state = I2C_IDLE;

static uint8_t bcd2bin(uint8_t value) {
    return ((value >> 4) * 10) + (value & 0x0F);
}

static uint8_t bin2bcd(int value) {
    return ((value / 10) << 4) | (value % 10);
}

Rtc::Rtc(I2C_HandleTypeDef *hi2c_value) : hi2c(hi2c_value), read_pending(false), read_ready(false) {}

bool Rtc::init(GPIO_TypeDef *port, uint32_t pin_scl, uint32_t pin_sda) {
    GPIO_InitTypeDef gpio = {};

    gpio.Pin       = pin_scl | pin_sda;
    gpio.Mode      = GPIO_MODE_AF_OD;
    gpio.Pull      = GPIO_PULLUP;
    gpio.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = GPIO_AF4_I2C1;

    HAL_GPIO_Init(port, &gpio);

    hi2c->Instance             = I2C1;
    hi2c->Init.ClockSpeed      = 400000;
    hi2c->Init.DutyCycle       = I2C_DUTYCYCLE_2;
    hi2c->Init.OwnAddress1     = 0;
    hi2c->Init.AddressingMode  = I2C_ADDRESSINGMODE_7BIT;
    hi2c->Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c->Init.OwnAddress2     = 0;
    hi2c->Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c->Init.NoStretchMode   = I2C_NOSTRETCH_DISABLE;

    if (HAL_I2C_Init(hi2c) != HAL_OK) {
        return false;
    }

    HAL_NVIC_SetPriority(I2C1_EV_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(I2C1_EV_IRQn);

    HAL_NVIC_SetPriority(I2C1_ER_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(I2C1_ER_IRQn);

    return true;
}

bool Rtc::i2c_wait() {
    uint32_t start_time = HAL_GetTick();

    while (i2c_state == I2C_BUSY) {
        if (HAL_GetTick() - start_time >= I2C_TIMEOUT) {
            i2c_reset();
            return false;
        }
    }

    bool result = (i2c_state == I2C_DONE);

    i2c_state = I2C_IDLE;

    return result;
}

bool Rtc::i2c_reg_read(uint8_t addr, uint8_t reg, uint8_t *buf, uint16_t len) {
    i2c_state = I2C_BUSY;

    if (HAL_I2C_Mem_Read_IT(hi2c, (uint16_t)(addr << 1), reg, I2C_MEMADD_SIZE_8BIT, buf, len) != HAL_OK) {
        i2c_state = I2C_IDLE;
        return false;
    }

    return true;
}

bool Rtc::i2c_reg_write(uint8_t addr, uint8_t reg, uint8_t *buf, uint16_t len) {
    i2c_state = I2C_BUSY;

    if (HAL_I2C_Mem_Write_IT(hi2c, (uint16_t)(addr << 1), reg, I2C_MEMADD_SIZE_8BIT, buf, len) != HAL_OK) {
        i2c_reset();
        return false;
    }

    return i2c_wait();
}

bool Rtc::request_time() {
    if (read_pending) {
        return false;
    }

    read_pending = true;

    if (!i2c_reg_read(RTC_ADDR, 0x00, rx_buffer, sizeof(rx_buffer))) {
        read_pending = false;
        return false;
    }

    return true;
}

bool Rtc::get_time(RtcTime *t) {
    if (!read_ready) {
        return false;
    }

    t->sec   = bcd2bin(rx_buffer[0] & 0x7F);
    t->min   = bcd2bin(rx_buffer[1] & 0x7F);
    t->hour  = bcd2bin(rx_buffer[2] & 0x3F);
    t->day   = bcd2bin(rx_buffer[4] & 0x3F);
    t->month = bcd2bin(rx_buffer[5] & 0x1F);
    t->year  = 2000 + bcd2bin(rx_buffer[6]);

    return true;
}

bool Rtc::set_time(const RtcTime *t) {
    if (read_pending || t->year < 2000 || t->year > 2099 || t->month < 1 || t->month > 12 || t->day < 1 ||
        t->day > 31 || t->hour < 0 || t->hour > 23 || t->min < 0 || t->min > 59 || t->sec < 0 || t->sec > 59) {
        return false;
    }

    uint8_t r[7];

    r[0] = bin2bcd(t->sec);
    r[1] = bin2bcd(t->min);
    r[2] = bin2bcd(t->hour);
    r[3] = 1;
    r[4] = bin2bcd(t->day);
    r[5] = bin2bcd(t->month);
    r[6] = bin2bcd(t->year - 2000);

    if (!i2c_reg_write(RTC_ADDR, 0x00, r, sizeof(r))) {
        return false;
    }

    uint8_t status = 0x00;

    return i2c_reg_write(RTC_ADDR, 0x0F, &status, 1);
}

void Rtc::on_read_complete() {
    read_pending = false;
    read_ready   = true;

    i2c_state = I2C_IDLE;
}

void Rtc::on_write_complete() {
    i2c_state = I2C_DONE;
}

void Rtc::on_read_error() {
    read_pending = false;
    i2c_state    = I2C_ERROR;

    i2c_reset();
}

void Rtc::i2c_reset() {
    HAL_I2C_DeInit(hi2c);
    HAL_I2C_Init(hi2c);

    i2c_state = I2C_IDLE;
}