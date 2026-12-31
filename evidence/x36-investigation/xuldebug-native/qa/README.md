# AMD64 debug strings on the opt-in trace build
Replay with python -B verify.py. Two short and two long strings include high bytes, line breaks and a surrogate pair split over two 128-byte chunks. Checks the complete trace, process, thread, caller last error and real redirected stdout bytes before and after the calls. Does not test an external debugger or a non-tracing profile.
