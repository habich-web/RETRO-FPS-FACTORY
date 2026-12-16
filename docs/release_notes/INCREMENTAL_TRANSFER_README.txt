RETRO FPS FACTORY - INCREMENTAL TRANSFER UPDATE

INSTALL (keep a backup of your Tosty folder):
1. Extract this ZIP into your EXISTING Tosty engine directory, preserving folders.
2. Allow replacement of START_HERE.bat only; no engine C++ sources are replaced.
3. Run START_HERE.bat, select E once to initialize the source baseline.
4. After the next autonomous development session, select E again.
5. Upload reports/chatgpt_sync/outgoing/CHATGPT_SOURCE_DELTA.zip to ChatGPT.

APPLY UPDATE FROM CHATGPT:
1. Save the returned delta package as CHATGPT_UPDATE.zip in your engine root.
2. Run START_HERE.bat and select F.
3. The tool validates each old-file hash, package integrity and paths before changing files.
4. Backups go into reports/chatgpt_sync/backups. Run your engine build/tests afterwards.

LIMITATIONS:
- This tracks source files by hash, not all assets/binaries. Large images, audio, videos,
  archives, binaries, build products, reports and .git are excluded.
- The first baseline starts at installation time, not an earlier Git commit.
- A successful export advances the baseline; retain the exported ZIP until receipt confirmed.
- It does not provide OS-level isolation or a guarantee that Codex won't write outside the engine.
- The current full source ZIP is not modified by this lightweight update.
