# Keilana Brooks
# EEE 4775: RTS
# Application 4

## Project Description
The goal of Application 4 is to build off on Applications 1-3 and use the skills I've learned to design and deploy a multi-tasking system that handles real-world events, coordinates sensor inputs, and protects critical system resources — all in real time. This includes a push button functionalty with an internal pull-up, a sensor task for the potentiometer, and LEDs to indicate status of the system using mutexes and binary semaphore. The green LED blinks every 1 second to indicate the status of the system, and when the button or sensor mutex is taken, the red led blinks once. The context for this application is tracking a patient's "heart rate” analog input from the potentiometer and pushing an emergency alert button to request intervention. 

### Q1: Signal Discipline
How does the binary semaphore synchronize the button task with the system? What happens if the button is pressed multiple times quickly? How might this differ if you’d used a counting semaphore instead?

When the button is pressed, the binary semaphore is signaled which notifies the button_task and the event_handler_task that the button event has occured. If the button is pressed multiple times quikly, the system still processes the button presses and completes its tasks. If I used a counting semaphore instead, then the system would only complete its tasks for the button press after the button is pressed a certain number of times. 


### Q2: Event Flood Handling
When you adjust the potentiometer rapidly above/below threshold, what behavior do you observe with the red LED and console prints? How does the counting semaphore handle multiple signals? What would break if you swapped it for a binary semaphore?

When I adjust the potentiometer rapidly from below to above the treshold, the red LED only blinks once and a console print is displayed once I pass the threshold. If I stay above or below the threshold, the red LED doesn't blink and a console print isn't displayed, except for the print for the raw value of the sensor. The counting semaphore take up to a max of 10+1 signals, and in a FIFO the signals are processed. If the max is reached, the additional signals are ignored. If I swapped the counting semaphore for a binary semaphore, then not all of the sensor events would be processed.


### Q3: Protecting Shared Output
Describe a moment where removing the mutex caused incorrect console behavior or other issues. Why do mutexes matter for protecting output? What real-world failure could occur if logs were interleaved or shared state was modified concurrently?

I removed the print mutexes in the button and sensor and event handler tasks and when the button and sensor tasks were triggered, the console printed out of order. Mutexes prevent this by allowing only one task to print at a time, thus protecting output. A real-world failure could be unreadable vital data which could imapct the system.


### Q4: Scheduling and Preemption
Did task priorities influence system responsiveness as expected? Give one example where a high-priority task preempted a lower one. What happened to the heartbeat during busy periods?

I changed all of the tasks to try to induce starvation, but the system performed normally. I would imagine that the button task has a higher priority compared to the heartbeat task. So if the button is pressed at the same time the heartbeat delay has finished, the button task would preempt the heartbeat task. 

 
### Q5: Timing and Responsiveness
The code provided uses `vTaskDelay` rather than `vTaskDelayUntil`. How did delays impact system responsiveness and behavior? Does your polling rate affect event detection? Would you consider changing any of the `vTaskDelay` rather than `vTaskDelayUntil` - why or why not? Adjust your code accordingly.

The delays didn't impact the system's responsiveness or behavior since there wasn't any noticable drifting. The polling rate can affect event detection, but in this system it did not negatively impact the system. I was considering changing all of the vTaskDelay to vTaskDelayUntil, but seeing as the system performs as it should, I don't see a need to.


### Q6: Theme Integration
Connect your implementation to your chosen theme. What does each task/LED/semaphore represent in that real-world system? How might synchronization be life-critical in your domain?

The LED task represents the patient's heartbeat, the button task represents the emergency button if the patient needs help and blinks the red LED, and the sensor task represents changing the number of beats per minute (bpm) of the device. If the device's bpm is set to over 100, then an alert is printed and the red LED blinks. If there wasn't synchornization between when the sensor alert is triggered, and the console print, and the red LED, the patient and healthcare employee could be confused on the actual state of the paitent and would be unsure of what to do.