# AMD64 local stream over legacy Winsock ordinals
Run python -B verify.py for replay. Windows ordinal names were read from actual System32 exports using ordinals.py. The independent AMD64 program calls 29 WSOCK32 ordinals and WS2_32 ordinal 10. Only literal 127.0.0.1 is used for the connection. The test checks a 50 ms guest timeout, both nonblocking calls, the read set, ordered binary data in each direction across SD_SEND and EOF, plus rejection paths. No external service, DNS reachability or general socket compatibility claim is made.
## Rejected build
The full verifier must fail on this build. Run python -B rejected.py to check the rejection including the independently recorded missing ordinal exports. No stream success claim for this build.
