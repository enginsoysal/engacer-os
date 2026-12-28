# Default CRT type_info destructor on i386 and x86-64

Each freshly built freestanding MSI is installed on its own installed disk clone with the development ESP and matching runtime in native.json. There is no ISO. The same probe runs in two distinct processes. It resolves the ABI-specific decorated name and rejects the opposite architecture name. The i386 caller uses thiscall, passing the object in ECX.

The synthetic object models only a vtable pointer, a raw malloc-backed cache pointer and bytes of inline storage. The test checks the live adjacent allocation, object guards and data, and whether a same-size allocation reuses the exact freed address. This is a property of the tested allocator, not a universal CRT guarantee. A second call with an empty slot must leave the new live allocation undisturbed. No virtual call, demangling, comparison or general RTTI support is claimed.

Use python -B verify.py to replay the stored observations and reject changes to allocator outcomes, object bytes, guards, runtime data and CPU topology. For a fresh run use Windows Python 3.12 with msilib, Clang and the source dependencies. Rebuild with fixtures.py and rebuild.py for rti32 and rti64. watch.py expects ../rtti36build.log, ../dev36, the donor snapshot and repository test tools. Raw CPU logs and guest disk images are omitted.
