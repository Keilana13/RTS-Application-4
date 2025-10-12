/* --------------------------------------------------------------
   Application: 03 - Rev1
   Release Type: Baseline Multitask Skeleton Starter Code 
   Class: Real Time Systems - Fall 2025
   AI Use: Commented inline
---------------------------------------------------------------*/
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/adc.h"
#include <string.h>
#include "math.h"
#include "freertos/semphr.h"

// pins
#define LED_PIN GPIO_NUM_2  // Using GPIO2 for the LED
#define BUTTON_GPIO GPIO_NUM_4  // Using GPIO4 for the push button
#define LDR_PIN GPIO_NUM_32  // Using GPIO32 for the LDR
#define LDR_ADC_CHANNEL ADC_CHANNEL_4 // Using ADC component for LDR (GPIO32)
#define AVG_WINDOW 10
#define SENSOR_BUFFER_SIZE 50  // buffer log for 50 readings

// global buffer to store light sensor readings
float sensor_buffer_log[SENSOR_BUFFER_SIZE];
int buffer_index = 0;

// global variable for heartbeat status
bool heartbeat_stable = true;

// Synchronization
static SemaphoreHandle_t xLogMutex;  // Hand off access to the buffer log!
static SemaphoreHandle_t xButtonSem;  // Hand off on button press!

// ISR: Triggered on button press
void IRAM_ATTR button_isr_handler(void *arg) {
    BaseType_t xHigherPrioTaskWoken = pdFALSE;
    xSemaphoreGiveFromISR(xButtonSem, &xHigherPrioTaskWoken);
    portYIELD_FROM_ISR(xHigherPrioTaskWoken);
}

// Toggles LED every 1.4s (2.8s period, 1.4s on and off) which is synced to patient's heartbeat 
// (disabled print functionality for clarity)
void LED_heartbeat(void *pvParameters) {
    bool led_status = false;
    // TickType_t lastTick = 0;
    while (1) {
        // Copilot. Accessed 2025-09-05. Prompt: "how would i print the time that each task is excuted to find out the real period of each task in ms?" Generated using Copilot.
        // TickType_t currentTick = xTaskGetTickCount();
        // printf("[LEDHeartbeat] Executed at: %lu ms, Period: %lu ms\n", currentTick * portTICK_PERIOD_MS, (currentTick - lastTick) * portTICK_PERIOD_MS);
        // lastTick = currentTick;

        // Toggle LED status
        led_status = !led_status;
        gpio_set_level(LED_PIN, led_status);
        // Wait 1400ms for next toggle
        vTaskDelay(pdMS_TO_TICKS(1400));
    }
}

// Prints console message of patient vitals every 7s
void print_vitals(void *pvParameters) {
    // Counter for number of prints
    int count = 0;
    // Last tick time
    // TickType_t lastTick = 0;
    while (1) {
        // Copilot. Accessed 2025-09-05. Prompt: "how would i print the time that each task is excuted to find out the real period of each task in ms?" Generated using Copilot.

        // // Get current tick count
        // TickType_t currentTick = xTaskGetTickCount();
        // // Print task execution time and period
        // printf("[PrintVitals] Executed at: %lu ms, Period: %lu ms\n", currentTick * portTICK_PERIOD_MS, (currentTick - lastTick) * portTICK_PERIOD_MS);
        // // Update last tick time
        // lastTick = currentTick;

        if (heartbeat_stable) {
            // Print stable vitals message
            printf("[PrintVitals] Status[%d]: Stable; average bpm\n", count++);
        }
        else {
            // Print unstable vitals message
            printf("[PrintVitals] Status[%d]: Patient unstable; check alert!\n", count++);
        }
        // Wait 7000ms (7s) for next print
        vTaskDelay(pdMS_TO_TICKS(7000));
    }
}

