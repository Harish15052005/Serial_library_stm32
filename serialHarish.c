#include "serialHarish.h"
#include <stdlib.h>
#include <ctype.h>

// --- Initialization ---
void Serial_Init(SerialPort_t *port, uint8_t *buffer, uint16_t size, Serial_Transmit_Func transmit_fn) {
    port->rx_buffer = buffer;
    port->buffer_size = size;
    port->rx_head = 0;
    port->rx_tail = 0;
    port->transmit_fn = transmit_fn; // Assign the transmit method
}

// --- Reception Functions ---
void Serial_Push(SerialPort_t *port, uint8_t data) {
    port->rx_buffer[port->rx_head] = data;
    port->rx_head = (port->rx_head + 1) % port->buffer_size;
}

uint16_t Serial_Available(SerialPort_t *port) {
    if (port->rx_head >= port->rx_tail) {
        return port->rx_head - port->rx_tail;
    } else {
        return (port->buffer_size - port->rx_tail + port->rx_head);
    }
}

int Serial_Read(SerialPort_t *port) {
    if (port->rx_head == port->rx_tail) return -1;
    uint8_t c = port->rx_buffer[port->rx_tail];
    port->rx_tail = (port->rx_tail + 1) % port->buffer_size;
    return c;
}

long Serial_ParseInt(SerialPort_t *port) {
    long value = 0; int sign = 1; char c;
    uint32_t timeout = HAL_GetTick() + 1000;
    while (HAL_GetTick() < timeout) {
        if (Serial_Available(port)) {
            c = Serial_Read(port);
            if (c == '-') { sign = -1; break; }
            if (isdigit((unsigned char)c)) { value = c - '0'; break; }
        }
    }
    while (HAL_GetTick() < timeout) {
        if (Serial_Available(port)) {
            c = Serial_Read(port);
            if (isdigit((unsigned char)c)) {
                value = (value * 10) + (c - '0');
                timeout = HAL_GetTick() + 1000;
            } else break;
        }
    }
    return value * sign;
}

float Serial_ParseFloat(SerialPort_t *port) {
    char floatBuf[20]; int idx = 0; char c;
    uint32_t timeout = HAL_GetTick() + 1000;
    while (HAL_GetTick() < timeout) {
        if (Serial_Available(port)) {
            c = Serial_Read(port);
            if (isdigit((unsigned char)c) || c == '-' || c == '+' || c == '.') {
                floatBuf[idx++] = c; break;
            }
        }
    }
    while (HAL_GetTick() < timeout && idx < 19) {
        if (Serial_Available(port)) {
            c = Serial_Read(port);
            if (isdigit((unsigned char)c) || c == '.') {
                floatBuf[idx++] = c;
                timeout = HAL_GetTick() + 1000;
            } else break;
        }
    }
    floatBuf[idx] = '\0';
    return atof(floatBuf);
}

// --- NEW: Transmission Functions ---

void Serial_Write(SerialPort_t *port, uint8_t *data, uint16_t len) {
    if (port->transmit_fn != NULL) {
        port->transmit_fn(data, len); // Call the assigned hardware function
    }
}

void Serial_Println(SerialPort_t *port) {
    Serial_PrintStr(port, "\r\n");
}

void Serial_PrintStr(SerialPort_t *port, const char *str) {
    uint16_t len = 0;
    while (str[len] != '\0') len++; // Fast string length
    Serial_Write(port, (uint8_t *)str, len);
}

void Serial_PrintlnStr(SerialPort_t *port, const char *str) {
    Serial_PrintStr(port, str);
    Serial_Println(port);
}

// Custom fast integer to string conversion (avoids heavy sprintf)
void Serial_PrintInt(SerialPort_t *port, long val) {
    char buf[12]; // Enough for 32-bit int + sign + null
    char *ptr = buf + 11;
    *ptr = '\0';
    int is_negative = 0;

    if (val == 0) {
        Serial_PrintStr(port, "0");
        return;
    }
    if (val < 0) {
        is_negative = 1;
        val = -val;
    }
    while (val > 0) {
        *(--ptr) = (val % 10) + '0';
        val /= 10;
    }
    if (is_negative) *(--ptr) = '-';

    Serial_PrintStr(port, ptr);
}

void Serial_PrintlnInt(SerialPort_t *port, long val) {
    Serial_PrintInt(port, val);
    Serial_Println(port);
}

// Custom fast float to string conversion (avoids heavy sprintf)
void Serial_PrintFloat(SerialPort_t *port, float val, uint8_t dp) {
    if (val < 0.0) {
        Serial_PrintStr(port, "-");
        val = -val;
    }

    // Apply basic rounding
    float rounding = 0.5;
    for (uint8_t i = 0; i < dp; ++i) rounding /= 10.0;
    val += rounding;

    // Extract Integer Part
    long int_part = (long)val;
    float remainder = val - (float)int_part;

    Serial_PrintInt(port, int_part);

    // Extract Fractional Part
    if (dp > 0) {
        Serial_PrintStr(port, ".");
        while (dp > 0) {
            remainder *= 10.0;
            int digit = (int)remainder;
            char c = digit + '0';
            Serial_Write(port, (uint8_t *)&c, 1);
            remainder -= digit;
            dp--;
        }
    }
}

void Serial_PrintlnFloat(SerialPort_t *port, float val, uint8_t dp) {
    Serial_PrintFloat(port, val, dp);
    Serial_Println(port);
}
