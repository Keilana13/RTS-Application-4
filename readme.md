# Keilana Brooks
# EEE 4775: RTS
# Application 3

## Project Description
The goal of Application 3 is to build off on Application 1 and 2 and include a push button functionalty using an ISR and semaphores. When pushed the device dumps data from the light sensor. The LED simulates a heartbeat indicated on a patient monitoring device while the console prints patient vitals and the sensor detectes if the patient is stable (if lux is too high). The LED will toggle every 1.4s, the console willl print a status message every 7s, and the sensor will be read every 300ms with preemptive scheduling.

### Q1: Polling vs. Interrupt
In your own words, why is using an ISR + semaphore to signal the logger task more efficient or more responsive than having the task constantly poll the button status? What problems of polling does this design avoid?

It is more effective to use an ISR and a semaphore than to constantly poll because the CPU doesn't have to waster time or power on checking the signal for the button and can take care of other tasks or stay idle. Plus, the polling delay could result in missing button presses within that delay period. Using the ISR and semaphore eliminate the problem of wasting CPU cycles since the semaphore indicates when we can go inside the ISR and we don't have to worry about including delays, thus not missing any button pushes. 

### Q2: ISR Design
Why must we use special FreeRTOS APIs (functions with FromISR in their name) inside an ISR? What could go wrong if a regular blocking call (e.g. xSemaphoreTake) was called inside an ISR?

We must use FreeRTOS API functions with FromISR inside an ISR because the regular API functions are not safe to call inside an ISR. If a regular blocking class was called inside an ISR, then when the function is called it is waiting for something, but the everything else that was scheduled is blocked while in the ISR. Thus, the CPU will be stuck inside the ISR.


### Q3: Real-Time Behavior
Assume the LightSensorTask is running (e.g. it just started reading the ADC) at the moment the button is pressed. Describe what happens in the system when that interrupt fires. Include the roles of interrupt priority, the xHigherPriorityTaskWoken/portYIELD_FROM_ISR mechanism, and task priorities in determining what code runs next. Does the logger task preempt the sensor task immediately, or does it wait until the sensor task blocks? Why?

The button interrupt has a much higher priority than the light sensor task since it is an interrupt. So, the ISR function runs and inside the ISR sets HigherPriorityTaskWoken to false meaning no high priority task has been awakened yet. The button semaphore is then given/made available. Since the button semaphore is given then now the HigherPriorityTaskWoken is set to true, so when portYIELD_FROM_ISR is called the high priority task is scheduled immediately. In this case the high prioriuty task would be the logger task, and once executed then the light sensor task will resume.

### Q4: Core Affinity
All tasks were pinned to Core 1. If we hadn’t pinned tasks (allowing them to run on either core), what nondeterministic behaviors might occur in this lab when the button is pressed? (Consider that the ISR is handled on a particular core and the unblocked task might run on a different core if not pinned – how could that complicate the sequence?) What benefits did pinning to one core provide for understanding this lab?

If the ISR is handled on core 2 and all the other tasks on core 1, then this could result in jitter of the logger task running and the passing of semaphores. It was beneficial pinning to one core this lab so I could better understand the timing and ordering of when an ISR is called, the passing of semaphores, and preemptions. 

### Q5: Light Sensor Logging
In your implementation, how did you handle the sensor data sharing between the LightSensorTask and the LoggerTask? Did you use any form of mutual exclusion or copying to prevent conflicts? If the logger task runs at a higher priority while the sensor task is in the middle of writing to the buffer, what issues could arise and how could they be mitigated in a more robust design (consider data integrity)?

Inside tlight sensor task, I saved the newest 50 values inside a buffer log. Inside the loggger task, once the button semaphore was taken by the function, I made an array the same size as the buffer log. Once the buffer log mutex was taken, meaning the log wasn't being written to, I copied the data inside to the array. If I didn't use a mutex then I would encounter the problem of the race condition and I wouldn't know if the system allowed the light sensor task to complete writing to the buffer log, or is the logger task used what was currently in the log. I believe this issue could be mitigated by using a mutex since a mutex is only able to used by one function at a time.

### Q6: Task Priorities
If we accidentally assigned the LoggerTask a lower priority (say 1) and the Blink task a higher priority (say 3), describe what would happen when the button is pressed. Would the log still dump immediately? Why or why not? Relate this to the concept of preemptive scheduling and priority inversion (if any).

When the button is pressed, the logger task would have to wait to execute within the delay of the blink task since the blink task would be blocked for the extent of the delay. When the blink task delay is over, it has priority so it will preempt any task that is higher than a priority of 1 until the blink task is blocked by the delay function. 

### Q7: Resource Usage
The button ISR defers a potentially long operation (compressing and printing log data) to a task. Chapter 7 of Mastering FreeRTOS suggests keeping ISRs short. What are the reasons for minimizing work in ISRs in a real-time system? List two reasons and connect them to this lab (hint: think about interrupt nesting, scheduler ticking, or other tasks’ latencies).

It is good to minimize the work in ISRs in a RTS because a long ISR can delay the entire system/increase latency and it can block other high priority tasks. If I did the logger task inside the ISR, then the blink, print, and light sensor tasks would all be blocked and have to wait for the logger functionalty to be done. The sensor acquires vital information in the healthcare context for this application and delaying displaying the light sensor information could be fatal. 

### Q8: Chapter Connections
Identify one concept from the readings (“Mastering the FreeRTOS Kernel” Ch. 7 or the “Practical RT Systems” Ch. 8) that you applied in your solution. Briefly quote or paraphrase the resource and explain how your implementation reflects that concept. For example, you might mention “Using a binary semaphore to synchronize an ISR and a task without polling, as suggested in the text..."

I applied the concept of using the FreeRTOS API functions that have "FromISR" in the ISR function. Inside the textbook it says that ISRs often need to use FreeRTOS API functions, but using those functions can put the system into a blocked state. This is why he use API functions with "FromISR." I ran into an error when I accidentially placed a printf statement inside the ISR for debugging purposes ironically. I was able to see the concept of using "FromISR" API functions inside an ISR. 
