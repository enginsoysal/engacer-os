# X36.11 — native unbound transaction lifecycle

Development build e223d07a24d6325f74866855caa52ab415570e8b, boot 9d2a871996a5c6888400dd3cb29de056. Replay with python -B qa/verify.py. 86 independent measurements, 515 mutations rejected. No marker for 1117. The probe checks separate IDs, active, committed, rolled back and expired outcomes, repeated operations and invalidated handles.

Important scope: these are unbound process-local transactions. There is no enlisted registry or filesystem resource in this trial. The terminal state does not establish durable atomic writes. RegCreateKeyTransactedW is still separately unavailable. No claim about application installation or restart.
