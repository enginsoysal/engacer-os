# X36.11 — native property store and scalar comparisons

Development build 90417826e9c6371961c6812f35c59e94fb0adae0, boot 8741d6a8f3f99be5b6d67a614bf3b3f5. The initial checker compared two different interface types by address. Windows used distinct addresses while Engacer returned one address. See python -B rejected/rejected.py. The original guest mode check also needed the probe entrypoint from the actual PE header.

On build a50c944251a606504c0dfa883d440c5108ec907c, boot be6360ce63f8f2792d6e2de24317c84d, the revised probe compares the IUnknown identity obtained via two routes. All 297 measurements matched including isolated memory stores, replacement and ownership. 515 mutations rejected. No marker for 1117. Replay python -B qa/verify.py. This covers the exercised scalar and string forms only. The store is in memory. No general persistent store or aggregate variant compatibility claim.
