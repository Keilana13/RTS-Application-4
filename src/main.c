/* --------------------------------------------------------------
   Application: 01 - Rev1
   Release Type: Baseline Multitask Skeleton Starter Code 
   Class: Real Time Systems - Fall 2025
   AI Use: Commented inline
---------------------------------------------------------------*/
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"

#define LED_PIN GPIO_NUM_16  // Using GPIO16 for the LED

// Blinks LED at 2 Hz (500ms period, 250ms on and off) which is synced to patient's heartbeat
void LED_heartbeat(void *pvParameters) {
    bool led_status = false;
    TickType_t lastTick = 0;
    while (1) {
        // Copilot. Accessed 2025-09-05. Prompt: "how would i print the time that each task is excuted to find out the real period of each task in ms?" Generated using Copilot.
        TickType_t currentTick = xTaskGetTickCount();
        printf("[LEDHeartbeat] Executed at: %lu ms, Period: %lu ms\n", currentTick * portTICK_PERIOD_MS, (currentTick - lastTick) * portTICK_PERIOD_MS);
        lastTick = currentTick;

        // Toggle LED status
        led_status = !led_status;
        gpio_set_level(LED_PIN, led_status);
        // Wait 250ms after setting LED status
        vTaskDelay(pdMS_TO_TICKS(250));
    }
}



// Prints console message of patient vitals every 10s
void print_vitals(void *pvParameters) {
    // Counter for number of prints
    int count = 0;
    // Last tick time
    TickType_t lastTick = 0;
    while (1) {
        // Copilot. Accessed 2025-09-05. Prompt: "how would i print the time that each task is excuted to find out the real period of each task in ms?" Generated using Copilot.

        // Get current tick count
        TickType_t currentTick = xTaskGetTickCount();
        // Print task execution time and period
        printf("[PrintVitals] Executed at: %lu ms, Period: %lu ms\n", currentTick * portTICK_PERIOD_MS, (currentTick - lastTick) * portTICK_PERIOD_MS);
        // Update last tick time
        lastTick = currentTick;

        // Print vitals message
        printf("Status[%d]: Stable; 60 bpm\n", count++);
        // Wait 10000ms (10s)for next print
        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}

void app_main() {
    // GPIO Config
    gpio_reset_pin(LED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);

    // Run the LED heartbeat and print vitals independently
    // (function, readable_name, stack_size, parameter_passed, priority, task_handle)
    xTaskCreate(LED_heartbeat, "LEDHeartbeat", 2048, NULL, 1, NULL);
    xTaskCreate(print_vitals, "PrintVitals", 2048, NULL, 1, NULL);
}