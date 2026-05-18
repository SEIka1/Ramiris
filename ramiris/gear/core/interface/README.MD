Primary public interface for Ramiris plugins.

Layout:

- `plugin.hpp` is a lightweight core include for base types: metadata, value,
  and project_context.
- `metadata.hpp` contains API version constants, categories,
  `plugin_descriptor`, and ABI checks.
- `value.hpp` defines the dynamic value type used by configs and templates.
- `project_context.hpp` stores project generation state.
- `registration.hpp` provides C ABI exports and plugin registration macros.
- `interfaces/` contains `IPlugin` and specialized plugin interfaces, one
  header per interface type.

Dependency rule: `CLI` may depend on this interface, but the plugin/core
interface must not depend on `CLI`.
