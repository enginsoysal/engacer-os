# X36.11 — native file scanning and abnormal termination

On 27db4fd843e8ed486531c2d07d90c648de39d3d0 both independent tests rejected text file positions. The mixed-ending fixture also exposed discarded redirected writes on abort. Run python -B rejected-crtstreamGK/rejected.py and python -B rejected-crtstreamPipeGK/rejected.py.

Build 4a9dac9fc954afb5f7f6849b749dd43bc8d746d2, boot 6b56d71e7b8061cf0a5a5b0258f94d1f, repeated the same two MSI challenges. Run python -B files/verify.py and python -B pipes/verify.py. Each compares 44 operations in binary and text modes and checks two separate child aborts. Exit status 3, error stream captured through a file and through a pipe. Each rejected 63 mutations. No 1117 observed. No external error reporting service, browser installation or release certification is claimed.
