# X36.11 — native wait and simple callback execution

Independent QEMU development boot 09865dee4e0b072bcd743b5b051108ff. Checked callback context, distinct thread IDs, one-shot automatic reset event, disarm without consuming a signal, rearm, timeout and completion of an active callback. The 185 ms timeout measured 190 ms. 259 mutations rejected, no 1117 observed. One native worker per wait, direct dispatch and separate simple workers. No custom environments or shared pool resource scheduling claimed. Replay with python -B qa/verify.py.
