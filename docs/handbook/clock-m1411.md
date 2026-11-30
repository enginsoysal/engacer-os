# Clock in Engacer OS M14.11

Open **Clock** from Start. The app has four views. A timer or alarm
can show a desktop message with the Clock window closed.

## World clock

Select **World clock**, then use **Change time zone** to cycle between UTC,
UTC −05:00, UTC +01:00 and UTC +08:00. These are fixed offsets. Adjust for
daylight-saving time when comparing the display with local civil time.
If the hardware clock is unavailable, the app displays a message.

![M14.11 World clock showing the time zone control](images/m1411/clock-world.png)

![World clock after changing the offset](images/m1411/clock-time-zone-changed.png)

## Timer

Select **Timer**, change the duration with **−1 min** or **+1 min**, and
choose **Start timer**. Use **Cancel timer** to stop the countdown. Closing
the Clock window leaves the timer running. Restarting cancels it.

![M14.11 Timer showing duration, start and cancel controls](images/m1411/clock-timer.png)

The one-minute example below was started, cancelled and started again.
After the Clock window closed, the timer posted its completion message
on the desktop.

![M14.11 timer counting down](images/m1411/clock-timer-running.png)

![Timer stopped with Cancel timer](images/m1411/clock-timer-cancelled.png)

![Desktop completion message after the Clock window closes](images/m1411/clock-timer-completion.png)

## Stopwatch

Select **Stopwatch**, choose **Start**, and use **Pause** to hold the elapsed
time. Select **Start** again to continue or **Reset** to clear the elapsed
time. The display updates in whole seconds.

![M14.11 Stopwatch showing its start and reset controls](images/m1411/clock-stopwatch.png)

![Stopwatch running with the Pause control available](images/m1411/clock-watch-running.png)

![Stopwatch paused at its elapsed time](images/m1411/clock-watch-paused.png)

![Stopwatch after Reset](images/m1411/clock-watch-reset.png)

## Alarm

Select **Alarm**. Set a time in UTC with **Hour +1** and **Minute +1**,
then choose **Turn alarm on**. The app posts a desktop message at the set
time during the current session. It does not play an alarm sound.
To cancel it, choose **Turn alarm off**.

![M14.11 Alarm showing time and enable controls](images/m1411/clock-alarm.png)

![Alarm turned on with its new configured time](images/m1411/clock-alarm-enabled.png)

![Alarm turned off](images/m1411/clock-alarm-disabled.png)

The QEMU guest was started with its UTC clock just before midnight to
verify delivery. The 00:00 alarm was enabled and the Clock window closed.
The desktop posted the daily alarm message at the scheduled minute.

![The 00:00 UTC alarm enabled](images/m1411/clock-midnight-alarm-armed.png)

![Daily alarm notification appears on the desktop with Clock closed](images/m1411/clock-daily-alarm-notice.png)

[App gallery](gallery-m1411.md) · [Tray guide](tray-m1212.md)
