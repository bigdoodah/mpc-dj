# MPC DJ 1.4.2 D1 • Private storage diagnostic

Use a project copy. Back up the existing plug-in and VST/samples outside all scan locations. Install the complete folder from portable with its matching skin. Keep only one copy in VST2 Plugins. Preserve your samples and hidden mapping files. Restart the MPC and open a fresh instance.

Open IMPORT, tap SAMPLES, then INTERNAL. Look for “1.4.2 D1 Internal” above six rows. This text comes from the running binary. A screenshot of that screen is enough for diagnosis. No file names or logs are uploaded.

Each row checks a specific path. User Data is /data/UserData, NVMe is /nvme, Storage is /storage, Akai Internal is /media/az01-internal, SD Card is /sdcard and Media is /media. D counts folders and A counts supported audio files in the top level only. A plus sign indicates the scan stopped at 512 visible entries. “Same as” points to another row for the same directory. “Hidden” counts entries the normal browser filters out, including unsupported files or links outside the folder. “Empty” means no visible entries. “Missing” and “denied” identify unavailable paths or access restrictions.

Tap a populated row to browse. UP at the root returns to the diagnostic list. To roll back, restore the previous folder. As in 1.4.1, old Scratch Takes are dropped on save. Only offline tests have been performed.
