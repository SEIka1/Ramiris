This directory contains the plugin generator module used by the
`ramiris generate-plugin` CLI command.

The generator is responsible for creating plugin boilerplate files from a
requested plugin name, category, language list, command argument schema, and
dependency list. The architecture may change, but generated output should remain
compatible with the public plugin contract documented in `PLUGINS.md`.

Current output is intentionally CMake-first and Ramiris-aware: generated
`CMakeLists.txt` expects the `ramiris_add_plugin` helper to be available from a
parent Ramiris CMake project. A standalone installed SDK package is a separate
future step.
