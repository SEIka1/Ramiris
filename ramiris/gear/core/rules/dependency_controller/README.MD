The dependency controller validates and orders plugin dependencies.

Plugin dependencies use fully qualified ids in the `category/name` form, for
example `language/cpp` or `project-type/console-app`. The controller sorts
dependencies before dependents, reports missing dependencies, and rejects cycles.
