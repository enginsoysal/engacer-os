__declspec(dllimport) unsigned BundleIdentity(void);

static unsigned call_leaf(void) {
    return BundleIdentity();
}

/* Keep a relocation so the loader can rebase this DLL. */
static unsigned (*volatile invoke_leaf)(void) = call_leaf;

__declspec(dllexport) unsigned ChainIdentity(void) {
    return invoke_leaf();
}