// sensor reading every 300ms
void light_sensor_task(void *pvParameters) {
    // Configure ADC (12-bit width, 0-3.3V range with 11dB attenuation)
    // adc1_config_width(ADC_WIDTH_BIT_12);
    // adc1_config_channel_atten(LDR_ADC_CHANNEL, ADC_ATTEN_DB_11);

    // Variables to compute LUX
    int raw;
    float Vmeasure = 0.;
    float Rmeasure = 0.;
    float lux = 0.;

    // Constants for LUX calculation
    float GAMMA = 0.7;
    float RL = 50;
    float Vsource = 3.3;
    float ADC_Range = 4096;
    float Rfixed = 10000;

    // Variables for moving average
    int luxreadings[AVG_WINDOW] = {0};
    int idx = 0;
    float sum = 0;
    // Threshold for alert
    int SENSOR_THRESHOLD = 100;

    // Pre-fill the readings array with an initial sample to avoid startup anomaly
    for(int i = 0; i < AVG_WINDOW; ++i) {
        raw =  adc1_get_raw(LDR_ADC_CHANNEL);
        Vmeasure = (raw/ADC_Range) * Vsource;
        Rmeasure = (Rfixed * Vmeasure) / (1 - (Vmeasure/Vsource));
        lux = pow(RL * 1e3 * pow(10, GAMMA) / Rmeasure, (1 / GAMMA));
        luxreadings[i] = lux;
        sum += luxreadings[i];
    }

    // used for delay
    const TickType_t periodTicks = pdMS_TO_TICKS(300); // 300 ms period
    // Before entering the loop, get the current tick count
    TickType_t lastWakeTime = xTaskGetTickCount(); // initialize last wake time 

    // used for time period calculation
    // TickType_t currentTime = pdTICKS_TO_MS( xTaskGetTickCount() );
    // TickType_t previousTime = 0;

    while (1) {
        // Read current sensor value
        raw = adc1_get_raw(LDR_ADC_CHANNEL);
        //printf("**raw **: Sensor %d\n", raw); // debug print

        // Compute LUX
        Vmeasure = (raw/ADC_Range) * Vsource;
        Rmeasure = Rfixed * (Vmeasure / (Vsource - Vmeasure));
        lux = pow(RL * 1e3 * pow(10, GAMMA) / Rmeasure, (1 / GAMMA));
        //printf("**LUX**: Sensor %0.2f\n", lux); // debug print

        // wait/lock mutex for 20ms to store sensor readings in the buffer log
        if (xSemaphoreTake(xLogMutex, pdMS_TO_TICKS(20))){
            sensor_buffer_log[buffer_index] = lux;
            // circular buffer: stores the newest 50 readings, overwriting old data when full
            buffer_index = (buffer_index + 1) % SENSOR_BUFFER_SIZE;
            xSemaphoreGive(xLogMutex);  // give up the semaphore
        }

        // Update moving average buffer
        sum -= luxreadings[idx];       // remove oldest value from sum
        
        luxreadings[idx] = lux;        // place new reading
        sum += lux;                 // add new value to sum
        idx = (idx + 1) % AVG_WINDOW;
        int avg = sum / AVG_WINDOW; // compute average
        //printf("**AVG**: Sensor %d\n", avg); // debug print

        // if avg heartbeat exceeds threshold (100 bpm), print alert
        if (avg >= SENSOR_THRESHOLD) {
            heartbeat_stable = false;
            printf("**Alert**: Heartbeat average %d bpm is too high; exceeds threshold of %d bpm!\n", avg, SENSOR_THRESHOLD);
        } 
        else {
            heartbeat_stable = true;
          printf("Heartbeat average within normal range: %d bpm\n", avg);
        }

        // // print out time period
        // previousTime = currentTime;
        // currentTime = pdTICKS_TO_MS( xTaskGetTickCount());
        // printf("Heartbeat period: %lu ms\n", currentTime - previousTime);

        // delays until the next cycle to maintain a consistent period
        vTaskDelayUntil(&lastWakeTime, periodTicks);
    }
}

