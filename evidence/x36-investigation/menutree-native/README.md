# X36.11 · Menu tree lifecycle

Developer source 39814322c93584cb2560efde30aec586e0381654. Trimmed ESP SHA-256 195ba6dfb90d215b92f5f85bb63cc2569d4f9faf24ed7b9e4263bfdd05e139a4. See layout.log for kernel identity.

[Independent menu tests](trees) use CreatePopupMenu, IsMenu, AppendMenuW, GetMenuItemCount, GetMenuItemID, EnableMenuItem and DestroyMenu. Reusing the same seeded command ID in separate trees leaves the other state unchanged. Tests query by ID and position, attempt direct and indirect cycles and verify destruction including submenus and stale handles. The two architecture checks rejected 328 modified menu reports. These checks cover menu state only, without drawing or selecting entries. i386 supports a subset of menu flags and a single parent per submenu.

[Display regression](regression). [Original helpers](vendor) each stop before entry at USER32.dll!TrackPopupMenu when launched separately. Run python frontier.py to reproduce 47 absent imports of 165. No end-to-end installation or release ISO.

No indication of storage error 1117 in six boots.
