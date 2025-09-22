# Keilana Brooks
# EEE 4775: RTS
# Application 2

## Project Description
The goal of Application 2 is to build off on Application 1 and include a (photoresister) sensor-reading task alongside the existing LED blink and serial print tasks. The LED simulates a heartbeat indicated on a patient monitoring device while the console prints patient vitals and the sensor detectes if the patient is stable (if lux is too high). The LED will toggle every 500ms (total period = 1000 ms), the console willl print a status message every 1000ms (1s), and the sensor will be read every 500ms with preemptive scheduling.

### Q1: Task Timing and Jitter
Compare the timing of the LED blink and console print tasks with that of the sensor task. How regular is each task’s period in practice? For the sensor task (using vTaskDelayUntil), do the sensor readings and alert messages occur at consistent intervals (e.g. every 500 ms)? In contrast, do you observe any drift or variation in the LED blink or print intervals over time? Explain why vTaskDelayUntil provides a more stable period for the sensor task, referencing how it calculates the next wake-up tick based on an absolute time reference. What might cause jitter in the LED or print task periods when using vTaskDelay? (Hint: consider the effect of the sensor task running at the moment they are ready to run, and how that might delay them slightly.)

Yes, I noticed that the print tasks from the sensor task print at fixed intervals and so does the LED blinking meanwhile the print tasks from the print vitals task has drifted from its period of 1000ms by 10ms. Using vTaskDelayUntil prevents drifting and allows for a more stable period for tasks because it isn't relative to its last call like vTaskDelay is. The vTaskDelayUntil function uses the previous wake up time and current time to calculate when the next wake up time is, thus making the period fixed. Like I said, there is a drift for the print task using vTaskDelay because at some point the sensor task will need to be executed at the same time the print task is ready to be executed, but since the sensor task has a higher priority, the print task would be put on hold until the sensor task is executed. Due to this delay in the execution of the print task, this is most likely the reason for the drifting of the print task.

### Q2: Priority-Based Preemption
Describe a scenario observed in your running system that demonstrates FreeRTOS’s priority-based preemptive scheduling. For example, what happens if the console print task is about to print (or even mid-way through printing) exactly when the sensor task’s next period arrives? Does the sensor task interrupt the print task immediately, or does it wait? Based on your understanding of FreeRTOS, which task would the scheduler choose to run at a moment when both become Ready, and why? Provide a brief timeline or example (using tick counts or event ordering) to illustrate the preemption. (If you didn’t explicitly catch this in simulation, answer conceptually: assume the print task was running right when the sensor task unblocked – what should happen?)

In that example, since the sensor task has a higher priority and we are using preemptive scheduling than the print task, the sensor task would interrupt the print task immediately. 
Timeline:
500ms: sensor task executed
1000ms: print task and sensor task is scheduled to execute
1000ms: print task is halted, sensor task is executed
1010ms: print task executed

### Q3: Effect of Task Execution Time
In our design, all tasks have small execution times (they do minimal work before blocking again). Suppose the sensor task took significantly longer to execute (for instance, imagine it performed a complex calculation taking, say, 300 ms of CPU time per cycle). How would that affect the lower-priority tasks? Discuss what would happen if the sensor task’s execution time sometimes exceeds its period (i.e., it can’t finish its work before the next 500 ms tick). What symptoms would you expect to see in the system (e.g. missed readings, delayed LED toggles, etc.)? Relate this to real-time scheduling concepts like missed deadlines or CPU utilization from the RTOS theory (Chapters 3 and 6 of the Harder textbook). What options could a system designer consider if the high-priority task started starving lower tasks or missing its schedule (think about reducing workload, adjusting priorities, or using two cores)?

If the sensor task too more time to execute, then that would delay any task that needs to be scheduled before the sensor's task is finished executing because of its high priority. If the sensor task execution sometimes exceeded its period, that would mean it missed its deadline. I wouldn't consider that a hard real-time, but in the context I have chosen it wouldn't be good for the user espescially as other tasks now have to be delayed. I would expect to see missed readings and possibly delayed LED toggels. In this case a system designer has several options. The system designer could optimize the code to run faster, use another scheduling method like time-sliced scheduling, or use another core so the other tasks can run on it.

### Q4: vTaskDelay vs vTaskDelayUntil
Why did we choose vTaskDelayUntil for the sensor task instead of using vTaskDelay in a simple loop? Explain in your own words the difference between these two delay functions in FreeRTOS, and the specific problem that vTaskDelayUntil solves for periodic real-time tasks. Consider what could happen to the sensor sampling timing over many iterations if we used vTaskDelay(500 ms) instead – how might small errors accumulate? Also, for the LED blink task, why is using vTaskDelay acceptable in that context? (Think about the consequences of slight timing drift for a status LED vs. a sensor sampling task.)

We chose vTaskDelayUntil for the sensor task instead of vTaskDelay because using vTaskDelayUntil prevents drifting and allows for a more stable period for tasks since it isn't relative to its last call like vTaskDelay is. The vTaskDelayUntil function uses the previous wake up time and current time to calculate when the next wake up time is, thus making the period fixed. This helps to solve the problem of drifting. Using vTaskDelay instead for the sensor task could have its period drift and eventually lead to starving lower priority tasks resulting in missing readings and delayed LED toggles. The drifting problem would persist because the function call is relative to its last call instead of the actual ticks. Using vTaskDelay for the LED blink task is acceptable because it just represents the patient's heartbeat, meanwhile the sensor task gives us readings that are vital for the patient's health.

### Q5: Thematic Integration Reflection
Relate the functioning of your three tasks to a real-world scenario in one of the thematic contexts (Space Systems, Healthcare, or Hardware Security). Describe an example of what each task could represent. Explain how task priority might reflect the importance of that function in the real system (e.g. why the sensor monitoring is high priority in a medical device).

The LED blink task represents the patients heartbeat, the print task represents the device printing the patient's vitals, and the sensor task detects if the patient's heartbeat goes above 100 bpm and prints whether the heartbeat is within a normal range or not dependent on its readings. I assigned the sensor task with a higher priority since in this case it tells the patient if their heartbeat is too high or not meanwhile the other tasks have a lower priority.

### Q6: Bonus
Design an experiment which causes starvation in the system (e.g., sensor task never gives time to the other tasks). Describe the code you used and the results. Leave the code in your environment but comment it out. Return your code for submission to a working ideal state.

I commented out the delay block for the LED blink task as well as the print statements within that task. I noticed that the sensor task still executed every 500ms and the LED always stayed on, but I observed that the print task tried to execute, but never would. 
