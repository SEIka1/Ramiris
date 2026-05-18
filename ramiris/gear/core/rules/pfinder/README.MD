The plugin finder scans plugin roots and discovers `.ramiris-plugin.toml`
manifests.

Manifest discovery is intentionally metadata-only: listing plugins must not load
native plugin libraries. A plugin library is loaded later, when the selected
plugin command is executed. At load time the native descriptor is checked against
the manifest and the host ABI/toolchain constraints.