// wait for button, "compress" and dump log
void logger_task(void *arg) {
    while (1) {
        // Block until ISR signals button press
        if (xSemaphoreTake(xButtonSem, portMAX_DELAY) == pdTRUE) {
            printf("UCF-DEMO> Logger: Button semaphore received\n");
            
            // create a local copy of the buffer
            float copy[SENSOR_BUFFER_SIZE];
            int count = 0;
            printf("UCF-DEMO> Logger: Local array created\n");

            // Lock mutex to read from buffer
            if (xSemaphoreTake(xLogMutex, pdMS_TO_TICKS(100))) {
                printf("UCF-DEMO> Logger: Mutex acquired\n");
                // copy the buffer log to local copy
                memcpy(copy, sensor_buffer_log, sizeof(copy));
                printf("UCF-DEMO> Logger: Buffer copied\n");
                count = buffer_index;
                
                // Debug: Print first 10 values to see what's in the buffer
                printf("UCF-DEMO> First 10 buffer values: ");
                for (int i = 0; i < 10; i++) {
                    printf("%.1f ", copy[i]);
                }
                printf("\n");
                // give up the mutex
                xSemaphoreGive(xLogMutex);
                printf("UCF-DEMO> Logger: Mutex released\n");
            }

            // Simulate compression (calculate stats)
            float min = 4095.0, max = 0.0;
            float sum = 0.0;
            for (int i = 0; i < SENSOR_BUFFER_SIZE; i++) {
                if (copy[i] < min) min = copy[i];
                if (copy[i] > max) max = copy[i];
                sum += copy[i];
            }

            float avg = sum / SENSOR_BUFFER_SIZE;
            printf("UCF-DEMO> [LOG DUMP] readings %d: min=%.2f, max=%.2f, avg=%.2f\n", count, min, max, avg);
            printf("UCF-DEMO> Logger: Task complete\n");
        }
    }
}

void app_main() {
    // LED Config
    gpio_reset_pin(LED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);

    // ADC Config for LDR
    gpio_reset_pin(LDR_PIN);
    gpio_set_direction(LDR_PIN, GPIO_MODE_INPUT);
    adc1_config_width(ADC_WIDTH_BIT_12); // 12-bit ADC resolution
    adc1_config_channel_atten(LDR_ADC_CHANNEL, ADC_ATTEN_DB_11); // 11dB attenuation

    // Button Config
    gpio_reset_pin(BUTTON_GPIO);
    gpio_set_direction(BUTTON_GPIO, GPIO_MODE_INPUT);
    gpio_pullup_en(BUTTON_GPIO);

    // Create semaphores for the buffer log and button press
    xLogMutex = xSemaphoreCreateMutex();
    xButtonSem = xSemaphoreCreateBinary();
    // checks that the semaphores were created successfully
    assert(xLogMutex && xButtonSem);

    // Install GPIO ISR service
    gpio_install_isr_service(0);
    printf("UCF-DEMO> configuring button\n");

    // ISR setup
    // sets when the interrupt triggers: on the falling edge (button press)
    gpio_set_intr_type(BUTTON_GPIO, GPIO_INTR_NEGEDGE);
    // registers the interrupt handler: button_isr_handler
    gpio_isr_handler_add(BUTTON_GPIO, button_isr_handler, NULL);

    // tasks creation all on core 1
    // (function, readable_name, stack_size, parameter_passed, priority, task_handle, core 1 or 0)
    xTaskCreatePinnedToCore(LED_heartbeat, "LEDHeartbeat", 2048, NULL, 0, NULL, 1); // low priority
    xTaskCreatePinnedToCore(print_vitals, "PrintVitals", 4096, NULL, 0, NULL, 1); // low priority
    xTaskCreatePinnedToCore(light_sensor_task, "LightSensorTask", 4096, NULL, 1, NULL, 1); // medium priority
    xTaskCreatePinnedToCore(logger_task, "Logger", 4096, NULL, 2, NULL, 1); // high priority
}