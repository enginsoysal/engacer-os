# Additional libraries seen after UAC.dll loaded

[Independent traces and import inventories](../localui-native/vendor) from development build d78a2417800a1e5477702d7cc43f7541 include UAC.dll for both suppliers, plus nsJSON.dll and AppAssocReg.dll from Firefox. The 78-entry UAC.dll list by itself cannot predict installation success.

Run python -B evidence/x36-investigation/plugin-dependencies/inventory.py at the repository root with the controls header from source 335e51bbd0d7ca79df427d8a045e60b94af5326d. This uses the project host resolver check. The four lists contain 210 rows and 107 distinct library / symbol pairs. [Host output](inventory.log) contains 14 unresolved pairs, including eleven WinINet calls, GlobalReAlloc, IsCharAlphaNumericW and MsgWaitForMultipleObjectsEx.

Only the first failed binding at WININET.dll HttpQueryInfoW is directly observed for nsJSON.dll. Return code 126 identifies an absent module. The inventory does not imply the remaining functions were called. Neither isolated helper exit is attributed to this failure. The [separate original MSI trial](../localui-native/msi) reports code 2 and did not record this binding error.
