# Keilana Brooks
# EEE 4775: RTS
# Application 1

## Project Description
The goal of Application 1 is to have the LED simulate a heartbeat indicated on a patient monitoring device while the console prints patient vitals. The LED will toggle every 250ms (total period = 500 ms = 2Hz) and the console willl print a status message every 10000ms (10s = 1Hz).

### Q1: Vary Priorities
Change the print task’s priority to 2 (higher than blink’s 1). With such short tasks and delays, you may not notice a big difference, but in principle the print task would preempt the blink task if it were ready. Given both tasks spend most time sleeping, the effect is minimal. In later projects with CPU-bound tasks, priority will matter more. Does anything happen to the LED if you increase the delay within the print task? What if you increase the number of characters printed? 

The LED's blinking interval remained the same even though I increaced the priority to 2 and added an additional delay of 500ms to the print task. Keeping the priority at 2, with a delay of 10s I increased the number of characters printed, and the LED's blinking interval remained unchanged. Even with an additional delay of 1000ms, the LED's blinking interval still remained the same.

### Q2: Increase Load
Remove the vTaskDelay in the print task (making it a tight loop printing continuously). Be careful – this will flood the console. But it illustrates a point: if one task never yields, it can starve the other. In this case, the LED might stop blinking on schedule because the print task hogs the CPU. This is a starvation scenario, leading into Project 2. If you try this, reset it back after observing a few lines, to avoid crashing your serial output. Describe the behavior you observed:

Removing the vTaskDelay in the print_task function as expected printed continuously in the console, but the LED was still able to blink at its set interval without any errors. 

### Q3: Thematic Customization
 If you chose the space context, perhaps change the printed message to “Telemetry OK” or similar. In healthcare, print a pseudo heart rate. In security, print sensor status.  Assume you were a developer of one of these applications - might there be some considerations that you would want to take into consideration in how verbose (or not) you want your messages to be? Additionally, explain why this system benefits from having correct functionality at predictable times:

If I was in the healthcare I would want to take into consideration how verbose or not I want my messages to be. In that field I need information to be concise so whoever is using the device can quickly read the information and act accordingly. 

Since the LED blinks in sync with the patient's heartbeat and the device displaying the patient's vitals, this is vital information. The system needs to have correct funtionality and predictablity, because healthcare workers would expect the LED to be blinking in sync with the patient's heartbeat as well as the device displaying the correct vitals. Healthcare workers need the device to funtion correctly and predictably so they can act accordingly with the data/output.

### Q4: Verify Task Period
Identify/Verify the period of each task; you can try to do this via the simulator, or perhaps by printing data to the console, or connect the outputs to the logic analyzer.
a. Describe how you measure the periods:
b. LED blink task period:
c. Print task period:

a. I obtained the current and last tick (and converted both to ms) and subtracted the last tick from the current tick to obtain the period since the last task.
b. LED blink task period: 250ms 
c. Print task period: 10000ms

### Q5: Meet Timing Requirement
Did our system tasks meet the timing requirements? How do you know?
How did you verify it?

Yes, the system met its timing requirements. I can verified this in question 4 since I was able to use the ticks to calculate the period of each task. 

### Q6: Single-Loop
If the LED task had been written in a single-loop with the print (see baseline super-loop code), you might have seen the LED timing disturbed by printing (especially if printing took variable time).
Did you try running the code? Can you cause the LED to miss it's timing requirements? If yes, how? If no, what did you try?

I did run the code, and the LED takes about 10s to complete its full period. I was able to cause the LED to miss its timing requirements by adding in an additional longprint() statement at the end of app_main. 

### Q7: Multitasking
Do you agree or disagree: By using multitasking, we were able to achieve timing determinism for the LED blink. Why or why not?

I agree, because using the xTaskCreate function allowed for us to schedule the blinking of the LED and the printing in the console at a desired time, which we verified that it did correctly. Doing both tasks in a single-loop, as we saw in question 6, made the LED blinking task unpredictable. 