/* --------------------------------------------------------------
   Application: 04 - Rev1
   Release Type: Use of Memory Based Task Communication
   Class: Real Time Systems - Su 2025
   Author: [M Borowczak] 
   Email: [mike.borowczak@ucf.edu]
   Company: [University of Central Florida]
   Website: theDRACOlab.com
   AI Use: Please commented inline where you use(d) AI
---------------------------------------------------------------*/

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "driver/gpio.h"
#include "driver/adc.h"
#include "esp_log.h"

// pins
#define LED_GREEN GPIO_NUM_5 // heartbeat LED
#define LED_RED   GPIO_NUM_4 // alert LED
#define BUTTON_PIN GPIO_NUM_18
#define POT_ADC_CHANNEL ADC1_CHANNEL_6 // GPIO34

#define MAX_COUNT_SEM 10 
// TODO 7: Based ont the speed of events; 
//can you adjust this MAX Semaphore Counter to not miss a high frequency threshold events
//over a 30 second time period, e.g., assuming that the sensor exceeds the threshold of 30 seconds, 
//can you capture every event in your counting semaphore? what size do you need?


// Threshold for analog sensor
// min/max of the adc raw reading: 0 - 4095
#define SENSOR_THRESHOLD 100

// Handles for semaphores and mutex - you'll initialize these in the main program
SemaphoreHandle_t sem_button;
SemaphoreHandle_t sem_sensor;
SemaphoreHandle_t print_mutex;

volatile int SEMCNT = 0; //You may not use this value in your logic -- but you can print it if you wish

// heartbeat led to cycle once per second (on for 1s, off for 1s)
void heartbeat_task(void *pvParameters) {
    bool led_status = false;
    while (1) {
        led_status = !led_status;
        gpio_set_level(LED_GREEN, led_status);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

// reads raw potentiometer value every 100ms
void sensor_task(void *pvParameters) {
    bool below_threshold = true; // record previous state
    while (1) {
        int heartbeat_val = adc1_get_raw(POT_ADC_CHANNEL);

        // serial print to log the raw sensor value (mutex protected)
        xSemaphoreTake(print_mutex, portMAX_DELAY);
        printf("[sensor_task]: Value: %d\n", heartbeat_val);
        xSemaphoreGive(print_mutex);

        // checking if current hearbeat is above the threshold and 
        // if the previous heartbeat was below threshold = rising edge
        if (heartbeat_val > SENSOR_THRESHOLD && below_threshold) {
            if(SEMCNT < MAX_COUNT_SEM+1) SEMCNT++; // DO NOT REMOVE THIS LINE
            // uses a counting semaphore to signal event
            xSemaphoreGive(sem_sensor);  // Signal sensor event
        }

        // update the below_threshold state
        if (heartbeat_val <= SENSOR_THRESHOLD) {
            below_threshold = true;
        } else {
            below_threshold = false;
        }

        // delays for 100ms before next reading
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

// emergency alert button to request intervention
void button_task(void *pvParameters) {
    int previous_button_state = 1; // record previous button state; 1 for pullup
    while (1) {
        int state = gpio_get_level(BUTTON_PIN);
        
        // semaphore triggered on falling edge = a button press (signal was high, now low)
        if (state == 0 && previous_button_state == 1) {
            xSemaphoreGive(sem_button);
            // console print indicating button was pressed (mutex protected)
            xSemaphoreTake(print_mutex, portMAX_DELAY);
            printf("[button_task]: Emergency Button Pressed! Help Patient\n");
            xSemaphoreGive(print_mutex);
        }
        
        previous_button_state = state; // update previous button state
            
        vTaskDelay(pdMS_TO_TICKS(10)); // Do Not Modify This Delay!
    }
}

// waits on either the sensor or button semaphores and performs actions
void event_handler_task(void *pvParameters) {
    while (1) {
        // if sensor event occurred, print alert and blink red LED
        if (xSemaphoreTake(sem_sensor, 0)) {
            //printf("debug print: %d\n", SEMCNT);
            SEMCNT--;  // DO NOT MODIFY THIS LINE

            xSemaphoreTake(print_mutex, portMAX_DELAY);
            printf("Sensor event: High Heartbeat Set! Check Patient\n");
            xSemaphoreGive(print_mutex);

            gpio_set_level(LED_RED, 1);
            vTaskDelay(pdMS_TO_TICKS(100));
            gpio_set_level(LED_RED, 0);
        }

        // if button event occurred, print alert and blink red LED 
        if (xSemaphoreTake(sem_button, 0)) {
            xSemaphoreTake(print_mutex, portMAX_DELAY);
            printf("Button event: System alert triggered!\n");
            xSemaphoreGive(print_mutex);

            gpio_set_level(LED_RED, 1);
            vTaskDelay(pdMS_TO_TICKS(300));
            gpio_set_level(LED_RED, 0);
        }

        vTaskDelay(pdMS_TO_TICKS(10)); // Idle delay to yield CPU
    }
}

void app_main(void) {
    // Configure output LEDs
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << LED_GREEN) | (1ULL << LED_RED),
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_config(&io_conf);

    // Configure input button
    gpio_config_t btn_conf = {
        .pin_bit_mask = (1ULL << BUTTON_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE
    };
    gpio_config(&btn_conf);

    // Configure ADC
    adc1_config_width(ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(POT_ADC_CHANNEL, ADC_ATTEN_DB_11);

    // Create sync primitives
    sem_button = xSemaphoreCreateBinary();
    sem_sensor = xSemaphoreCreateCounting(MAX_COUNT_SEM, 0);
    print_mutex = xSemaphoreCreateMutex();

    // Create tasks
    xTaskCreate(heartbeat_task, "heartbeat", 2048, NULL, 1, NULL);
    xTaskCreate(sensor_task, "sensor", 2048, NULL, 2, NULL);
    xTaskCreate(button_task, "button", 2048, NULL, 3, NULL);
    xTaskCreate(event_handler_task, "event_handler", 2048, NULL, 2, NULL);
}
