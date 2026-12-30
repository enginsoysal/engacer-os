# X36.11 — native AMD64 format and descriptor contracts

Initial source 5d770fe598ed81a77894273d69ca4ac48ea1c916, development ESP 465544c54ed2315f2363ef26d39555c7c0e69b6db6bcc3072d90829cc0ef28f9. The 7200 host comparisons in tests/m14/crtbench36.py originally missed secure truncation. An early harness error passed an integer for a string in a mixed format and stopped the host test. Corrected the argument selection before collecting results. The independent guest run exposed three differing tail bytes despite correct result codes.

Fixed build f82e7e99038c4aca87a39e47084327338891e113, development ESP fa50806ef19cd00f0ed4f208b0569f65a45eafa40b8a61946d44c4d7c2c24e16. Three QEMU boots across two builds. Run python -B rejected/rejected.py for the failed trial and python -B crt/verify.py and python -B descriptors/verify.py for the two further trials.

Identical MSI retest with byte comparisons against Windows for all 27 selected inputs. Five unsupported cases return errors. Formatting only covers narrow text and integers with no explicit locale. A separate probe covers 47 well-known SID forms, ACL data, owner, group, DACL and limited own-token information. Neither constructing a descriptor nor serializing a SID grants permissions. Domain-relative SIDs are unsupported. No observed 1117. No ISO, installer or full Windows parity claim.
