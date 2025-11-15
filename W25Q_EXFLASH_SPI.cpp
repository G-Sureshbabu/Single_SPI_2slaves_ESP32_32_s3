#include "W25Q_EXFLASH_SPI.h"

static int _cs_pin = -1;
static SPIClass *_spi = NULL;
static bool initialized = false;

static void cs_low()  { digitalWrite(_cs_pin, LOW); }
static void cs_high() { digitalWrite(_cs_pin, HIGH); }

static void write_enable(void) {
    cs_low();
    _spi->transfer(CMD_WREN);
    cs_high();
}

static void wait_ready(void) {
    uint8_t s;
    do {
        cs_low();
        _spi->transfer(CMD_RDSR);
        s = _spi->transfer(0x00);
        cs_high();
    } while (s & 0x01); // BUSY bit
}

#if 0       //commented on 15-11-2025
bool w25q_init(int cs_pin, int sck, int miso, int mosi, SPIClass *spi_bus) {
    if (spi_bus == NULL) return false;

    _cs_pin = cs_pin;
    _spi = spi_bus;
    pinMode(_cs_pin, OUTPUT);
    digitalWrite(_cs_pin, HIGH);

    // Initialize SPI bus
    _spi->begin(sck, miso, mosi, cs_pin);

    initialized = true;
    return true;
}
#endif
bool w25q_init(int cs_pin, int sck, int miso, int mosi, SPIClass *spi_bus, bool call_begin) {       //edited on 15-11-2025
    if (spi_bus == NULL) return false;

    _cs_pin = cs_pin;
    _spi = spi_bus;
    pinMode(_cs_pin, OUTPUT);
    digitalWrite(_cs_pin, HIGH);

    // Only initialize SPI bus if requested (for standalone use)
    if (call_begin) {
        _spi->begin(sck, miso, mosi, cs_pin);                   //if call_begin is false  these instruction is not executed.
    }
    
    delay(100);  // Wait for flash to power up

    // Read chip ID to verify communication
    uint32_t jedec_id = w25q_read_jedec_id();
    Serial.printf("Flash JEDEC ID: 0x%06X\n", jedec_id);
    
    if (jedec_id == 0x000000 || jedec_id == 0xFFFFFF) {
        Serial.println("ERROR: Flash not detected!");
        return false;
    }
    initialized = true;
    return true;
}
// Add this function to read JEDEC ID
uint32_t w25q_read_jedec_id(void) {       //added on 15-11-25
    cs_low();
    _spi->transfer(0x9F);  // JEDEC ID command
    uint8_t m = _spi->transfer(0x00);
    uint8_t t = _spi->transfer(0x00);
    uint8_t c = _spi->transfer(0x00);
    cs_high();
    
    return ((uint32_t)m << 16) | ((uint32_t)t << 8) | c;
}
void w25q_erase_sector(uint32_t addr) {
    if (!initialized) return;
    write_enable();
    cs_low();
    _spi->transfer(CMD_SE);
    _spi->transfer((addr >> 16) & 0xFF);
    _spi->transfer((addr >> 8) & 0xFF);
    _spi->transfer(addr & 0xFF);
    cs_high();
    wait_ready();
}

void w25q_write_bytes(uint32_t addr, const uint8_t *buf, size_t len) {
    if (!initialized) return;

    while (len > 0) {
        uint32_t page_off = addr % PAGE_SIZE;
        size_t chunk = PAGE_SIZE - page_off;
        if (chunk > len) chunk = len;

        write_enable();
        cs_low();
        _spi->transfer(CMD_PP);
        _spi->transfer((addr >> 16) & 0xFF);
        _spi->transfer((addr >> 8) & 0xFF);
        _spi->transfer(addr & 0xFF);
        for (size_t i = 0; i < chunk; ++i) {
            _spi->transfer(buf[i]);
        }
        cs_high();
        wait_ready();

        addr += chunk;
        buf  += chunk;
        len  -= chunk;
    }
}

void w25q_read_bytes(uint32_t addr, uint8_t *buf, size_t len) {
    if (!initialized) return;

    cs_low();
    _spi->transfer(CMD_READ);
    _spi->transfer((addr >> 16) & 0xFF);
    _spi->transfer((addr >> 8) & 0xFF);
    _spi->transfer(addr & 0xFF);
    for (size_t i = 0; i < len; ++i) {
        buf[i] = _spi->transfer(0x00);
    }
    cs_high();
}

// void w25q_write_float(uint32_t addr, float v) {
//     uint8_t tmp[sizeof(float)];
//     memcpy(tmp, &v, sizeof(float));
//     w25q_write_bytes(addr, tmp, sizeof(float));
// }

// void w25q_read_float(uint32_t addr, float *v) {
//     uint8_t tmp[sizeof(float)];
//     w25q_read_bytes(addr, tmp, sizeof(float));
//     memcpy(v, tmp, sizeof(float));
// }

// void w25q_write_int32(uint32_t addr, int32_t v) {
//     uint8_t tmp[4];
//     memcpy(tmp, &v, 4);
//     w25q_write_bytes(addr, tmp, 4);
// }

// void w25q_read_int32(uint32_t addr, int32_t *v) {
//     uint8_t tmp[4];
//     w25q_read_bytes(addr, tmp, 4);
//     memcpy(v, tmp, 4);
// }

// void w25q_write_float_array(uint32_t addr, const float *arr, size_t len) {
//     // Write the entire array in one chunk (optimized)
//     w25q_write_bytes(addr, (const uint8_t*)arr, len * sizeof(float));
// }

// void w25q_read_float_array(uint32_t addr, float *arr, size_t len) {
//     w25q_read_bytes(addr, (uint8_t*)arr, len * sizeof(float));
// }

// uint32_t w25q_next_page_address(uint32_t current_addr, size_t data_len) {
//     return current_addr + data_len;
// }
