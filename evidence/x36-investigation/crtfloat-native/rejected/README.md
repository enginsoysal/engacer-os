# Independent AMD64 C math checks

One development-disk boot under QEMU. The synthetic MSI installs a freestanding PE with eight named static imports from api-ms-win-crt-math-l1-1-0.dll. This group does not test a release ISO or supplier application.

The native Windows UCRT reference is collected via ctypes in oracle.py on the host. On Windows AMD64 use python -B oracle.py to compare that runtime against expected.json. cases.h and cases.json retain the same inputs as hexadecimal C literals and unsigned integer JSON fields, respectively. All inputs are passed as IEEE-754 bit patterns, including signed zeros and subnormals. The first 20 rows each store the two signs, the double and float class, frexp mantissa bits and exponent, and the result of copysign with opposite sign. The next 40 rows store pow bits, errno, powf bits and errno, in that order. Both calls start with errno cleared. Results are compared bit by bit, with no numerical tolerance. This strict comparison deliberately includes NaN bits and error observations beyond pure mathematical equality. A difference of one ULP on a finite result is not a general claim of mathematical failure.

Use python -B verify.py for replay. It checks installation, guest CPL3 execution, actual disk report integrity and the full reference. It checks rehashed report mutations, missing runtime identity, a synthetic 1117 and absent CPL3 evidence after strict equality.

## Rejected observation

Run python -B rejected.py for this observation. Strict verify.py must fail on exactly six fields. pow and powf at (-2, 0.5) returned a positive quiet NaN instead of the observed negative one. Both report EDOM. powf at base 2 with exponents -1074, -1075, 128 and -150 produced errno 34 instead of zero, with result bits equal. All other fields matched. The rejection replay independently mutates each field and checks that no change can preserve the rejection signature.
