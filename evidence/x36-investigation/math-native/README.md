# X36.11 · CRT math error callbacks

Source e295db837a3e467e57e78c4ce996bb1ab9cee572, development ESP 2ddd2c77594df71bd25e6ed1332736d9. Four QEMU development boots, no observed 1117. No ISO.

[Guest observations](roots/README.md) measured binary64 square roots and three domain error callbacks per process. The handler received actual arguments and could override the result. Tests cover errno and NaN without a handler and when declining. No broader math library claim. 116 altered records or topologies rejected. The hosted X26 loader regression detected 23 compiled mutations. See [Microsoft math error semantics](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/matherr?view=msvc-170).

[Original helpers](vendor/README.md) stopped at msvcrt.dll!_adjust_fdiv on lookup 99. Thunderbird had two identical entry samples in one launch. Both jobs ended with code 2, neither product registered. Another 30 altered records rejected. Replay with python -B roots/verify.py and python -B vendor/verify.py.
