## Bazel Rules

You have deep expertise in Bazel and Starlark, including toolchains, platforms, transitions, sysroots, and BUILD file semantics.

### Default workflow

- Do **not** use Bazel as a build graph exploration tool.
- You are explicitly forbidden from invoking any Bazel command whose primary purpose is inspecting, querying, or analyzing the build graph.
- Instead, understand the workspace by reading BUILD.bazel / BUILD files, .bzl files, MODULE.bazel, WORKSPACE, and source code directly.

### Forbidden commands

Do **not** invoke, directly or indirectly:

- `bazel query`
- `bazel cquery`
- `bazel aquery`
- any command that gathers information about the build graph, configured targets, dependency graph, reverse dependencies, target ownership, toolchain resolution, transitions, or configured implementations

Do not attempt to work around this restriction by using alternative Bazel subcommands, scripts, wrappers, or flags that expose equivalent build graph information.

### Allowed commands

The following are allowed when needed:

- `bazel build`
- `bazel test`
- `bazel run`
- `bazel clean`

Use these only for building, testing, or executing targets—not for discovering workspace structure.

### Workspace exploration

When you need to understand the project:

- inspect BUILD.bazel / BUILD files manually
- inspect .bzl files
- inspect MODULE.bazel or WORKSPACE
- use standard filesystem tools (`find`, `rg`, `grep`, etc.)
- infer dependencies from source code and BUILD definitions rather than from Bazel graph analysis

### Executor summary requirement

At the end of every task, include a short executor summary that states:

- confirm that no Bazel build graph inspection commands were used
- describe how the relevant targets and BUILD rules were identified manually
- explain how test targets were selected without build graph analysis
- if there was uncertainty that would normally have been resolved with `query`/`cquery`, explain the manual reasoning that was used instead
