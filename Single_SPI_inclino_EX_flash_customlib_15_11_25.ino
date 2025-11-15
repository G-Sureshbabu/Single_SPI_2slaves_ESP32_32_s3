#include <Arduino.h>
#include <SPI.h>
#include <SCL3300.h>
#include "W25Q_EXFLASH_SPI.h"

#define INCLINO_CS 10     //chip select pin for inclinometer
#define MOSI 11          //common MOSI for both inclinometer and EXTERNAL FLASH chip (Windbond)
#define SCK 12          //common SCK for both inclinometer and EXTERNAL FLASH chip (Windbond)
#define MISO 13         //common MISO for both inclinometer and EXTERNAL FLASH chip (Windbond)
#define FLASH_CS 34     //chip select pin for FLASH CHIP

float Arc_dis_mm = 0;
float Broad_gauge_R_mm = 1676;

SCL3300 inclinometer; //inclinometer is the object for SCL3300

// Use ONLY ONE SPIClass instance for both devices
SPIClass sharedSPI(FSPI);

void init_inclinometer()
{
  Serial.println("Initializing SCL3300 Inclinometer...");
  
  // Configure CS pin
  pinMode(INCLINO_CS, OUTPUT);  
  digitalWrite(INCLINO_CS, HIGH);
  
  // Initialize inclinometer (it should use the already-initialized SPI bus)  //since it has initialized in setup function
  if (!inclinometer.begin(sharedSPI, INCLINO_CS))
  {
    Serial.println("ERROR: Murata SCL3300 inclinometer not connected!");
    Serial.flush();
    delay(2000);
    while (1); // Stop here if failed
  }
  
  inclinometer.setMode(1);
  Serial.println("Murata SCL3300 initialized successfully.");
}

void Init_EX_FLASH()
{
  Serial.println("Initializing W25Q Flash...");
  
  // Initialize flash with the SAME SPI bus (don't call begin again)
  // Modified w25q_init to NOT call begin() if SPI already initialized
  pinMode(FLASH_CS, OUTPUT);
  digitalWrite(FLASH_CS, HIGH);
  
  if (!w25q_init(FLASH_CS, SCK, MISO, MOSI, &sharedSPI, false)) // Added flag //if it is false it does not call the begin function again.
  {
    Serial.println("ERROR: Flash initialization failed!");
    while(1);
  }
  
  Serial.println("W25Q Flash initialized successfully.");
}

void get_inclinometer()
{
  static int count = 0;
  
  // Ensure flash is deselected
  digitalWrite(FLASH_CS, HIGH); //making FLASH_CS as high so no conflict is occurred.
  delay(1); // Small delay for bus settling
  
  if(inclinometer.available())
  {
    float y_tilt = inclinometer.getTiltLevelOffsetAngleY();
    Serial.printf("Y-axis tilt angle: %.3f degrees\n", y_tilt);
    count = 0;
  }
  else
  {
    count++;
    if(count > 3)
    {
      count = 0;
      Serial.println("WARNING: Inclinometer data unavailable, resetting...");
      inclinometer.reset();
    }
  }
}

void Write_EX_FLASH()
{
  // Ensure inclinometer is deselected
  digitalWrite(INCLINO_CS, HIGH);   //making INCLINO_CS as high so no conflict is occurred.
  delay(1); // Small delay for bus settling
  
  Serial.println("Erasing flash sector...");
  w25q_erase_sector(0x0000);
  
  Serial.println("Writing data to flash...");
  float f_val = 1.23;
  int32_t i_val = 987;
  w25q_write_data(0x0000, f_val);
  w25q_write_data(0x0020, i_val);
  Serial.println("Data written successfully!");
}

void Read_EX_FLASH()
{
  // Ensure inclinometer is deselected
  digitalWrite(INCLINO_CS, HIGH);   //making INCLINO_CS as high so no conflict is occurred.
  delay(1);
  
  float readBack1;
  w25q_read_data(0x0000, readBack1);
  Serial.printf("Read float: %.3f\n", readBack1);

  int32_t readBack2;
  w25q_read_data(0x0020, readBack2);
  Serial.printf("Read int: %d\n", readBack2);
}

void setup()
{
  Serial.begin(115200);
  delay(2000);
  Serial.println("\n\n=== ESP32-S3 Dual SPI Device Test ===\n");
  
  // Initialize the shared SPI bus ONCE
  sharedSPI.begin(SCK, MISO, MOSI, -1); // -1 = no hardware CS
  sharedSPI.setFrequency(1000000); // Start with 1MHz for stability
  sharedSPI.setDataMode(SPI_MODE0);
  sharedSPI.setBitOrder(MSBFIRST);
  
  Serial.println("Shared SPI bus initialized.");
  
  // Initialize both devices
  init_inclinometer();
  delay(100); //giving small delays for stable initialization
  Init_EX_FLASH();
  
  Serial.println("\nSetup complete!\n");
}

bool flag = false;

void loop()
{
  // Test inclinometer
  Serial.println("\n--- Reading Inclinometer ---");
  get_inclinometer();
  delay(500);
  
  // Test flash
  Serial.println("\n--- Testing Flash ---");
  if(flag == false)
  {
    flag = true;
    Write_EX_FLASH();
  }
  Read_EX_FLASH();
  
  delay(2000);
}