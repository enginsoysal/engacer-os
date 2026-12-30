# X36.11 — native process exit through existing handles

Independent QEMU verification on development build 2c098df53895adff88b3a72de5818919, source 47d9e40f97d333a305381d20f0c96b082cf7cdfe, trimmed ESP c4e4e715c4334db89365150207dbbe800659de162da91208e50b0e6164aef16c. No release ISO.

Both ABIs use the kernel process-object and handle checks. No change to OpenProcess permissions. In the two primary guests four parents ran twelve children in total. Four stopped with parent-supplied values, four exited through duplicated self handles, four continued to write after a denied request. PID and exit logs, repeated queries and marker hashes are compared. Errors 5 and 6 measured. The checks rejected 526 changed reports and the regression rejected 2556. Replay verify.py in each kit.

Two separate original setup children still exited 0xffffffff, including 25 nsJSON load failures for Firefox. The outer measurement job does not establish a successful application. No 1117 observed in six boots.

The full MSI run recorded in ../sidfault-native predates this build.
