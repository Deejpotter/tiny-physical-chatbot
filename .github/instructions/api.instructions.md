---
name: External API and Protocol Usage
description: Rules for using third-party module APIs and serial protocol wrappers
applyTo: "src/**/*.cpp,src/**/*.h,docs/references.md"
---
# API Instructions

- Use official APIs from `DFRobotDFPlayerMini` rather than hand-crafting serial packets.
- Verify API semantics against library header/source before changing command style.
- Keep error handling mapped to library constants (for example `FileMismatch = 6`).
- Log both command intent and returned DFPlayer events so runtime behavior is explainable.
- For ambiguous API behavior, cite official docs or source references in comments/docs.
