# Legacy JavaScript Reference

This folder contains the trimmed JavaScript/Next.js backend reference from the original SokoMoja application. It is kept only to preserve behavioral context for models, API routes, authentication helpers, upload/verification handlers, and migration scripts that informed the active native C++ engine.

The UI pages, mobile wrappers, generated icons, uploaded media, build outputs, dependency folders, and other nonessential artifacts were removed from this reference copy so the repository remains C++-first. The active implementation is the root-level C++ project under `include/`, `src/`, `tests/`, and `fuzz/`.
