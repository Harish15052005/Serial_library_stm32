Library for using arduino like serial functions (for both usb and uart). 

It includes functions analogus to arduinos `Serial.print, Serial.println, Serial.read, Serial.available, Serial.parseIn t, Serial.parseFloat, Serial.read(),` etc. (You can review the header file for more functions).

The library is tested on bluepill f103c8t6, but should work on other devices as well. 

Till now only usb (virtual com port) is tested, but uart should work as well (though it is not tested yet).

# Usage 
1. copy the serialHarish.h file to Core/Inc and serialHarish.c to Core/Src
2. include the header file in your main.c file.
```
#include "serialHarish.h"
```
3. Initialize a receive buffer and make an instance of the Serial port in your main.c file (SerialUSB in example.c at line 54)
```
uint8_t USB_RX_BUFFER[256];
SerialPort_t SerialUSB;

// If using UART, you can create another instance:
// uint8_t UART_RX_BUFFER[256];
// SerialPort_t SerialUART;
```
4. Create a transmit callback function. The library needs to know how to send data out to the hardware. Place this in main.c (line 73 of example.c)
```
#include "usbd_cdc_if.h" // Make sure this is included at the top

void USB_Transmit_Callback(uint8_t *data, uint16_t len) {
    uint8_t result;
    uint32_t timeout = HAL_GetTick() + 8; // Small timeout to prevent freezing

    do {
        result = CDC_Transmit_FS(data, len);
    } while (result == USBD_BUSY && HAL_GetTick() < timeout);
}
```
For UART (example using huart1):
```
extern UART_HandleTypeDef huart1; //dont forget extern the uart handle at the top of your main.c

void UART_Transmit_Callback(uint8_t *data, uint16_t len) {
    HAL_UART_Transmit(&huart1, data, len, 100);
}
```

5. Initialize the sensor instance using the Serial_Init function inside your main function (line 133 of example.c)

```
Serial_Init(&SerialUSB, USB_RX_BUFFER, sizeof(USB_RX_BUFFER), USB_Transmit_Callback);

// If using UART:
// Serial_Init(&SerialUART, UART_RX_BUFFER, sizeof(UART_RX_BUFFER), UART_Transmit_Callback);
```

6.Feed incoming data to the library. You must push received bytes into the library's buffer so it can parse them.
For USB CDC:
Open /USB_DEVICE/App/usbd_cdc_if.c. Add the include and extern variable at the top, then update the CDC_Receive_FS function:
```
/* USER CODE BEGIN INCLUDES */
#include "serialHarish.h"
extern SerialPort_t SerialUSB;
/* USER CODE END INCLUDES */

// ... inside CDC_Receive_FS ...
static int8_t CDC_Receive_FS(uint8_t* Buf, uint32_t *Len) {
    /* USER CODE BEGIN 6 */
    for (uint32_t i = 0; i < *Len; i++) {
        Serial_Push(&SerialUSB, Buf[i]);
    }
    
    USBD_CDC_SetRxBuffer(&hUsbDeviceFS, &Buf[0]);
    USBD_CDC_ReceivePacket(&hUsbDeviceFS);
    return (USBD_OK);
    /* USER CODE END 6 */
}
```
For UART:
In main.c (or stm32f1xx_it.c), use the UART receive complete callback. Make sure you have enabled the UART interrupt reception first (HAL_UART_Receive_IT).
```
extern uint8_t uart_rx_byte; // The variable storing your incoming byte

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == USART1) {
        Serial_Push(&SerialUART, uart_rx_byte);
        HAL_UART_Receive_IT(&huart1, &uart_rx_byte, 1); // restart interrupt
    }
}
```
7.Use the Arduino-like functions in your main loop to read and transmit data. For example:
```
while (1) {
      // Example of receiving data
      if (Serial_Available(&SerialUSB) > 0) {
          int incomingValue1 = Serial_ParseInt(&SerialUSB);
          int incomingValue2 = Serial_ParseInt(&SerialUSB);
          
          // Do something with the values...
      }

      // Example of transmitting data (non-blocking)
      static uint32_t prevSendTime = 0;
      if (HAL_GetTick() - prevSendTime > 100) {
          prevSendTime = HAL_GetTick();
          
          Serial_PrintStr(&SerialUSB, "Value: ");
          Serial_PrintInt(&SerialUSB, 1024);
          Serial_Println(&SerialUSB);
      }
  }
```