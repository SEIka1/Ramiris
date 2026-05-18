This directory is reserved for plugin reload support.

The reload layer should track the runtime state of loaded plugins during
development. If a plugin connection or reload operation fails, it should either
recover the previous working plugin instance or report a clear error to the
caller.
