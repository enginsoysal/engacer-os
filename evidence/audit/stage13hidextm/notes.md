The user-mode executable is the unchanged stage13hidclk fixture
caller. The first run failed before driver dispatch due to a missing
observer in the host script. The retry observed EXEC_TIMER_ARMED,
waited 350 ms, and sent an external key. The guest then verified one
callback and logged status zero. The callback debug line is absent
from the collected output, so its absence before the key is not
independent proof of the exact callback time. The outer command
returned 1 after the JSON report without a Python traceback.
