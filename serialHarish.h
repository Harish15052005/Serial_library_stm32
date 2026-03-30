#ifndef SERIALHARISH_H
#define SERIALHARISH_H

#include "stm32f1xx_hal.h" // Change f1 to your specific MCU family if not Bluepill
#include <stdint.h>
#include <stdbool.h>

// Function pointer type for transmitting data
typedef void (*Serial_Transmit_Func)(uint8_t *data, uint16_t len);

// The Serial Port Object Structure
typedef struct {
    uint8_t *rx_buffer;
    uint16_t buffer_size;
    volatile uint16_t rx_head;
    volatile uint16_t rx_tail;
    Serial_Transmit_Func transmit_fn; // Hardware specific transmit callback
} SerialPort_t;

// Initialization
void Serial_Init(SerialPort_t *port, uint8_t *buffer, uint16_t size, Serial_Transmit_Func transmit_fn);

// Interrupt Data Feeder
void Serial_Push(SerialPort_t *port, uint8_t data);

// Arduino-like Reading Functions
uint16_t Serial_Available(SerialPort_t *port);
int      Serial_Read(SerialPort_t *port);
long     Serial_ParseInt(SerialPort_t *port);
float    Serial_ParseFloat(SerialPort_t *port);

// --- NEW: Highly Efficient Print Functions ---

// Base raw write
void Serial_Write(SerialPort_t *port, uint8_t *data, uint16_t len);

// Strings
void Serial_PrintStr(SerialPort_t *port, const char *str);
void Serial_PrintlnStr(SerialPort_t *port, const char *str);

// Integers
void Serial_PrintInt(SerialPort_t *port, long val);
void Serial_PrintlnInt(SerialPort_t *port, long val);

// Floats (dp = decimal places)
void Serial_PrintFloat(SerialPort_t *port, float val, uint8_t dp);
void Serial_PrintlnFloat(SerialPort_t *port, float val, uint8_t dp);

// Newline helper
void Serial_Println(SerialPort_t *port);

#endif /* SERIALHARISH_H */
