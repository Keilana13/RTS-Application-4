/* --------------------------------------------------------------
   Application: 01 - Rev1
   Release Type: Sub - Optimal Baseline Code 
   Class: Real Time Systems - Su 2025
   AI Use: Commented inline
---------------------------------------------------------------*/
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"

#define LED_PIN GPIO_NUM_2

// Blinks LED every 250ms
void blink_task(void *pvParameters) {
    int state = 0;
    while (1) {
        // Toggle LED state
        state = !state;
        gpio_set_level(GPIO_NUM_2, state);
        // Wait 250ms after setting LED state
        vTaskDelay(pdMS_TO_TICKS(250));
    }
}

// Prints console message of patient vitals every 10s
void print_task(void *pvParameters) {
    int count = 0;
    while (1) {
        printf("Status[%d]: Patient is stable\n", count++);
        // Wait 10000ms (10s)for next print
        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}

void app_main() {
    // GPIO Config
    gpio_reset_pin(LED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);

    // Run the blink and print tasks independently
    xTaskCreate(blink_task, "BlinkTask", 2048, NULL, 1, NULL);
    xTaskCreate(print_task, "PrintTask", 2048, NULL, 1, NULL);
}
