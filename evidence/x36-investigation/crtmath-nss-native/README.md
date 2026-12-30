# X36.11 — native AMD64 math

Build fee7a056c8e57711ebd2592004d7ed15cdb5975e failed five exp errno comparisons on finite negative inputs that underflowed to zero. Run python -B rejected/rejected.py for the preserved failure. The numeric results alone would have missed this.

Build 71093211f58307e04bbf80c48ed9caf3694e6231, boot c0d6b7dadb89b3b1ad62cf72418188b7, preserves errno in this case. Run python -B qa/verify.py for the independent repeat. Same guest test MSI, 20 imports and 1,280 comparisons. Maximum observed difference 2 ULP, no errno differences, 43 rejected mutations, no 1117 observed. See qa/README.md for exact and tolerance criteria. This is a sample, not an exhaustive floating point conformance test.
