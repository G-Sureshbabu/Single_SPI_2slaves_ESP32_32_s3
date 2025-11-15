#ifndef W25Q_EXFLASH_SPI_H
#define W25Q_EXFLASH_SPI_H

#include <Arduino.h>
#include <SPI.h>
#include <stdint.h>
#include <string.h>

// Commands
#define CMD_WREN    0x06
#define CMD_RDSR    0x05
#define CMD_SE      0x20  // 4KB sector erase
#define CMD_PP      0x02  // Page program
#define CMD_READ    0x03  // Read data

#define PAGE_SIZE   256
#define SECTOR_SIZE 4096


// Initialize SPI flash (CS pin, SPI bus)
// bool w25q_init(int cs_pin, int sck, int miso, int mosi, SPIClass *spi_bus); //commented on 15-11-25
// Update function signature
bool w25q_init(int cs_pin, int sck, int miso, int mosi, SPIClass *spi_bus, bool call_begin = true); //on 15-11-25
uint32_t w25q_read_jedec_id(void); // added on 15-11-25
// Erase sector
void w25q_erase_sector(uint32_t addr);

// Read/write bytes
void w25q_write_bytes(uint32_t addr, const uint8_t *buf, size_t len);
void w25q_read_bytes(uint32_t addr, uint8_t *buf, size_t len);

// // Read/write typed data
// void w25q_write_float(uint32_t addr, float v);
// void w25q_read_float(uint32_t addr, float *v);

// void w25q_write_int32(uint32_t addr, int32_t v);
// void w25q_read_int32(uint32_t addr, int32_t *v);

// // Read/write float array
// void w25q_write_float_array(uint32_t addr, const float *arr, size_t len);
// void w25q_read_float_array(uint32_t addr, float *arr, size_t len);

// uint32_t w25q_next_page_address(uint32_t current_addr, size_t data_len);

//  Template functions (generic) these function is uses generic data with single value with different data type
template<typename T>
void w25q_write_data(uint32_t addr, const T &data) 
{
  w25q_write_bytes(addr, reinterpret_cast<const uint8_t*>(&data), sizeof(T));
}

template<typename T>
void w25q_read_data(uint32_t addr, T &data)
{
  w25q_read_bytes(addr, reinterpret_cast<uint8_t*>(&data), sizeof(T));
}

//  Write/Read array of any datatype
template<typename T>
void w25q_write_array(uint32_t addr, const T *arr, size_t count) 
{
  w25q_write_bytes(addr, reinterpret_cast<const uint8_t*>(arr), sizeof(T) * count);
}

template<typename T>
void w25q_read_array(uint32_t addr, T *arr, size_t count)
 {
  w25q_read_bytes(addr, reinterpret_cast<uint8_t*>(arr), sizeof(T) * count);
}

#endif


