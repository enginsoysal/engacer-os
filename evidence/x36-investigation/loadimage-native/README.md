# X36.11 · PE bitmaps and icons

Source eb391bb1d3804bd046e6eb5d9b8f5b22a8817cd4, trimmed development ESP 9292f7fb51b1dcb638a64ede31f8662792a0355db91eb02913ddb4c5b4a6137a. The i386 adapter shares DIB decoding and group-icon selection with AMD64 and submits native clipped draw tiles.

[Independent callers](images) loaded RT_BITMAP and RT_GROUP_ICON with RT_ICON in their current executable. Each of four guest processes was checked against 2,049 opaque and 511 transparent pixels, including icon scaling at load and draw time. The borders and retired-handle area stayed unchanged. The controls rejected 316 altered reports, 24 pixel mutations and 17 missing exports. Coverage is limited to the tested DIBs. No external file loading, PNG icons, arbitrary DLL resources or full LoadImageW compatibility is claimed.

[Window routing regression](regression) and [original setup children](vendor) use the same OS. All four supplier requests stop before entry at GDI32.dll!CreateFontIndirectW. Each child lacks 18 of 165 static bindings. No browser installation or ISO acceptance. Run python -B verify.py in each kit.

Across six boots the independent kits rejected 728 report mutations and 24 pixel mutations. No storage error 1117 observed.
