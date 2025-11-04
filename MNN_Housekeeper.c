// Housekeeping for MNN 

#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/spi.h"

//=========================================================================================

#define LED_PIN 25 // just for board testing

// SPI0  (MNN + LO)
#define SPI0_SCK   2
#define SPI0_TX    3
#define MNN_CS     4
#define LO_CS      5

// SPI1  (3 VGAs + 8 LDOs)
#define SPI1_SCK   14
#define SPI1_TX    15
static const uint8_t vga_cs_pins[3] = {16, 17, 18};
static const uint8_t ldo_cs_pins[6] = {19, 20, 21, 22, 23, 24};

// helper that chooses either SPI1 or SPI0, corresponding slave device, and send it data
// reasserts CS to high after 
static void spi3_write(spi_inst_t *spi, uint cs, const uint8_t *data, size_t len) {
    gpio_put(cs, 0); //cs is active low
    sleep_us(1);
    spi_write_blocking(spi, data, len);
    sleep_us(1);
    gpio_put(cs, 1);
}

//=============================================================================

void init_spi_bus(spi_inst_t *spi, uint sck, uint tx) {
    spi_init(spi, 5000000); 
    gpio_set_function(sck, GPIO_FUNC_SPI);
    gpio_set_function(tx,  GPIO_FUNC_SPI);
}

void init_cs(uint pin) {
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_OUT);
    gpio_put(pin, 1);
}

void sysinit(void) {
    stdio_init_all();
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);
    gpio_put(LED_PIN, 1);  // remove these later, LED just making sure PICO is on

    init_spi_bus(spi0, SPI0_SCK, SPI0_TX); // init buses
    init_spi_bus(spi1, SPI1_SCK, SPI1_TX);

    init_cs(MNN_CS); //init pins
    init_cs(LO_CS);
    for (int i = 0; i < 3; i++)  init_cs(vga_cs_pins[i]);
    for (int i = 0; i < 6; i++)  init_cs(ldo_cs_pins[i]);
}

//=============================================================================
void mnn_send(const uint8_t *data, size_t len) {
    spi3_write(spi0, MNN_CS, data, len);
    printf("MNN write %zu bytes\n", len);
}

void lo_set_freq(uint8_t code) {
    spi3_write(spi0, LO_CS, &code, 1);
    printf("LO[%u] freq code = 0x%02X\n", code);
}

void vga_set_gain(uint8_t idx, uint8_t code) {
    if (idx >= 3) return;
    spi3_write(spi1, vga_cs_pins[idx], &code, 1);
    printf("VGA[%u] gain code = 0x%02X\n", idx, code);
}

void ldo_set_voltage(uint8_t idx, uint8_t code) {
    if (idx >= 6) return;
    spi3_write(spi1, ldo_cs_pins[idx], &code, 1);
    printf("LDO[%u] code = 0x%02X\n", idx, code);
}

//=============================================================================
void test_all(void) {
    uint8_t mnn_data[3] = {0xAA, 0x55, 0xA5};
    mnn_send(mnn_data, sizeof mnn_data);
    sleep_ms(50);

    lo_set_freq(0x3C);
    sleep_ms(50);

    for (int i = 0; i < 3; i++) {
        uint8_t code = 0x40;
        vga_set_gain(i, code);
        sleep_ms(50);
    }

    for (int i = 0; i < 6; i++) {
        uint8_t code = 0x10;
        ldo_set_voltage(i, code);
        sleep_ms(25);
    }
}

// demonstrating if updating is needed for a device
void update_lo(void) {
    static uint8_t code = 0x30;
    lo_set_freq(code);
    code++;
    if (code > 0x3F) code = 0x30;
    sleep_ms(500);
}

//=============================================================================
int main(void) {
    sysinit();
    sleep_ms(2000);
    test_all();
    
    while (true) {
        update_lo();
        sleep_ms(1);
    }
}