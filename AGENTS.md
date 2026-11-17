<!-- GENERATED FILE: Do not edit manually. Run ./mib update-agents to regenerate. -->

<!-- Begin include: CLAUDE.md -->
# AI instructions

## Malterlib Framework Documentation

**For comprehensive framework documentation, coding standards, and module references, see:**
@Malterlib/Core/CLAUDE.md  (see below)

The Core module documentation serves as the central reference point for:
- Complete framework overview and architecture
- Build system usage and commands
- Coding standards and naming conventions
- Development workflow guidelines
- Links to all module-specific CLAUDE.md files

## Repository-Specific Information

Git worktrees are supported by `mib`, but avoid them for agent-driven workflows in this repository. The codebase is organized as sub-repositories under `Malterlib/`, so agent edits often land inside those sub-repositories and later sync or publish steps from the top-level worktree will not behave correctly. Detached `HEAD` checkouts are also unsupported for bootstrap and `./mib update-repos`, because sub-repositories are synchronized against named branches.

### Directory Structure
- `Malterlib/` - Malterlib framework modules
- `External/` - Third-party dependencies
- `BuildSystem/` - Build system configuration
- `./mib` - Main build command

### Quick Start
```bash
# Setup (macOS only)
./mib setup

# Get help
./mib --help
```
<!-- Begin include: Malterlib/Core/CLAUDE.md -->
# CLAUDE.md - Malterlib Framework and Core Module

This file provides comprehensive guidance to Claude Code (claude.ai/code) when working with the Malterlib framework. Since the Core module is the foundation of the entire Malterlib framework, this document contains both general framework guidelines and Core module-specific information.

## Malterlib Framework Overview

Malterlib is a comprehensive C++ framework and build system that provides cross-platform development tools, libraries, and applications. The project uses a custom build system called MTool/mib (Malterlib Build) with its own DSL for describing build configurations.

## Build System

### Core Build Tool
- **mib** - The main build command located at `./mib` (shell script wrapper)
- Uses custom `.MHeader`, `.MTarget`, `.MBuildSystem`, `.MRepo` files for configuration
- Supports multiple platforms: macOS, Windows, Linux
- Supports multiple architectures: arm64, x86, x86

### Shell Setup

Before running any commands, enable pipefail so that piped commands propagate failure exit codes correctly:

```bash
set -o pipefail
```

Without this, piping output through `tail`, `head`, etc. will hide non-zero exit codes from the original command.

### Searching the Code

Search with ripgrep: the Grep and Glob tools, or `rg` in the shell. It skips `.git`, build output and the directories
in `.rgignore` (`ImportCache`, `IC`), and still searches the sub-repositories. Don't run `grep -r`, `find` or similar
over the checkout: they walk all of that, which is slow. When you need ignored files, name the path, or run
`rg --no-ignore` on that path only.

### Common Build Commands

```bash
# Generate build system for a workspace
./mib generate [WorkspaceName]

# Generate and build a workspace
MalterlibBuildShowProgress=false ./mib build WorkspaceName [Platform] [Architecture] [Configuration]
# Example: ./mib build Tests

# Generate and build one or more targets within a workspace, in one build (several targets are comma separated)
MalterlibBuildShowProgress=false ./mib build-target WorkspaceName TargetName[,TargetName...] [Platform] [Architecture] [Configuration]
# Example: ./mib build-target Tests Com_Test_Malterlib_Container,Com_Test_Malterlib_String

# Generate, build and run tests
MalterlibBuildShowProgress=false ./mib test

# Update repositories
./mib update-repos

# Get repository status
./mib status

# Regenerate AGENTS.md from CLAUDE.md and its Markdown includes
./mib update-agents

# Setup prerequisites (macOS only)
./mib setup

# Run git commands across all repositories
./mib git [GitCommand] [Parameters]

# Checkout a branch across all repositories
./mib branch [BranchName]

# Push changes across all repositories
./mib push

# Run a specific test
/opt/Deploy/Tests/RunAllTests --paths '["Path/To/Test", "Path/To/Test2", "Path/To/Test*"]' # macOS
/Deploy/Tests/RunAllTests --paths '["Path/To/Test", "Path/To/Test2", "Path/To/Test*"]' # Linux
/c/Tests/RunAllTests --paths '["Path/To/Test", "Path/To/Test2", "Path/To/Test*"]' # Windows

# Run tests without quiet output
/opt/Deploy/Tests/RunAllTests --no-quiet

# Get help for mib commands
./mib --help
./mib --help [CommandName]  # Detailed help for specific command
```

Remember to use MalterlibBuildShowProgress=false when building so you don't get overwhelmed with uncessary output.

Never invoke `ninja` directly, and never run two builds of the same configuration at the same time. Only one build may run in a configuration's build directory at once: ninja locks the build directory for the whole build and refuses to start while another ninja holds it, because two ninja processes in one build directory corrupt its build and dependency logs and the recovery then rebuilds everything. To build several targets, pass them comma separated to one `./mib build-target` command instead of starting parallel builds.

To change the platform to target edit BuildSystem/Default/UserSettings.MSettings and change (and uncomment if needed) SingleArchitecture, SingleConfiguration, SinglePlatform

### Build Configurations
- **Debug** - Debug build with assertions and debug symbols
- **Release** - Optimized release build
- **Release (Tests)** - Release build with test support

### Build Platforms
- **Windows** - Buildable on Windows host
- **macOS** - Buildable on macOS host
- **Linux** - Buildable on macOS host

### Build Configurations
- **arm64** - Supported on macOS, Linux and Windows
- **x64** - Supported on macOS, Linux and Windows
- **x86** - Only supported on Linux

## Framework Architecture

### Module Organization
The codebase is organized into modules under the `Malterlib/` directory. Each module may contain its own CLAUDE.md file with module-specific guidance - see the [Related Module Documentation](#related-module-documentation) section below for links.

### External Dependencies
Located in `External/` directory:
- boost
- CMake
- curl
- libarchive
- LLVM
- MariaDB connector
- MongoDB drivers
- nginx
- Node.js
- Qt
- SQLite
- zlib

### Build System Files
- **.MBuildSystem** - Root build system configuration
- **.MHeader** - Module header files defining targets and properties
- **.MTarget** - Target definitions
- **.MRepo** - Repository configuration
- **.MSettings** - Settings files

## Development Workflow

### Adding New Code
1. Place code in appropriate module directory under `Malterlib/`
2. Update or create `.MHeader` files to include new targets
3. Generate and build with `MalterlibBuildShowProgress=false ./mib build [workspace]`

### Running Tests

Always read `Malterlib/Test/CLAUDE.md` before writing or modifying tests in any module.

1. Build and run tests: `./mib test`
2. To run specific tests: `/opt/Deploy/Tests/RunAllTests --paths '["Module/Test/Name"]'`
3. Build and run specific tests: `./mib test --paths '["Module/Test/Name"]'`
4. **Checking test results**: Test success is determined solely by exit code 0. Do not try to grep or parse the test output for PASS/FAIL strings — the Bash tool already reports the exit code directly. If the command exits with 0, all tests passed.

### Repository Management
- Check status: `./mib status`
- Update all repos: `./mib update-repos`
- Format, validate and tidy the sources: see [Formatting, Validation and Tidy](#formatting-validation-and-tidy)
- `mib` supports git worktrees, but avoid them for agent-driven workflows in this repository. Many changes land inside the `Malterlib/*` sub-repositories, and syncing those changes back from the top-level worktree does not behave correctly.
- Keep the main repository on a named branch when bootstrapping or running `./mib update-repos`. Detached `HEAD` checkouts are intentionally unsupported because sub-repositories are synchronized against the main branch.
- The system uses git LFS for binary dependencies - ensure it's installed
- Many directories under `Malterlib/` are separate Git repositories. When checking status or searching history, run Git commands inside the relevant subdirectory (`Malterlib/Concurrency`, `Malterlib/Cloud`, etc.) or use the helper scripts (`./mib git ...`) that fan out across sub-repos.

### Formatting, Validation and Tidy
The repositories that set `Repository.Format` are formatted by the Malterlib code formatter: their `.editorconfig` files
opt files in with `malterlib_format` and set `max_line_length`. Every commit in them runs `Validate --staged` from the
pre-commit hook, which refuses a commit whose added or changed lines are not formatted or are too long.

- `./mib format` formats every opted-in file in place. Run it after editing and before committing, and commit what it
  changes with your change. `--check` reports instead of writing and `--diff` prints the patches.
- `./mib validate` reports without writing: the formatting of the opted-in files, and the line length of every other text
  file with a `max_line_length`, such as scripts, workflows and Markdown, which `format` leaves alone. Run it before
  reporting work done; `--staged` checks what the hook checks, and `--base <Ref>` the committed changes of a branch.
- A line `format` cannot fix, such as a long string or comment, is reported by both; split it by hand.
- `./mib tidy` runs the clang-tidy checks the `.clang-tidy` files enable over every repository that sets
  `Repository.Tidy {Enabled: true}`, where `IncludeFiles` and `ExcludeFiles` wildcards, relative to the repository, narrow
  its files. It needs a generated build system, since it uses the compile commands of the targets. A full run is slow
  and repeating it checks everything again, so check your changes with `--staged` or `--base <Ref>`, which take the
  changed files and the sources that include them, and run it in full only when that is what is needed. `--fix` applies
  the fixes offered.
- A build runs the same checks in each compile, through the plugin in the Malterlib clang, so `./mib tidy` is mostly for
  `--fix` and for configurations that are not built. `MalterlibTidyInBuild false` in the user settings turns that off. CI
  builds the Tests workspace, and runs `./mib tidy` for Linux arm64 Debug over every workspace.

Fix what the hook reports instead of committing with `--no-verify`.

### Sub-Repositories
A checkout is a tree of Git repositories that `mib` manages: the root, which is Malterlib itself or a product built on it,
and the sub-repositories in `Malterlib/*`, `External/*` and `Binaries/*`, plus whatever a product adds. Run Git in the
repository that owns the files (`git -C Malterlib/Concurrency log`), or `./mib git ...` to run it in all of them.

A parent pins each sub-repository to a commit in a committed `.MRepo` file. The root's `Malterlib.MRepo` pins
`Malterlib/Core`, which pins the other `Malterlib/*` modules in `Malterlib/Core/Malterlib.MRepo`, and a module pins the
external repositories it uses in its own `External.MRepo`, as `Malterlib/Tool/External.MRepo` pins `External/ninja`.
Beside each is a gitignored `.MRepoState` with the commit mib last saw checked out, which is how `./mib update-repos`
tells which side moved:

- A sub-repository's HEAD moved (you committed in it): mib writes the new HEAD into the parent's `.MRepo`, which then
  shows as modified in the parent. `./mib status` does this too, and lists what needs committing or pushing in every
  repository.
- The pin moved (a checkout, pull or rebase in the parent): the sub-repository has to follow. mib does that by itself
  only when it creates the sub-repository's branch or the branch is already at the pin. Otherwise it stops with a
  recommended action per sub-repository (reset, rebase, leave or manual) and the `--reconcile` commands that apply them.

### Reconciling Sub-Repositories
Reconcile each repository mib lists on its own, never with a `*` wildcard, and research each one to choose its action;
mib's recommendation is a starting point, not the answer. `update-repos` has no pretend mode, so these checks are the only
preview. mib prints each repository as `<action> recommended for <from> -> <pin>`, prefixed with
`Branch switch to '<branch>':` when the branch changes too.

- Reset moves the branch to the pin and drops what is not in it; without a branch switch it is a `git reset --hard`.
- Rebase replays the branch's own commits on the pin.
- Leave keeps the repository as it is, and its HEAD becomes the parent's new pin.

1. `git -C <repo> fetch`, so the remote-tracking branches are current.
2. `git -C <repo> log --oneline <pin>..<from>` and `git -C <repo> log --oneline <from>..<pin>` show what each side has
   that the other lacks, and `git -C <repo> log --oneline <from> --not --remotes <pin>` the commits that exist only
   locally: on no remote and not in the pin. Reset drops those.
3. `git -C <repo> status --porcelain` shows uncommitted changes, which a reset without a branch switch drops. With a
   branch switch, mib stashes them under the branch it leaves.
4. Decide from what the commits are: reset when the local side has nothing that isn't on a remote or in the pin, rebase
   when its own commits belong on top of the pin, leave when its HEAD is what the parent should pin. Apply the actions
   per repository, naming them as mib does: `./mib update-repos '--reconcile=Malterlib/Core:reset,External/ninja:rebase'`.

When it is unclear which action keeps the right work, report what each side has with mib's recommendation and let the
user choose.

mib reports `Branch switch to '<branch>' refused` to preserve a manually checked out branch or detached HEAD.
Ask the user before switching a sub-repository you didn't check out yourself. To use the current checkout, pass
`--skip-update` (`Malterlib_SkipUpdate=true` for `./mib build` and `./mib build-target`). To switch, check out the
expected branch by hand or run `./mib update-repos '--reconcile-checkout=<repo>:switch'`. If mib recommends reconciliation,
use the steps above to compare the expected branch's tip (`<from>`) with the pin in the parent's `.MRepo` (`<pin>`).
Pass any chosen `--reconcile` action in the same command.

### What Happens on Checkout
mib installs a `post-checkout` hook in the root that runs `./mib update-repos` after `git checkout` or `git switch`
there, so the sub-repositories follow the root's branch:

- With the root on its default branch, each sub-repository goes to its own default branch.
- With the root on any other branch, every sub-repository goes to a branch of the same name. An existing branch is
  checked out; a missing one is created at the commit pinned in the `.MRepo`.
- Uncommitted changes in a sub-repository that switches branch are stashed as `mib-branch-switch:<repo>:<branch>:<id>`,
  named for the branch it leaves, and popped when that repository switches back to that branch; they don't follow to
  the new one. Stashes for branches nobody returns to stay behind. Leave
  them, and ask the user before dropping one.

All of this is expected. Mention a stash in your summary, but don't treat the switch as a problem to review or undo, and
don't avoid the hook by building commits with Git plumbing or by disabling hooks: the hook keeps the sub-repositories in
step at every branch switch, where syncing by hand leaves them to be reconciled later without a view of what is in them.
To read another branch without switching every repository, use `git show <branch>:<path>`, `git log <branch>` or
`git diff <branch>` rather than checking it out.

The hook does nothing during a rebase, merge or cherry-pick, on a detached HEAD, or when mib itself is doing the
checkout. `git pull` and `git merge` have no such hook, so after pulling, merging or rebasing the root, run
`./mib update-repos`.

### Creating and Switching Branches
- `./mib branch <name>` switches the root to `<name>`, creating it from the current commit if it doesn't exist, then
  updates the sub-repositories as above. Use it to switch between branches, and to start a new branch from a clean
  tree, typically the default branch. Uncommitted changes, in the root as well, are stashed under the branch you leave
  and restored when you `./mib branch` back to it. New sub-repository branches start at the pins in the root's last
  commit, so sub-repository commits not yet pinned in a root commit stay on the old branch.
- `./mib unbranch` does the same back to the default branches: `master` in the root, and each sub-repository's own
  default branch, such as `master`, or `malterlib` in the forks of third-party repositories.
- `./mib branch -f <name>` runs `git checkout -B <name>` in the root and every sub-repository, keeping each one's current
  commit and uncommitted changes, and runs no update. Use it to copy the current branch, with everything in progress,
  to a new name: a feature branch when you already started changing files on the default branch or another feature's
  branch, a new branch that splits work off the current one, or a backup before rewriting history.
- `./mib unbranch -f` is the same copy onto each repository's own default branch, for work in progress on a feature
  branch that belongs on the default branches instead.

`-f` moves a branch that already exists to the current commit, even backwards, in every repository, so preview it with
`-p` (pretend) first. `-n <wildcard>` limits it to matching repositories, and `-n '<Wildcard>,<Wildcard>'` to those that
match any of several. `status`, `list-repos`, `git`, `repo-run`, `push`, `list-commits`, `cleanup-branches`,
`cleanup-tags`, `format`, `validate`, `tidy`, `release-package` and `check-license` take the same `-n`.

A branch stacked on another branch that hasn't landed yet has that branch as its base: `./mib base <Branch>` sets it for
the root's current branch, `./mib base` shows it and `./mib base --clear` removes it. `./mib branch <Name> --base-branch
<Branch>` creates a branch with its base. `repo-commit`, `status` and `list-commits` then compare with the base rather
than the default branch; see Base Branches in `../BuildSystem/CLAUDE.md`.

### Committing and Pushing Sub-Repository Changes
Commit in the sub-repository first, then record the new pins: `./mib repo-commit` commits every changed `.MRepo` up the
chain (a `Malterlib/String` commit changes `Malterlib/Core/Malterlib.MRepo`, and that commit changes the root's
`Malterlib.MRepo`) with `Update repositories` messages that list the sub-repository commits, and refreshes those commits
after sub-repository commits are rewritten. Use it instead of editing or committing `.MRepo` files by hand.
`./mib repo-commit --skip-ci` adds `[skip ci]` to the messages, for pushes that should not start CI.

`./mib push` pushes only the repositories whose branch differs from origin's default branch, deepest first, so a pushed
pin never names a commit others can't fetch. `./mib push -p` (pretend) lists the `git push` commands it would run, group
by group, without pushing, including which repositories get a new branch on origin; check it before pushing.

### Commit Messages
A commit message tells a reader of the history what the commit changes and why. It is read as plain text, in `git log`
and in terminals, so write it to read well unrendered.

- The subject is one line of at most 190 characters that says what the commit does, in imperative prose: `Validate a
  Perforce root in mib validate`. No trailing period and no prefixes such as `Fix:` or a module name.
- A blank line follows, then the body, with its lines filled to 100 columns: rewrap a narrower body too. A small change
  that the subject describes fully needs no body.
- Start the body with what was wrong or missing, then say what the commit does about it, with the reasons a reader needs
  to see why it works this way. An addition, such as a feature, an option, an API or a test, starts with what it adds and
  what it is for, naming its caller where there is one. Where a change shows no symptom, as a refactor, state what was
  there before instead. Don't invent a problem or a reason.
- Keep what changes an outcome a user or maintainer sees: the behavior, an error, a refusal, a different result. Leave
  how the code gets there, and the edge cases it handles, to its comments and tests, which stay next to the behavior.
- Match the length to the change: a small fix takes a few lines, and only a large change needs several paragraphs.
  Mention the tests only when they are what a reader needs to know.
- Write short paragraphs with one subject each, and a list for parallel items such as cases, errors or options. Start a
  list item with `* ` and indent its wrapped lines by two spaces, so the list reads as plain text. Backticks around a
  name or code are fine; use no other Markdown.
- Name a file or function where it helps a reader find the change, as a new shared helper, and the public functions
  of a commit whose point is a new API, not to list what the commit touched.
- A commit that is one part of a change across repositories describes its own diff, and names the change it serves where
  that is its reason.
- Add no `Co-Authored-By` or `Claude-Session` trailer for an AI assistant that wrote the commit or helped with it. The
  trailers of upstream contributors in an `External` fork stay, as the next item says.
- In an `External` fork, a patch's subject may follow the conventions of its upstream, such as a `component:` prefix,
  and its body follows these. Keep the trailers of upstream contributors, such as `Signed-off-by` and `Co-Authored-By`,
  and git's form of a revert. A commit cherry-picked from upstream keeps its upstream message.
- When folding a fix into a commit, update its message only when what the commit does changed.

For example:

```
Give string compares a signed result wider than the characters, whatever their type

Only ch8, ch16 and ch32 got a signed, wider result, so a compare of char8_t, of char16_t on Windows
or of wchar_t elsewhere could report less as greater: fg_StrCmp(u"abc", u"abd") was 0xFFFE on
Windows. The result is now a signed integer twice the size of the larger character type.
```

### Working with Workspaces
Workspaces are collections of build targets. Common workspaces include:
- **Tests** - All test targets
- **MTool** - Build system tools
- **Malterlib_[Module]** - Specific module workspaces
- **Apps_Malterlib_[Module]** - Application workspaces

Generate a workspace before building: `./mib generate [WorkspaceName]`

### Several Generated Build Systems
`./mib generate`, `./mib build` and `./mib build-target` take `--output-directory <Dir>`, the generated build system
to use, which is `BuildSystem/Default` unless it is given. Each build system has its own `UserSettings.MSettings`,
`SharedBuildSettings.sh`, compiled files and configurations. A build system that has not been generated yet is
generated for Ninja by the first build in it.

A build that finds another build of the same configuration running is refused, so that agents notice. `--wait-for-lock`
(or `MalterlibBuildLockWait=true`) waits for it instead, and `--lock-timeout <Seconds>` (or `MalterlibBuildLockTimeout`)
waits at most that long. Ninja reports the build it waits for or refuses from the `.ninja_build_lock.owner` file beside its
lock.

- Builds that another build runs, such as of host tools, always wait. A build that would run a build in its own build
  directory, or nest builds more than 8 deep, stops instead (`NINJA_BUILD_LOCK_CHAIN`).
- Generations of one build system lock `.mib_generate_lock` in its output directory. `./mib generate` refuses while
  another generation runs, unless it is given `--wait-for-lock` or `--lock-timeout`; the generation that a build runs
  always waits.
- Commands that update repositories wait for each other through `BuildSystem/.mib_repositories_lock`.
- Ninja and the build scripts only wait with an MTool of `MToolVersion` 6 or later (`MalterlibBuildLocking`): the
  bootstrap MTool that generates the build system decides, so that older bootstrap binaries still build.

### Host Tools
Tools that builds run on the build host, such as the shader compiler of Render, are built by their own build system,
`BuildSystem/HostTools`, for the host platform and architecture in Release without link time code generation, with
reproducible builds and the same branch and version in their defines and version information for every branch and
version (`MalterlibFixedVersionDefines`), so that they are not rebuilt when those change. It deploys them to
`BuildSystem/HostTools/Binaries`, where every build runs them from whatever configuration its `UserSettings.MSettings`
builds, so a tool can be built in Debug to debug it.

- A module adds the target of a tool to `MalterlibHostTools`.
- Tools are built in groups, such as the tools that use the same imports. A module defines a `Tool` target for a group
  with `Property.HostToolsTargets` set to the targets of its tools and `Property.HostToolsOutputs` to the files they deploy.
  In every build it generates `BuildSystem/HostTools` and runs
  `./mib build-target --output-directory BuildSystem/HostTools HostTools <Targets>`, which is a no-op when nothing has
  changed, and ninja reruns what uses a tool only when the tool changed.
- The build that runs the host tools generates them with an environment of their own: ninja replaces the environment
  of the build for that command (`CommandLine_Environment`) with the variables of
  `MalterlibHostToolsCopiedEnvironmentVariables`, copied from its own environment, so that settings meant for the build
  that runs them stay out, and `BuildSystem/HostTools` does not generate itself. Ninjas before MToolVersion 6, and the
  Visual Studio and Xcode generators, cannot replace the environment of a command, so the command unsets the other
  exported variables itself. A compiler given in the environment (`PlatformToolsetCompiler`) is copied, so a build whose
  only compiler is that one, as the training build of the LLVM distribution, builds its host tools with it.
- With `MalterlibHostToolsDebugDirectory` set, the builds of host tools log their output, with every command ninja runs, to
  `HostTools.log` in that directory, and fail when they leave out a file of `HostToolsOutputs`. CI sets it with
  `MalterlibDebugHostTools`, to its artifacts.
- Targets that run a tool depend on the target of its group and have the file of the tool among their inputs.
- The groups build one at a time, in the ninja pool `HostToolsPool`, since they share one build directory.
- Cross compiled builds run the tools of the host, so the targets of host tools only exist in that build system
  (`MalterlibHostToolsBuildSystem`), as do the imports that only they use.
- The build system of host tools only generates the `HostTools` workspace. `MalterlibGenerateWorkspaces` in the
  `UserSettings.MSettings` of a build system sets which workspaces it generates.
- The tests of the Tool module build and run a test host tool, `TestHostTool`, so every `Tests` build with the Tool
  module builds the host tools from inside ninja.

### Import Caches
What CMake configures for an `%Import` is cached in the `ImportCache` directory of the module and committed, so that
builds do not run CMake. `MalterlibGenerateImportCaches true` in the `UserSettings.MSettings` of a build system makes
`./mib generate --output-directory <Dir>` generate them for every platform, architecture and configuration that the
host can: macOS and Linux on macOS, Windows on Windows. Do it in each build system with imports, including
`BuildSystem/HostTools`, commit the caches and remove the setting. Builds are refused while it is set.

## Code Standards

### Declarations and Implementations

- `.h` files contain declarations and type definitions only. Never put function implementations
  directly in `.h` files, including member functions, templates, and inline or `constexpr` functions.
  This keeps the interface overview compact and discoverable.
- `.hpp` files contain implementations that need to be included, such as template and inline function
  implementations. Keep their declarations in `.h` files.
- `.cpp` files contain all other implementations.

### Formatting Rules

#### Indentation
- Use 1 tab character for indentation (tab width = 4 columns)
- Do not expand tabs to spaces
- Tabs are preferred for easier navigation
- **All files in `Malterlib/` use tabs** - when editing, always assume that the file has tabs, unless you know different
- Files in `External/` (third-party code) may use different conventions - check the specific file

#### Line Length
- Maximum 190 columns
- Designed to fit on screens down to 1280x720 resolution
- Allows side-by-side code viewing on wider screens

#### Whitespace and Operators
- Most operators have spaces before and after (except `.`, `->`, `*`)
- Comma operator has a space after, but not before
- Example: `int a = b * c;`

#### Braces and Blocks
- Opening brace `{` starts on a new line under the associated keyword
- Closing brace `}` is at the same indent level as the start
- Single statements do not require braces
- Space between keyword and parenthesis
- Use `struct`, not `class`, for Malterlib types. Do not add a leading `public:` section just to expose the default interface. Only use `class` when editing third-party code or when an external API requires that exact spelling.

#### Class Layout
- Sections come in the order public, protected, private. Write each access label once: no label that repeats the access already in effect, like `public:` after the public members a struct starts with, or a second `private:` after a private section.
- Within a section, members come in this order: types (nested classes, enums, aliases), constructors and the destructor, other functions (also operators), constants, variables (static and non-static data members).
- Constants are the static members that are `constexpr`, those declared `const` without their value whose definition is `constexpr` or isn't in the translation unit, and the enumerators a using declaration brings in, `using EKind::EKind_First;` and `using enum EKind;`. A static member declared `const` whose definition isn't `constexpr` is a variable. In a class template only the declaration in the class decides, and a static member declared `const` without its value isn't ordered.
- A friend declaration that only declares, `friend struct CExample;` or `friend void fg_Run();`, comes first in the private section, before its types, or first in the protected section when a class has protected members but no private ones. A friend class in a class with no bases and no private or protected members of its own grants nothing; with a base it can be needed for inherited protected members or a private base. A friend function in a class without private or protected members can be what makes the function found by argument-dependent lookup, and isn't ordered. A friend that defines a function in the class, a hidden friend, and one a macro writes aren't ordered.
- When an earlier member is needed to compile, like a private type a public declaration uses, keep it there with a `NOLINT(malterlib-member-order)` that gives the reason.
- `malterlib-member-order` and `malterlib-struct-not-class` check these rules; `External/llvm-project/clang-tools-extra/docs/clang-tidy/checks/malterlib/member-order.rst` describes the full classification.

#### Parameter Ownership
- For non-coroutine function parameters that would otherwise take an owning object by value, choose explicit semantics: use `const &` when borrowing/read-only, or `&&` when consuming/moving from the argument.
- Do not use by-value parameters as a default sink pattern just to allow temporaries and lvalues. If a callsite needs to pass an lvalue to a consuming `&&` parameter, make the copy explicit at the callsite with `fg_TempCopy`.
- Coroutine parameters are the exception: follow coroutine safety requirements and pass values as needed so data survives suspension.

#### Unused Parameters
- Never silence an unused parameter with a `(void)_Param;` cast. Keep the parameter named and leave it unused: the name tells what the parameter is. The builds do not warn on unused parameters, only on unused variables.

#### Logical Unit Spacing
- Separate distinct logical units with one blank line: setup, validation, operation execution, result capture, assertions, cleanup, and terminal `return`/`co_return`.
- Do not add a blank line immediately after an opening `{` before the first statement.
- Do not add a blank line immediately after `case` or `default` labels before the case body.
- In switch cases, keep one-statement return cases compact. For multi-statement cases, separate the case work from the case-level `break;` with a blank line.
- Keep fold-expression statements ending in `, ...` closed as `);` on the same line. This is the exception to the split-statement semicolon rule.
- For local `using namespace` declarations, add a blank line before subsequent code.
- For lambdas assigned to variables, indent the lambda body braces one continuation level under the lambda expression, and put the terminating `;` on its own statement-indentation line.

#### Statement Splitting
- Each substatement on the same logical level goes on its own line
- When a condition or expression is split across lines, put each logical unit on its own line
- Matching `(` and `)` in a split construct stay at the same indentation level
- Scope markers must be on separate lines
- Complex statements should be broken down for readability
- Continuation indentation depends on whether the current statement or expression may be extended afterward
- If it may be extended afterward, indent the continued part one extra level
- If it may not be extended afterward, do not add the extra continuation indent
- Exception: if the statement itself starts with `(`, keep that `(` at the statement indentation level instead of adding a continuation indent
- When a split function call is already a logical unit inside another split expression, align the call's `(` and matching `)` with the function expression; do not add another continuation level solely for the argument list
- If a function declaration or definition is split to fit the line length, first convert it to trailing return type
- If it still does not fit, put the trailing return type on its own line; do not put the return type on a separate line before the function name
- Do not split function declarations or definitions by putting some parameters on the first line and remaining parameters on continuation lines. Either keep the full parameter list on one line or split the whole parameter list under an indented `(`.
- When control-flow conditions such as `if` are split across lines, use braces even for a single statement to keep the structure clear
- When a split statement, expression, or declaration ends with `;`, put the `;` on its own line at the statement indentation level

```cpp
if
(
	Condition
)
{
	Statement();
}
```

```cpp
if
(
	!pValue->f_Check
	(
		Argument
	)
)
{
	Statement();
}
```

```cpp
auto fg_Function
	(
		int _Param
	)
	-> void
;
```

```cpp
auto Value = fg_Function
	(
		5
	)
	+ 6
;
```

```cpp
fg_Function
	(
		5
	)
;
```

```cpp
(
	[&]
	{
		f_DoWork();
		return true;
	}
	()
	, ...
);
```

### Comment Style and Verbosity

Code should communicate its behavior primarily through names, types, structure, and tests. Comments
are for important information the code cannot express clearly.

#### Make the Code Explain Itself

- Represent meaningful states with enums or separate types instead of undocumented integers or
  clusters of interacting booleans.
- Put validation and invariants close to the data or operation they protect. Make invalid states
  difficult to construct where practical.
- Remove obsolete parameters, branches, and abstractions. Do not explain why dead structure remains.

#### Write Comments for Durable Information

A useful comment records something a maintainer needs for correctness but cannot readily infer:

- why an obvious or simpler approach is wrong;
- ownership, lifetime, nullability, sentinel, error, or threading contracts;
- non-local invariants and ordering requirements;
- security, portability, protocol, or platform constraints;
- the intent behind an inherently subtle algorithm.

State the constraint directly and as briefly as possible. Prefer present-tense explanations of why
the code must have its current shape. Use `// ` for ordinary Malterlib comments, aligned with the code,
and continue multiline explanations with `//`.

For example, this excerpt from
`Malterlib/Concurrency/Source/Actor/Malterlib_Concurrency_AsyncGeneratorPrivate.hpp` explains how
the coroutine can become invalid. The condition alone does not convey those causes.

```cpp
if (!KeepAlive.f_HasValidCoroutine())
	co_return {}; // Can happen when f_Suspend throws or co-routines are aborted in fp_DestroyInternal
```

#### Do Not Use Comments To

- narrate the next statement or restate names and control flow;
- describe previous implementations, fixes, patches, or reviewer discussions;
- list every current caller, backend, test, example, or implementation step;
- duplicate user documentation or architecture documentation;
- speculate about future features;
- compensate for unclear naming or unnecessarily complicated structure.

History belongs in version control. User-facing behavior belongs in the relevant module's documentation.
Broad architecture belongs in the appropriate `CLAUDE.md` or a focused design document; regenerate
`AGENTS.md` with `./mib update-agents` when changing its source instructions. Tests should express
regressions through a specific test name, fixture, and assertions; add a comment only when the scenario
remains unclear.

#### Keep Contracts Local

- Put function documentation immediately before the function implementation, not at its declaration
  in the header. This keeps the interface overview compact and discoverable. Document inputs, outputs,
  ownership, lifetime, errors, and constraints callers must honor there, in the `.hpp` or `.cpp` file.
- Comments inside implementations explain local rationale and implementation invariants.
- Field comments clarify semantics that the field's name and type cannot carry. Keep each field comment
  to one line after the field, within the 190-column limit. Only when indentation leaves insufficient
  room may the comment occupy one line immediately before the field; do not use multiline field comments.

When changing code, verify nearby comments still add information and remain true. Shorten, move, or
delete them when they do not. A long comment is a prompt to consider better structure or a focused
document, not an automatic requirement to split the code.

### Naming Conventions

#### General Rules
- Use Upper Camel Case for most names
- Exceptions: Language functionality emulation uses lower case (e.g., `inline_always`, `uint32`)

#### Function Prefixes
- `f_`: Member function
- `fp_`: Private/protected member function
- `fs_`: Static member function
- `fsp_`: Private/protected static member function
- `fg_`: Global function (also used in anonymous namespaces)
- `fsg_`: Static global function (only when explicitly declared `static`, not for anonymous namespaces)

#### Parameter Prefixes
- `_`: Standard function parameter
- `p_`: Function parameter pack
- `o_`: Output parameter
- `po_`: Output parameter pack
- `t_`: Template parameter
- `tp_`: Template parameter pack
- `d_`: Macro parameter
- Name every parameter, also an unused one and the parameters of function types, like `TCFunction<void (CStr _Message)>`. Only the `int` that tells a postfix `operator ++` or `--` apart stays unnamed.

#### Variable Prefixes
- No prefix for local variables
- `c_`: Compile-time constant local variables
- `s_`: Static local variables
- `g_`: Global variables (also used in anonymous namespaces)
- `gc_`: Compile-time constant global variables (also used in anonymous namespaces)
- `gs_`: Static global variables (only when explicitly declared `static`, not for anonymous namespaces)
- `m_`: Member variables
- `mc_`: Compile-time constant member variables
- `ms_`: Static member variables
- `mp_`: Private/protected member variables

#### Type Prefixes
- `E`: Enums and enumerators
- `N`: Namespaces
- `C`: Classes, structs, typedefs
- `IC`: Interface classes
- `F`: Function types
- `TC`: Template classes
- `TIC`: Template interface classes
- `c`: Concepts

#### Conceptual Prefixes (after storage prefix)
- `b`: Boolean
- `i`: Iterator or index
- `n`: Number of
- `p`: Pointer
- `f`: Function object
- `r`: Range

## Important Framework Notes

- `umint` (or memory integer) is an unsigned integer type sized for memory/count/index use on the target platform. Its signed counterpart is `smint`, while `aint` is a separate signed arithmetic/result type and should not be treated as the signed form of `umint`.
- The build system uses absolute paths by default
- Build artifacts are placed in `/opt/Deploy/`, `/Deploy/` or `/c/Deploy/` depending on the OS and `BuildSystem/Default/PostCopy.MConfig`
- The system supports cross-compilation for multiple platforms
- Use `./mib --help` for detailed command information
- The project uses custom memory management with configurable allocators
- LFS (Large File Storage) is used for binary dependencies
- The build system caches environment and dependency information in `BuildSystem/Default/`
- When switching branches, run `./mib update-repos` to ensure all repositories are synchronized
- The mib script automatically bootstraps required tools on first use
- **Bit utilities**: `fg_GetHighestBitSet(x)` safely handles `x == 0` (returns a defined value). `fg_GetHighestBitSetNoZero(x)` is the faster variant that requires `x != 0` — passing 0 is undefined behavior. Use `fg_GetHighestBitSet` when zero is a possible input; use `fg_GetHighestBitSetNoZero` only when zero has been excluded by a prior check.

## Core Module Overview

The Core module provides:
- **Platform Abstraction Layer** - Cross-platform support for macOS, Windows, Linux
- **Build System Components** - mib (Malterlib Build) system configuration and generators
- **Application Framework** - Base application class and entry point management
- **Subsystem Management** - Lazy initialization and lifecycle management
- **Runtime Type System** - RTTI and dynamic type identification
- **Platform Detection** - Compile-time and runtime platform detection
- **Core Utilities** - Scope guards, enum operators, type traits

## Directory Structure

```
Core/
├── Build/               # Build system configurations
│   ├── Clang/          # Clang-specific settings
│   ├── VisualStudio/   # Visual Studio generators
│   └── Xcode/          # Xcode generators
├── BuildScripts/       # Platform-specific build scripts
├── Documentation/      # Module documentation
├── Export/             # Export configurations per language
├── Include/Mib/Core/   # Public headers
├── Source/             # Implementation files
│   └── Platform/       # Platform-specific implementations
├── Test/               # Module tests
└── Tools/              # Core tools and utilities
```

## Key Components

### Application Framework

The application framework provides the main entry point abstraction:

```cpp
// Application implementation example
namespace NAppName
{
	class CMyApp : public NMib::CApplication
	{
	public:
		virtual aint f_Main() override
		{
			// Application logic here
			return 0;
		}
	};
}

// Register the application
DAppImplement(CMyApp)
```

### Subsystem Management

Subsystems provide lazy initialization with guaranteed destruction order useful for functionality that should outlive the main function:

```cpp
// Define a subsystem
class CMySubSystem
{
public:
	void f_Initialize()
	{
		// Initialization code
	}

	void f_DoWork()
	{
		// Subsystem functionality
	}
};

// Declare the subsystem with destruction order
namespace NMib
{
	extern TCSubSystem<CMySubSystem, ESubSystemDestruction::EAfterMain> g_MySubSystem;
}

// Use the subsystem (lazy initialized on first access)
void fg_UseSubSystem()
{
	NMib::g_MySubSystem->f_DoWork();
}
```

### Platform Detection

Platform detection happens at compile-time through macros:

```cpp
// Platform family detection
#ifdef DPlatformFamily_macOS
	// macOS-specific code
#elif DPlatformFamily_Windows
	// Windows-specific code
#elif DPlatformFamily_Linux
	// Linux-specific code
#endif

// Architecture detection
#ifdef DMibArchitecture_x64
	// x86_64-specific code
#elif DMibArchitecture_arm64
	// ARM64-specific code
#endif

// Compiler detection
#ifdef DMibCompiler_MSVC
	// MSVC-specific code
#elif DMibCompiler_Clang
	// Clang-specific code
#endif
```

### Scope Guards

RAII-based scope guards for cleanup:

```cpp
void fg_Example()
{
	FILE *pFile = fopen("test.txt", "r");

	// Ensure file is closed on scope exit
	auto Cleanup = NMib::g_OnScopeExit / [&]
		{
			if (pFile)
				fclose(pFile);
		}
	;

	// Use file...
	// File automatically closed when scope exits
}

// Conditional cleanup - can clear the scope guard
void fg_ConditionalCleanup()
{
	bool bSuccess = false;
	auto Cleanup = NMib::g_OnScopeExit / [&]
		{
			if (!bSuccess)
				f_PerformRollback();
		}
	;

	// Do work...
	if (fg_OperationSucceeded())
	{
		bSuccess = true;
		Cleanup.f_Clear();  // Cancel the cleanup
	}
}

// Exception-safe cleanup
void fg_ExceptionSafeCleanup()
{
	auto Cleanup = NMib::g_OnScopeExitCatch / [&]
		{
			// This runs even if an exception is thrown
			// and catches any exceptions from the cleanup itself
			f_PerformCleanup();
		}
	;

	// Do work that might throw...
}
```

### Runtime Type System

Runtime type identification and class registration:

```cpp
// Define a runtime class
class CMyClass : public NMib::CRuntimeClass
{
	DMibRuntimeClass(NMib::CRuntimeClass, CMyClass);

public:
	void f_DoSomething()
	{
		// Implementation
	}
};

// Use runtime type checking
void fg_ProcessObject(NMib::CRuntimeClass *_pObject)
{
	if (CMyClass *pMyClass = DMibDynamicCast<CMyClass>(_pObject))
		pMyClass->f_DoSomething();
}
```

### Enum Operators

Type-safe enum class operators:

```cpp
// Define an enum with operators
enum class EMyFlags : uint32
{
	mc_None = 0,
	, mc_Flag1 = DMibBit(0)
	, mc_Flag2 = DMibBit(1)
	, mc_Flag3 = DMibBit(2)
};

// Use enum operators
void fg_UseFlags()
{
	EMyFlags Flags = EMyFlags::mc_Flag1 | EMyFlags::mc_Flag2;

	if (fg_IsSet(Flags, EMyFlags::mc_Flag1))
	{
		// Flag1 is set
		fg_ProcessFlag1();
	}

	nFlags &= ~EMyFlags::mc_Flag2;  // Clear Flag2
}
```

### Thread Priority

`EExecutionPriority` is absolute, and on Linux a thread cannot raise itself above what it inherits
from its creator. Read `Documentation/ThreadPriority.md` before changing thread priorities, thread
creation or the priority of Linux daemons.

## Platform-Specific Implementation

### File Organization

Platform-specific code uses different file extensions for different purposes:

**Implementation Files (.cpp)**
- `Malterlib_Core_PlatformImp_MSVC.cpp` - Windows/MSVC implementation
- `Malterlib_Core_PlatformImp_MacOS.cpp` - macOS implementation
- `Malterlib_Core_PlatformImp_Linux.cpp` - Linux implementation
- `Malterlib_Core_PlatformImp_Posix_Init.cpp` - Shared POSIX initialization
- `Malterlib_Core_Platform_Windows_*.cpp` - Windows-specific features
- `Malterlib_Core_Platform_MacOS_*.cpp` - macOS-specific features
- `Malterlib_Core_Platform_POSIX_*.cpp` - POSIX-specific features

**Legacy Implementation Headers (.imp.h)**
These existing filenames predate the declaration/implementation separation above. Use `.hpp` for
implementations that need to be included; do not introduce new function implementations in `.imp.h` files.

- `Malterlib_Core_PlatformImp_POSIX.imp.h` - POSIX implementation templates
- `Malterlib_Core_PlatformImp_*_Net.imp.h` - Network implementations
- `Malterlib_Core_PlatformImp.imp.h` - Core platform implementation

**Included Implementations (.hpp)**
- `Malterlib_Core_PlatformImp_POSIX_*.hpp` - POSIX template implementations
- `Malterlib_Core_Platform_*_*.hpp` - Platform-specific templates

## Build System Integration

### MHeader Files

The Core module uses several .MHeader files:
- `Malterlib_Core.MHeader` - Main module configuration
- `Malterlib_Core_Modules.MHeader` - Module dependencies
- `Malterlib_Core_boost.MHeader` - Boost integration
- `Malterlib_Core_Export.MHeader` - Export settings

### Build Configurations

Build settings are organized hierarchically:
- `Shared.MSettings` - Base settings for all platforms
- `Shared_Compile.MSettings` - Compilation settings
- `Shared_Dependencies.MSettings` - Dependency management
- `Shared_Target.MSettings` - Target configuration

### Generator Settings

Platform-specific generators:
- `VisualStudio.MGeneratorSettings` - Visual Studio project generation
- `Xcode.MGeneratorSettings` - Xcode project generation
- `Clang.MGeneratorSettings` - Clang compilation settings

## Dependencies

### Internal Dependencies

Core has minimal internal dependencies:
- **Memory** - Custom memory allocators (when MalterlibSubLibrarySeparate)
- **Thread** - Threading primitives (when MalterlibSubLibrarySeparate)
- **Atomic** - Atomic operations (when MalterlibSubLibrarySeparate)
- **String** - String utilities (when MalterlibSubLibrarySeparate)

### External Dependencies

Platform-specific system libraries:
- **macOS**: CoreFoundation, Security, AppKit, Cocoa, IOKit
- **Windows**: kernel32, user32, advapi32, shell32
- **Linux**: pthread, dl, rt

## Code Examples

### Creating a Simple Application

```cpp
// MyApp.cpp
#include <Mib/Core/Application>
#include <Mib/String/Str>

namespace NAppName
{
	class CMyApp : public NMib::CApplication
	{
	public:
		virtual aint f_Main() override
		{
			// Get command line parameters
			aint nNumParams = f_NumCommandLineParameters();
			for (aint i = 0; i < nNumParams; ++i)
			{
				NStr::CStr Param = f_CommandLineParameter(i);
				// Process parameter
			}

			// Application logic
			return 0;  // Success
		}
	};
}

// Register the application
DAppImplement(CMyApp)
```

### Platform-Specific Code

```cpp
// CrossPlatformFile.cpp
#include <Mib/Core/Platform>

void fg_CreateConfigDirectory()
{
	NStr::CStr Path;

#ifdef DPlatformFamily_Windows
	Path = NPlatform::fg_GetEnvironmentVariable("APPDATA");
	Path += "\\MyApp";
#elif DPlatformFamily_macOS
	Path = NPlatform::fg_GetHomeDirectory();
	Path += "/Library/Application Support/MyApp";
#elif DPlatformFamily_Linux
	Path = NPlatform::fg_GetHomeDirectory();
	Path += "/.config/myapp";
#endif

	if (!NPlatform::fg_DirectoryExists(Path))
		NPlatform::fg_CreateDirectory(Path);
}
```

### Using Subsystems

```cpp
// LoggingSubSystem.cpp
#include <Mib/Core/SubSystem>

class CLoggingSubSystem
{
public:
	CLoggingSubSystem()
	{
		// Constructor - called on first access
		fp_Initialize();
	}

	~CLoggingSubSystem()
	{
		// Destructor - called at program exit
		fp_Shutdown();
	}

	void f_Log(NStr::CStr const &_Message)
	{
		// Log message
	}

private:
	void fp_Initialize()
	{
		// Open log file, etc.
	}

	void fp_Shutdown()
	{
		// Close log file, flush buffers
	}
};

// Define global subsystem
namespace NMib
{
	constinit TCSubSystem<CLoggingSubSystem, ESubSystemDestruction::EBeforeMain> g_Logging;
}

// Use the subsystem
void fg_LogMessage(NStr::CStr const &_Message)
{
	NMib::g_Logging->f_Log(_Message);
}
```

## Testing

Core module tests are located in `Test/` directory:
- `Test_Malterlib_Core_Operators.cpp` - Operator overloading tests
- `Test_Malterlib_Core_Move.cpp` - Move semantics tests
- `Test_Malterlib_Core_StdLib.cpp` - Standard library compatibility
- `Test_Malterlib_Core_CodeFormatting.cpp` - Code formatting validation
- `Test_Malterlib_Core_CodeColoring.cpp` - Syntax highlighting tests

Run tests with:
```bash
/opt/Deploy/Tests/RunAllTests --paths '["Malterlib/Core/*"]'
# Or specific test
/opt/Deploy/Tests/RunAllTests --paths '["Malterlib/Core/Test/Operators"]'
```

## Important Notes

### Thread Safety
- Subsystems use spin locks for thread-safe lazy initialization
- Platform functions are generally thread-safe unless noted
- Application class is single-instance, not thread-safe

### Memory Management
- Core does not allocate heap memory during static initialization
- Subsystems are constructed with placement new with memory from the image
- Platform functions may allocate memory as needed

### Error Handling
- Platform functions typically return bool for success/failure
- Critical failures use exceptions

### Performance Considerations
- Subsystem access has one-time initialization cost
- Platform detection is compile-time (zero runtime cost)
- Scope guards have minimal overhead (optimized away in release)

## Common Patterns

### Singleton Pattern via Subsystems
```cpp
class CMySingleton
{
public:
	static CMySingleton &fs_Get()
	{
		return *NMib::g_MySingleton;
	}

	void f_DoWork();
};

namespace NMib
{
	constinit TCSubSystem<CMySingleton, ESubSystemDestruction::EAfterMain> g_MySingleton;
}
```

## Debugging Support

### Assertions
```cpp
// Debug assertions (removed in release)
DMibCheck(_pPointer != nullptr);
```

### Platform-Specific Debugging
```cpp
#ifdef DMibDebug
	// Debug-only code
	NPlatform::fg_DebugBreak();  // Trigger debugger
	NPlatform::fg_OutputDebugString("Debug message");
#endif
```

## Best Practices

1. **Always use platform abstraction** - Never use OS APIs directly
2. **Prefer subsystems over globals** - Use TCSubSystem for singletons
3. **Use scope guards for cleanup** - `g_OnScopeExit / [&]{}` for RAII
4. **Check platform at compile-time** - Use DPlatformFamily_* macros
5. **Follow naming conventions** - See main CLAUDE.md for standards
6. **Test on all platforms** - Core changes affect entire framework
7. **Document platform differences** - Note any platform-specific behavior
8. **Minimize dependencies** - Core should have minimal external dependencies

## Common Development Debugging Mistakes

Based on real development sessions, here are common mistakes to avoid when debugging Malterlib issues:

1. **Fix symptoms instead of root causes** - When functionality isn't working, analyze the underlying implementation rather than creating workarounds in application code.

2. **Add logging to wrong execution paths** - Use comprehensive diagnostic logging to understand which code paths are actually being taken before making assumptions about program flow.

3. **Treat all error conditions the same** - Different error codes often have different meanings. Only handle specific error conditions you can prove are the intended case, and report others as distinct error types.

4. **Use human-readable error messages** - Always use platform error translation functions (like `NPlatform::fg_Win32_GetLastErrorStr()`) instead of just showing numeric error codes to users or logs.

5. **Don't fix multiple C++ compilation errors simultaneously** - In C++, always fix the first compilation error first. Other errors often cascade from the initial issue and may resolve automatically once the first error is fixed. Attempting to fix multiple errors simultaneously can lead to confusion and wasted effort.

6. **Distinguish IDE diagnostics from manual build diagnostics** - When using the `mcp__ide__getDiagnostics` tool, diagnostics come from different sources:
   - **clangd diagnostics** (language server): Have `"source": "clang"` and `"code"` fields (e.g., `"code": "ovl_no_viable_oper"`). These are live and updated as you edit files - trust these for current file state. Also note that you cannot always trust the diagnostics in header files, because clangd doesn't always have the context correct.
   - **Manual build diagnostics**: Have NO `source` or `code` fields. These are stale results from a previous build the user ran manually and may not reflect current code state.

   **Best practice**: Ignore diagnostics without a `source` field unless the user explicitly says something like "check the last build I did" or "look at the build output". When in doubt, trust clangd diagnostics (those with `"source": "clang"`) as they reflect the current state of the code.

## Module-Specific Coding Standards

In addition to the general Malterlib coding standards:

1. **Platform code organization** - Platform-specific implementations go in Source/Platform/
2. **Export configurations** - Language-specific exports go in Export/
3. **Build system files** - Keep build configurations in Build/ directory
4. **Include guards** - Use `#pragma once` for all headers
5. **Inline directives** - Use `inline_always`, `inline_never` for optimization hints
6. **Debug markers** - Use `mark_nodebug` to exclude from debug builds

## Related Module Documentation

Since Core is the foundation of Malterlib, here are references to all module-specific CLAUDE.md files that provide detailed guidance for each module:

### Framework Modules
- **Container**: `@../Container/CLAUDE.md` (see below) - Data structures and containers
- **Concurrency**: `@../Concurrency/CLAUDE.md` (see below) - Async operations and parallel processing
- **Encoding**: `@../Encoding/CLAUDE.md` (see below) - Text encoding and character sets
- **Storage**: `@../Storage/CLAUDE.md` (see below) - Persistent storage abstractions
- **String**: `@../String/CLAUDE.md` (see below) - String operations and formatting

- **Atomic**: `../Atomic/CLAUDE.md` - Atomic operations and lock-free programming
- **BuildSystem**: `../BuildSystem/CLAUDE.md` - Build system components and mib tool
- **Cloud**: `../Cloud/CLAUDE.md` - Cloud services integration
- **Cryptography**: `../Cryptography/CLAUDE.md` - Cryptographic operations
- **Database**: `../Database/CLAUDE.md` - Database interfaces and abstractions
- **Develop**: `../Develop/CLAUDE.md` - Reusable editor, IDE, and developer-tool support, including EditorConfig
- **File**: `../File/CLAUDE.md` - File system operations
- **Function**: `../Function/CLAUDE.md` - Function utilities and delegates
- **Intrusive**: `../Intrusive/CLAUDE.md` - Intrusive data structures
- **Network**: `../Network/CLAUDE.md` - Networking and communication
- **Numeric**: `../Numeric/CLAUDE.md` - Numerical operations and math
- **Process**: `../Process/CLAUDE.md` - Process management and IPC
- **Stream**: `../Stream/CLAUDE.md` - Stream processing and I/O
- **Test**: `../Test/CLAUDE.md` - Test framework usage and test-writing conventions
- **Time**: `../Time/CLAUDE.md` - Time and date utilities
- **Web**: `../Web/CLAUDE.md` - Web server and HTTP handling


### Main Framework Documentation
- **Project Overview**: `../../CLAUDE.md` - Main project guidelines and standards

When working with any of these modules, refer to their specific CLAUDE.md files for module-specific patterns, best practices, and implementation details.

### Important Modules that should always be in context
@../String/CLAUDE.md  (see below)
@../Storage/CLAUDE.md  (see below)
@../Container/CLAUDE.md  (see below)
@../Encoding/CLAUDE.md  (see below)
@../Concurrency/CLAUDE.md  (see below)
<!-- Begin include: Malterlib/String/CLAUDE.md -->
# CLAUDE.md - String Module

## Module Overview

The String module provides comprehensive string handling capabilities for the Malterlib framework, supporting multiple character encodings (ANSI, UTF-8, UTF-16, UTF-32/Unicode) with efficient algorithms and flexible storage implementations. This module offers high-performance string operations, formatting, parsing, and Unicode support.

## Key Components

### Core String Types
- **CStr** - UTF-8 string (most common, default)
- **CStrAnsi** - ANSI/ASCII string (single-byte, no Unicode)
- **CWStr** - UTF-16 string (Windows wide string compatible)
- **CUStr** - UTF-32/Unicode string (full Unicode codepoint per character)
- **gc_Str** - Compile-time constant strings (constexpr)

### String Variants
- **NonTracked** variants - No memory tracking (e.g., `CStrNonTracked`)
- **Secure** variants - Secure memory wiping (e.g., `CStrSecure`)
- **VMem** variants - Virtual memory backed strings
- **Span** types - Non-owning string views (e.g., `CStrSpan`)

### Storage Implementations
- **Dynamic** (`TCStrImp_Dynamic`) - Heap-allocated, growable
- **Fixed** (`TCStrImp_Fixed`) - Stack-allocated, fixed size
- **Pointer** (`TCStrImp_Pointer`) - References external memory
- **Virtual** (`TCStrImp_Virtual`) - Abstract interface for custom storage

### Algorithms
Extensive algorithm library with modular design:
- **Text Operations**: Find, Replace, Split, Trim, Capitalize, Case conversion
- **Comparison**: Compare, StartsWith, EndsWith, WildcardMatch
- **Encoding**: UTF-8/16/32 conversion, ANSI conversion
- **Hashing**: DJB2, Murmur3, SDBM algorithms
- **Special**: FuzzyMatch, Escape (Bash), Sanitize

### Formatting & Parsing
- **Formatters**: Integer, Float, Binary, Time, String formatting
- **Parsers**: Integer, Float, String parsing with pattern matching
- **Format Utils**: Printf-style formatting with type safety

### Iterators
- **Character Iterators**: Navigate by characters/codepoints
- **Unicode Iterator**: Unicode code-point iteration
- **UTF Encode Iterators**: Convert between encodings during iteration
- **Output Iterators**: Write encoded data during iteration

UTF-8 and UTF-16 character iterators preserve every code point, including leading
U+FEFF and U+FFFE. They do not detect or consume BOMs. UTF-16 iterator input is
already in native byte order. File/stream decoding (`fg_ReadTextStream` and
`CFile::fs_ReadString*`) handles signatures and byte order before string processing.
Keep BOM removal at those decoding boundaries; do not add stripping or restoration
to ordinary string operations.

## Module-Specific Conventions

### Namespace Organization
- Primary namespace: `NMib::NStr`
- System integration: `NMib::NSys::NStr`
- Private implementations: `NMib::NStr::NPrivate`

### Naming Patterns
- String classes: `C[Encoding]Str[Variant]` (e.g., `CStr`, `CWStrSecure`)
- Template classes: `TC[Component]` (e.g., `TCStr`, `TCFormat`)
- String traits: `CStrTraits_[Type]` (e.g., `CStrTraits_CStr`)
- Algorithms: Direct names (e.g., `Find`, `Replace`, `Trim`)
- Character types: `ch8`, `ch16`, `ch32` (signed), `uch8`, `uch16`, `uch32` (unsigned)

### Character Type System
```cpp
// Signed character types
ch8  - UTF-8/ANSI character
ch16 - UTF-16 character
ch32 - UTF-32/Unicode codepoint

// Unsigned variants
uch8, uch16, uch32

// Zero-on-destruction variants (secure)
zuch8, zuch16, zuch32
```

### String Type Encoding
```cpp
enum EStrType {
    EStrType_Ansi,    // Single-byte ANSI/ASCII
    EStrType_Unicode, // Full Unicode (UTF-32)
    EStrType_UTF,     // Variable-width UTF (8 or 16)
    EStrType_Undefined
};
```

## Dependencies

### Internal Malterlib Modules
- **Core** - Basic types and platform abstractions
- **Container** - Vector for string storage
- **Memory** - Allocator interfaces
- **Algorithm** - Sorting and searching primitives
- **Iterator** - Iterator base classes
- **Encoding** - Character encoding conversions

## Architecture Details

### String Storage Architecture
```cpp
// Strings use template-based storage implementations
template <typename t_CStrTraits>
struct TCStr {
    // Storage delegated to implementation class
    typename t_CStrTraits::CImpl m_Impl;
};

// Dynamic implementation example
template <typename t_CStrTraits>
struct TCStrImp_Dynamic {
    ch8* m_pData;
    umint m_Capacity;
    umint m_Length;
};
```

### Algorithm Modular Design
Each algorithm is in a separate header for compilation efficiency:
- `Malterlib_String_Algorithm_[Name].h` - Interface
- `Malterlib_String_Algorithm_[Name].hpp` - Implementation

### Format System
```cpp
// Type-safe formatting with compile-time checking
auto Result = "Value: {}, Float: {}"_f << 42 << 3.14f;

// Or using CFormat directly
CStr Result2 = CStr::CFormat("Value: {}, Float: {}") << 42 << 3.14f;
```

### Unicode Support
- Full Unicode support with proper grapheme cluster handling
- Automatic encoding conversion between string types
- Iterator-based encoding transformation
- Normalization and case folding support

## Common Tasks

### Basic String Operations
```cpp
CStr Str("Hello World");
Str.f_Replace("World", "Malterlib");
Str.f_ToUpperCase();

if (Str.f_StartsWith("HELLO")) {
    auto Pos = Str.f_Find("MALTERLIB");
}
```

### String Formatting (Three Variants)

#### 1. CFormat - Object-based formatting
```cpp
// Create formatted string directly
CStr Formatted = CStr::CFormat("Value: {}") << 42;

// Multiple values
CStr UserInfo = CStr::CFormat("User: {}, ID: {}") << Username << UserID;

// With format specifiers
CStr HexFormat = CStr::CFormat("{nh}") << 255;  // Outputs hex without 0x prefix

// Format into existing string by concatenation
CStr Result;
Result += CStr::CFormat("Temperature: {}°C") << Temperature;
```

#### 2. User-defined literal _f - Concise inline formatting
```cpp
// Using the _f suffix for format strings
auto Result = "User: {}, ID: {}"_f << Username << UserID;

// Works with different string types
auto WideResult = u"Value: {}"_f << 42;      // UTF-16
auto UnicodeResult = U"Value: {}"_f << 42;    // UTF-32

// In test paths and debugging
DMibTestPath("{}"_f << TestValue);
```

#### 3. fg_Format - Function-based formatting
```cpp
// Generic format function
CStr Result = fg_Format("Temperature: {}°C", Temperature);

// Format with specific return type
CWStr WideResult = fg_Format<CWStr>("Value: {}", Value);

// Used with format modifiers
auto HexStr = fg_Format("Hex: {}", fg_FormatIntFormat<16>(255));

// Format integer with specific radix
auto Binary = fg_Format("Binary: {}", fg_FormatIntFormat<2>(42));
```

### Parsing
```cpp
// Parse with format string
CStr Input("42 3.14 Hello");
int32 IntVal;
float FloatVal;
CStr StrVal;

aint nParsed = 0;
(CStr::CParse("{} {} {}") >> IntVal >> FloatVal >> StrVal).f_Parse(Input, nParsed);

// Parse with delimiters
CStr String1, String2, String3;
(CStr::CParse("{}...{}...{}") >> String1 >> String2 >> String3).f_Parse("Test1...Test2...Test3", nParsed);

// Parse escaped strings
CStr QuotedStr;
(CStr::CParse("{se}") >> QuotedStr).f_Parse("\"Hello World\"", nParsed);  // {se} = string escaped
```

### Encoding Conversion
```cpp
CStr UTF8String("Hello 世界");
CWStr UTF16String = UTF8String;  // Automatic conversion
CUStr UnicodeString = UTF8String;  // Full Unicode

// Manual conversion
CAnsiStr AnsiStr;
fg_SystemEncodeAnsiStr(UTF8String, AnsiStr, '?'); // '?' for unmappable chars
```

### Using Different Storage
```cpp
// Fixed-size stack string
TCStrFixed<256> StackStr("Stack allocated");

// Secure string (wiped on destruction)
CStrSecure Password("secret");

// String span (non-owning view)
CStrSpan View(SomeString.f_GetArray(), SomeString.f_GetLen());

// Compile-time constant strings
constexpr auto& MyConstStr = gc_Str<"Compile-time constant">.m_Str;  // CStr const
constexpr auto& MyWideStr = gc_Str<str_utf16("Wide string")>.m_Str;  // CWStr const
constexpr auto& MyUnicodeStr = gc_Str<str_utf32("Unicode")>.m_Str;   // CUStr const

// Interoperability with runtime strings
CStr RuntimeStr = gc_Str<"Hello">.m_Str;  // Seamless usage
RuntimeStr += " World";

// Same gc_Str instance across translation units (singleton)
auto& ConstRef1 = gc_Str<"Same">.m_Str;
auto& ConstRef2 = gc_Str<"Same">.m_Str;  // Same address as ConstRef1
```

### Wildcard Matching
```cpp
// Function returns EMatchWildcardResult enum
if (NStr::fg_StrMatchWildcard(Filename, "*.txt") == NStr::EMatchWildcardResult_WholeStringMatchedAndPatternExhausted) {
    // Process text file
}

// Wildcard patterns:
// ? - matches single character
// * - matches zero or more characters
auto Result = NStr::fg_StrMatchWildcard("test.txt", "*.txt");
auto Result2 = NStr::fg_StrMatchWildcard("file123.doc", "file???.doc");
```

### Running Module Tests
```bash
# Build tests
MalterlibBuildShowProgress=false ./mib build Tests

# Run all string tests
/opt/Deploy/Tests/RunAllTests --paths '["Malterlib/String/*"]'

# Run specific algorithm tests
/opt/Deploy/Tests/RunAllTests --paths '["Malterlib/String/Algorithm/Compare", "Malterlib/String/Algorithm/Find"]'

# Run format/parse tests
/opt/Deploy/Tests/RunAllTests --paths '["Malterlib/String/Container/Format/*", "Malterlib/String/Container/Parse"]'
```

## Important Files

### Headers (Public API)
- `Include/Mib/String/String` - Main string classes
- `Include/Mib/String/Algorithm` - Algorithm interfaces
- `Include/Mib/String/Formatters/*` - Formatting components
- `Include/Mib/String/Parsers/*` - Parsing components
- `Include/Mib/String/Implementations/*` - Storage implementations

### Core Implementation
- `Source/Malterlib_String.h/cpp` - Main string implementation
- `Source/Malterlib_String_Container.h/cpp` - Container base
- `Source/Malterlib_String_Types.h` - Type definitions and traits

### Algorithms
- `Source/Malterlib_String_Algorithm_*.h/hpp` - Individual algorithms
- `Source/Malterlib_String_Algorithm_Common.h` - Shared algorithm code

### Storage Implementations
- `Source/Malterlib_String_Container_Imp*.h` - Storage backends
- Dynamic, Fixed, Virtual, Pointer implementations

### Formatting & Parsing
- `Source/Malterlib_String_Container_Format_*.h` - Formatters
- `Source/Malterlib_String_Container_Parse_*.h` - Parsers
- `Source/Malterlib_String_FormatUtils.h/hpp` - Format utilities

### Unicode & Encoding
- `Source/Malterlib_String_UnicodeConversion.h` - Conversion utilities
- `Source/Malterlib_String_AnsiConversion.h` - ANSI conversion

### Special Features
- `Source/Malterlib_String_FuzzyMatch.h/cpp` - Fuzzy string matching
- `Source/Malterlib_String_MultiReplace.h/hpp` - Batch replacements
- `Source/Malterlib_String_Appender.h/hpp` - Efficient string building

## Module-Specific Notes

### Performance Characteristics
- **Small String Optimization** (SSO) in dynamic implementation
- **Copy-on-Write** (COW) for efficient string copies
- **Algorithm complexity**:
  - Find/Replace: O(n*m) worst case, optimized for common cases
  - Hash functions: O(n) with good distribution
  - Case conversion: O(n) with Unicode support
  - Wildcard match: O(n*m) with optimization for simple patterns

### Character Encoding
- UTF-8 is default and recommended for most use cases
- UTF-16 for Windows API compatibility
- UTF-32 when direct codepoint access needed
- ANSI for legacy system compatibility
- Automatic conversion between types with potential data loss warnings

### Memory Management
- Dynamic strings use exponential growth (typically 1.5x)
- NonTracked variants bypass memory tracking system
- Secure variants clear memory on destruction
- Fixed variants never allocate heap memory

### Thread Safety
- String objects are NOT thread-safe for modification
- Read-only access from multiple threads is safe
- Use synchronization for concurrent modifications
- Consider thread-local strings for performance

### Unicode Considerations
- Full Unicode 15.0 support
- Proper handling of:
  - Combining characters
  - Surrogate pairs (UTF-16)
  - Grapheme clusters
  - Normalization forms
- Case operations are Unicode-aware

### Format System Features
- Type-safe compile-time checking
- Custom format specifiers:
  - `{}` - Default formatting
  - `{nh}` - Hex without prefix (no 0x)
  - Custom radix via `fg_FormatIntFormat<radix>`
- Three formatting approaches:
  - `CFormat` - Object-oriented, best for building complex strings
  - `_f` literal - Concise, best for inline formatting
  - `fg_Format` - Functional, best for simple format operations
- Automatic type deduction
- Efficient buffer management
- Supports all basic types and custom types with format traits

### Known Limitations
- Wildcard matching doesn't support full regex (use separate Regex module)
- ANSI conversion may lose data for Unicode strings
- Fixed strings have compile-time size limits
- Some algorithms not optimized for very long strings (>1MB)

### Best Practices
- Use `CStr` (UTF-8) as default string type
- Use `CStrSpan` for function parameters to avoid copies
- Prefer algorithms over manual iteration
- Use secure strings for sensitive data (passwords, keys)
- Reserve capacity when final size is known
- Use MultiReplace for batch replacements (more efficient)
- Consider Fixed strings for stack allocation in performance-critical code

### Common String Formatting Mistakes

**Compilation Error with `_f` Operator**

The `_f` string formatting operator requires the `NMib::NStr` namespace to be in scope:

```cpp
// INCORRECT - will cause compilation error
auto Result = "Value: {}"_f << 42;

// CORRECT - add using declaration before formatting
using namespace NMib::NStr;
auto Result = "Value: {}"_f << 42;
```

**Solution**: Add `using namespace NMib::NStr;` locally before using the `_f` formatting operator at the top of the function. If you are in a cpp file you can put the using declaration at the top of the file.

<!-- End include: Malterlib/String/CLAUDE.md -->
<!-- Begin include: Malterlib/Storage/CLAUDE.md -->
# CLAUDE.md - Storage Module

This file provides guidance to Claude Code (claude.ai/code) when working with the Storage module in Malterlib.

## Module Overview

The Storage module provides advanced memory management and data storage utilities for C++ applications. It implements custom smart pointers, optional types, variants, lazy initialization patterns, and other storage-related abstractions that integrate with Malterlib's memory management system.

## Architecture

### Namespace Organization
- **NMib::NStorage** - Main storage namespace containing all primary storage utilities
- **NMib::NStorage::NReference** - Reference wrapper implementation
- **NMib::NStorage::NPrivate** - Internal implementation details

### Component Categories

#### Smart Pointers
- **TCSharedPointer** - Reference-counted smart pointer with thread-safe operations
- **TCUniquePointer** - Single-ownership smart pointer with custom allocator support
- **TCWeakPointer** - Non-owning weak reference to shared pointer objects
- **TCBitStorePointer** - Pointer that stores extra bits in unused address bits (for alignment-guaranteed allocations)
- **CAutoClearPtr** - Auto-clearing pointer for debugging reference counting issues

#### Container Types
- **TCOptional** - Optional value container (similar to std::optional)
- **TCVariant** - Type-safe discriminated union (similar to std::variant)
- **TCTuple** - Tuple implementation (wraps std::tuple with Malterlib integration)
- **TCAggregate** - Aggregate data storage with prioritized destruction

#### Memory Management
- **TCLazyInit** - Thread-safe lazy initialization pattern
- **TCIndirection** - Indirection layer for pointer-like semantics
- **TCReference** - Reference wrapper with additional safety features

### File Organization

```
Storage/
├── Include/Mib/Storage/    # Public headers for each component
│   ├── Aggregate
│   ├── AutoClearPointer
│   ├── BitStorePointer
│   ├── DebugPointer
│   ├── Indirection
│   ├── LazyInit
│   ├── Optional
│   ├── Pointer
│   ├── Reference
│   ├── SharedPointer
│   ├── Tuple
│   ├── UniquePointer
│   └── Variant
├── Source/                 # Implementation files
│   ├── Malterlib_Storage_*.h     # Main headers
│   ├── Malterlib_Storage_*.hpp   # Template implementations
│   ├── Malterlib_Storage_*.cpp   # Non-template implementations
│   └── Private/            # Internal helpers
│       ├── *_Helpers.h
│       └── *_Traits.h
└── Test/                   # Unit tests
    └── Test_Malterlib_Storage_*.cpp
```

## Key Components

### Smart Pointers

#### TCSharedPointer
- Thread-safe reference counting
- Custom allocator support
- Weak pointer support
- Debug modes for leak detection (DMibConfig_RefCountDebugging, DMibConfig_RefCountLeakDebugging)

#### TCUniquePointer
- Single ownership semantics
- Custom allocator support via template options
- Move-only semantics
- Supports polymorphic types with virtual destructors

#### TCBitStorePointer
- Stores extra bits in unused pointer bits (template parameter t_nBits)
- Default 2 bits for 32-bit system safety
- Useful for tagged pointers and compact data structures

### Container Types

#### TCOptional<t_CType>
- Inherits from TCStreamableVariant for serialization support
- Construct-in-place support via TCConstruct helper
- Conversion operators for seamless usage
- Has-value checking and value access methods

#### TCVariant<tp_CTypes...>
- Type-safe discriminated union
- Visitor pattern support
- Automatic destruction of active member
- Index-based and type-based access

#### TCLazyInit<t_CData, t_CLock>
- Thread-safe lazy initialization
- Configurable lock type (defaults to CLowLevelLockAggregate)
- Lifetime tracking flags (Constructed/Destructed)
- Construct-on-first-use pattern

### Memory Utilities

#### TCAggregate<t_CData, t_Priority, t_CLock>
- Prioritized destruction order
- Thread-safe lifetime management
- Module registration for cleanup
- Debug support for tracking lifetime issues

## Usage Patterns

### Smart Pointer Usage
```cpp
// Shared pointer construction
TCSharedPointer<CMyClass> pShared = fg_Construct(args...);

// Shared pointer with derived class
TCSharedPointer<CBase> pBase = fg_Construct<CDerived>(args...);

// Shared pointer with custom allocator
TCSharedPointer<CMyClass, CCustomAllocator> pSharedCustom = fg_Construct(args...);

// Unique pointer construction
TCUniquePointer<CMyClass> pUnique = fg_Construct(args...);

// Unique pointer with derived class
TCUniquePointer<CBase> pBaseUnique = fg_Construct<CDerived>(args...);

// Weak pointer from shared
TCWeakPointer<CMyClass> pWeak = pShared;
```

### Optional Usage
```cpp
TCOptional<int> OptValue;
OptValue = 42;
if (OptValue)
    int Value = *OptValue;
```

### Lazy Initialization
```cpp
TCLazyInit<CExpensiveObject> LazyObject;
// Object constructed on first access
CExpensiveObject &Object = *LazyObject;
```

### Variant Usage
```cpp
TCVariant<int, float, CString> Value;
Value = 42;
// Visit pattern for type-safe access
Value.f_Visit([](auto &_Value) { /* process _Value */ });
```

## Configuration Macros

### Debug Configuration

#### Compile-time Debug Macros
- **DMibConfig_RefCountDebugging** - Enable reference counting debug output (default: 0)
- **DMibConfig_RefCountLeakDebugging** - Enable leak detection for shared pointers (default: 0)
- **DIfRefCountDebugging(...)** - Conditional compilation for debug code
- **DIfNotRefCountDebugging(...)** - Inverse conditional compilation

#### Runtime Debug Settings
To enable reference counting debugging for tracking memory leaks and reference issues, uncomment these lines in `BuildSystem/Default/UserSettings.MSettings`:

```makefile
Property // Debug
{
    Malterlib_RefCountDebugging_Enable true // Set to true to enable shared pointer reference debugging
    Malterlib_RefCountLeakDebugging_Enable true // Set to true to enable tracing information about shared pointer references when displaying memory leaks
}
```

After modifying UserSettings.MSettings, regenerate and rebuild your workspace for changes to take effect.

### Variant Configuration
- **DMibStorageVariantTypeInMember(...)** - MSVC workaround for variant member types

## Testing

The module includes comprehensive unit tests in the Test/ directory:
- **Test_Malterlib_Storage_Pointer.cpp** - Smart pointer tests
- **Test_Malterlib_Storage_Indirection.cpp** - Indirection layer tests
- **Test_Malterlib_Storage_Tuple.cpp** - Tuple functionality tests
- **Test_Malterlib_Storage_Variant.cpp** - Variant tests
- **Test_Malterlib_Storage_WeakPointer.cpp** - Weak pointer specific tests

Tests use the NMib::NTest framework and cover:
- Construction/destruction patterns
- Thread safety
- Memory leak detection
- Edge cases and error conditions

## Integration with Other Modules

### Dependencies
- **Core** - Base types and macros
- **Memory** - Allocator interfaces and memory management
- **Atomic** - Atomic operations for thread-safe reference counting
- **Thread** - Lock types for synchronization
- **Meta** - Template metaprogramming utilities
- **Function** - Function binding for callbacks
- **Stream** - Serialization support for variants and optionals
- **Contract** - Debug assertions and contract checking

### Used By
- Most Malterlib modules use Storage for smart pointer management
- Container module uses Storage types for internal implementation
- Concurrency module relies on thread-safe storage patterns

## Important Notes

1. **Thread Safety**: Most storage types are thread-safe for const operations only. TCSharedPointer provides full thread safety for reference counting.

2. **Allocator Support**: Smart pointers support custom allocators that must derive from NMemory::CAllocator_Base.

3. **Debug Builds**: Enable ref count debugging macros in debug builds to catch memory leaks and lifetime issues early.

4. **Performance**: TCBitStorePointer and lazy initialization patterns are optimized for performance-critical code.

5. **Exception Safety**: All storage types provide basic exception safety guarantees, with strong guarantees for smart pointer operations.

6. **Lifetime Management**: CAutoClearPtr and aggregate patterns help manage complex object lifetimes in multi-threaded environments.

7. **Type Safety**: Variant and optional types provide compile-time type safety with runtime checking in debug builds.

8. **Memory Alignment**: TCBitStorePointer assumes proper alignment for storing bits in pointer values.

## Common Pitfalls

1. Don't mix allocators when transferring ownership between smart pointers
2. Ensure proper locking when using TCLazyInit in multi-threaded contexts
3. Be careful with TCBitStorePointer on platforms with different alignment requirements
4. Don't store references in TCOptional or TCVariant - use pointers or TCReference
5. Avoid circular references with TCSharedPointer - use TCWeakPointer to break cycles

## Best Practices

1. Prefer TCUniquePointer for single ownership scenarios
2. Use TCSharedPointer only when shared ownership is truly needed
3. Enable debug configurations during development to catch issues early
4. Use TCOptional instead of nullable pointers when null is a valid state
5. Leverage TCVariant for type-safe unions instead of void* or type erasure
6. Use TCLazyInit for expensive objects that may not be used
7. Prefer TCReference over raw references when lifetime tracking is needed

<!-- End include: Malterlib/Storage/CLAUDE.md -->
<!-- Begin include: Malterlib/Container/CLAUDE.md -->
# CLAUDE.md - Container Module

## Module Overview

The Container module provides high-performance, STL-compatible container classes built on top of the Intrusive module's primitives. These containers offer both intrusive and non-intrusive options with superior performance characteristics compared to standard implementations, while maintaining familiar interfaces for ease of use.

## Key Components

### Core Containers
- **Vector** (`TCVector`) - Dynamic array with configurable growth/shrink policies
  - Options for minimum size, shrinking behavior, bounds checking
  - Extensive operation support through modular implementation files
  - Iterator support with bidirectional and reverse variants

- **Map** (`TCMap`) - Ordered associative container based on AVL tree
  - Built on intrusive AVL tree for O(log n) operations
  - Multiple iterator types: value, key, key-value access
  - Node handles for efficient extraction/insertion
  - Batch operations support

- **Set** (`TCSet`) - Ordered unique element container
  - Shares implementation with Map (value-only)
  - Format and comparison support

- **LinkedList** - Non-intrusive wrapper around intrusive lists
  - Provides STL-like interface
  - Automatic memory management

### Specialized Containers
- **MapWithPool** / **SetWithPool** - Pool-allocated variants for performance
- **PagedByteVector** - Efficiently handles large byte arrays with paging
- **BitArray** - Compact bit storage with multiple implementations:
  - Standard BitArray
  - BitArrayHierarchical - Multi-level bit indexing
  - BitArrayPowerTwo - Optimized for power-of-2 sizes

- **Registry** - Hierarchical key-value store (like Windows Registry)
  - Mixed type support
  - String table optimization
  - Path-based access
  - Diff/merge capabilities

- **Regions** - Memory region management container

## Module-Specific Conventions

### Namespace Organization
- Primary namespace: `NMib::NContainer`
- Private implementations: `NMib::NContainer::NPrivate`

### Naming Patterns
- Template containers: `TC[Container]` (e.g., `TCVector`, `TCMap`)
- Options structures: `TC[Container]Options` (e.g., `TCVectorOptions`)
- Node types: `TC[Container]Node` (e.g., `TCMapNode`)
- Iterators: `C[Container]Iterator[Variant]` (e.g., `CMapIteratorBidirectional`)
- Results: `TC[Container]Result` (e.g., `TCMapResult`)

### Template Parameters Convention
- `t_CData` / `t_CKey` / `t_CValue` - Element types
- `t_CCompare` - Comparison functor (defaults to `CSort_Default`)
- `t_CAllocator` - Memory allocator (defaults to `CAllocator_Heap`)
- `t_COptions` - Container-specific options

### Function Naming
- `f_*` - Regular member functions
- `f_Get*` - Accessor functions
- `f_Insert*` - Insertion operations
- `f_Remove*` - Removal operations
- `f_Find*` - Search operations

## Dependencies

### Internal Malterlib Modules
- **Intrusive** - Provides underlying AVL tree and linked list implementations
- **Core** - Basic types and platform abstractions
- **Memory** - Allocator interfaces
- **Algorithm** - Sorting and searching algorithms
- **Iterator** - Iterator base classes
- **Stream** - Serialization support
- **String** - String operations for Registry

## Architecture Details

### Vector Implementation
```cpp
// Configurable vector options
template <umint t_MinSize, bool t_bShrink, bool t_bCheckBounds>
struct TCVectorOptions {
    static constexpr umint mc_MinSize = t_MinSize;        // Minimum allocation
    static constexpr bool mc_bShrink = t_bShrink;        // Auto-shrink on remove
    static constexpr bool mc_bCheckBounds = t_bCheckBounds; // Bounds checking
};
```

### Map Architecture
```cpp
// Built on intrusive AVL tree - nodes contain both key and value
template <typename t_CKey, typename t_CValue>
struct TCMapNode {
    NIntrusive::CAVLLink m_Link;  // Intrusive link
    t_CKey m_Key;
    t_CValue m_Value;
};
```

### Registry Structure
```cpp
// Hierarchical storage with mixed types
// Supports: bool, int, float, string, binary data
// Path-based access: "Software/Company/Product/Setting"
```

### Modular Implementation
The Container module uses extensive header separation for maintainability:
- Core headers define interfaces
- Implementation split into operation-specific files
- Example for Vector:
  - `Vector_Insert*.hpp` - Various insertion methods
  - `Vector_Remove.hpp` - Removal operations
  - `Vector_Sort.hpp` - Sorting functionality
  - `Vector_Stream.hpp` - Serialization

## Common Tasks

### Using Vector with Custom Options
```cpp
// Define custom options
using CMyOptions = TCVectorOptions<32, false, true>; // Min 32, no shrink, bounds check
using CMyVector = TCVector<int, CAllocator_Heap, CMyOptions>;

CMyVector Vec;
Vec.f_InsertLast(42);
```

### Map with Custom Comparison
```cpp
struct CMyCompare {
    auto operator()(CMyKey const &_Left, CMyKey const &_Right) const {
        return _Left.m_Priority <=> _Right.m_Priority;  // Three-way comparison
    }
};
using CMyMap = TCMap<CMyKey, CMyValue, CMyCompare>;
```

### Registry Usage
```cpp
CRegistry Reg;
Reg.f_SetValue("Software/MyApp/Version", "1.0.0");
auto Version = Reg.f_GetString("Software/MyApp/Version");
```

### Running Module Tests
```bash
# Build tests
MalterlibBuildShowProgress=false ./mib build Tests

# Run all container tests
/opt/Deploy/Tests/RunAllTests --paths '["Malterlib/Container/*"]'

# Run specific tests
/opt/Deploy/Tests/RunAllTests --paths '["Malterlib/Container/Vector/*", "Malterlib/Container/Map/*"]'

# Performance tests
/opt/Deploy/Tests/RunAllTests --no-parallel -g Performance --paths '["Malterlib/Container/*"]'
```

## Important Files

### Headers (Public API)
- `Include/Mib/Container/*` - Public interfaces for all containers

### Core Container Implementations
- `Source/Malterlib_Container_Vector.h/cpp` - Vector implementation
- `Source/Malterlib_Container_Map.h` - Map implementation
- `Source/Malterlib_Container_Set.h` - Set implementation
- `Source/Malterlib_Container_LinkedList.h` - Linked list wrapper
- `Source/Malterlib_Container_Registry.h/cpp` - Registry implementation

### Specialized Containers
- `Source/Malterlib_Container_BitArray*.h` - Bit array variants
- `Source/Malterlib_Container_PagedByteVector.h/cpp` - Paged byte storage
- `Source/Malterlib_Container_Regions.h` - Region management
- `Source/Malterlib_Container_*WithPool.h` - Pool-allocated variants

### Modular Implementation Directories
- `Source/Vector/*.hpp` - Vector operation implementations
- `Source/Map/*.hpp` - Map operation implementations
- `Source/Set/*.hpp` - Set operation implementations
- `Source/Registry/*.hpp` - Registry operation implementations

## Module-Specific Notes

### Performance Characteristics
- **Vector**: O(1) append/remove at end, O(n) insert/remove in middle
- **Map/Set**: O(log n) all operations (AVL tree balanced)
- **Pool variants**: For special cases, for example when memory manager is not yet available. Usually memory manager is more efficient
- **BitArray**: O(1) bit operations, hierarchical variants offer fast scanning
- **Registry**: O(log n) per path component

### Comparison with STL
- Generally faster than STL due to:
  - Intrusive foundations (fewer allocations)
  - Better cache locality
  - Optimized allocators
  - Three-way comparison operator usage
- See `Documentation/Malterlib_Container_STLComparison.dox` for details

### Memory Management
- Containers manage memory for non-intrusive elements
- Vector shrinking is configurable per instance
- Registry uses string table for key deduplication

### Thread Safety
- Containers are NOT thread-safe by default
- External synchronization required
- Consider using concurrent variants from Concurrency module
- Read-only access from multiple threads is safe

### Iterator Invalidation Rules
- **Vector**: Invalidated on reallocation (insert/remove)
- **Map/Set**: All iterators are invalidated on insert/remove
- **LinkedList**: Only iterators to removed elements invalidated
- **Registry**: Path-based access remains valid across modifications
- Bidirectional iterators support both forward and backward traversal
- For Map/set bidirectional are less efficient so use forward/backward iterator only if sufficient

### Design Patterns
- Heavy use of templates for compile-time optimization
- Modular implementation through included headers
- Options structures for configurable behavior
- Node handles for efficient element transfer between containers

### Known Limitations
- Registry paths limited to reasonable depth (implementation defined)
- BitArrayHierarchical has overhead for small bit counts
- Vector bounds checking has runtime cost (configurable)

### Best Practices
- Use pool variants when container size is predictable
- Configure vector options based on usage patterns
- Prefer iterators over index access for traversal
- Use Registry for hierarchical configuration data
- Consider BitArrayPowerTwo for power-of-2 sized bit sets

<!-- End include: Malterlib/Container/CLAUDE.md -->
<!-- Begin include: Malterlib/Encoding/CLAUDE.md -->
# CLAUDE.md - Encoding Module

This file provides guidance to Claude Code (claude.ai/code) when working with the Encoding module in Malterlib.

## Module Overview

The Encoding module provides comprehensive text encoding and data serialization functionality, focusing heavily on JSON processing with additional support for Base64, Bin128, and enhanced JSON formats. The module is designed for high performance with multiple JSON implementations for different use cases.

## Module Location

- **Main Directory**: `Malterlib/Encoding/`
- **Include Path**: `Include/Mib/Encoding/`
- **Source Files**: `Source/Malterlib_Encoding_*.cpp/.h/.hpp`
- **Tests**: `Test/Test_Malterlib_Encoding_*.cpp`

## Core Components

### 1. Base64 Encoding (`Base64`)
Provides Base64 encoding/decoding functionality for strings and binary data.

**Key Classes/Functions**:
- `TCBinaryStream_Base64` - Stream-based Base64 encoding/decoding
- `fg_Base64Encode()` - Encode strings or byte vectors to Base64
- `fg_Base64Decode()` - Decode Base64 strings to original format

**Usage Example**:
```cpp
NStr::CStr EncodedText = fg_Base64Encode("Hello World");
NStr::CStr DecodedText = fg_Base64Decode(EncodedText);

// Binary data encoding
NContainer::CByteVector BinaryData;
NStr::CStr EncodedBinary = fg_Base64Encode(BinaryData);
```

### 2. Bin128 Encoding (`Bin128`)
Handles 128-bit binary value encoding and manipulation.

**Key Classes**:
- Binary 128-bit value handling and string conversion

### 3. JSON Processing (`Json`)
Comprehensive JSON support with two main variants: Ordered and Sorted.

**Main Classes**:
- `CJsonOrdered` - Preserves insertion order of object keys
- `CJsonSorted` - Automatically sorts object keys lexicographically
- `TCJsonValue` - Template base for JSON values
- `TCJsonObject` - JSON object representation

**JSON Types** (`EJsonType`):
- `EJsonType_Invalid` - Invalid/uninitialized value
- `EJsonType_Null` - null value
- `EJsonType_String` - String value
- `EJsonType_Integer` - Integer value (int64)
- `EJsonType_Float` - Floating point value (fp64)
- `EJsonType_Boolean` - Boolean value
- `EJsonType_Object` - Object/dictionary
- `EJsonType_Array` - Array/list

**Common Operations**:
```cpp
// Creating JSON objects
CJsonOrdered Json(EJsonType_Object);
Json["Key"] = "Value";
Json["Number"] = 42;
Json["Float"] = 3.14;
Json["Boolean"] = true;
Json["Null"] = nullptr;

// Arrays
auto &Array = Json["Array"];
Array.f_Insert(25);
Array.f_Insert("Text");
Array.f_Insert(true);

// Nested objects
auto &NestedObject = Json["Object"];
NestedObject["NestedKey"] = "NestedValue";

// Parsing from string
CJsonOrdered ParsedJson = CJsonOrdered::fs_FromString(JsonString);

// Converting to string
NStr::CStr JsonString = fg_JsonGenerate(Json);
```

### 4. Enhanced JSON (`EJson`)
Extended JSON format supporting additional data types beyond standard JSON.

**Additional Types** (`EEJsonType`):
- All standard JSON types plus:
- `EEJsonType_Date` - Date/time values
- `EEJsonType_Binary` - Binary data
- `EEJsonType_UserType` - Custom user-defined types

**Key Classes**:
- `CEJsonOrdered` - Enhanced JSON with ordered keys
- `CEJsonSorted` - Enhanced JSON with sorted keys
- `CEJsonUserTypeOrdered/Sorted` - User-defined type containers

**Usage Example**:
```cpp
CEJsonOrdered EJson;
EJson["Date"] = NTime::CTime::fs_Now();
EJson["Binary"] = NContainer::CByteVector{0x01, 0x02, 0x03};
EJson["Custom"] = fg_UserTypeOrdered("MyType", CJsonOrdered{{"data", "value"}});
```

### 5. JSON Shortcuts (`JsonShortcuts`)
Provides convenient literal operators for JSON construction.

**Operators**:
- `"key"_j` - Creates a JSON key
- `_j[]` - Creates an empty JSON array
- `_j={}` - Creates a JSON object
- `"key"_` - Creates a EJSON key
- `_[]` - Creates an empty EJSON array
- `_={}` - Creates a EJSON object

**Usage Example**:
```cpp
CJsonSorted Json =
{
	"Name"_j= "John"
	, "Age"_j= 30
	, "Address"_j=
	{
		"Street"_j= "123 Main St"
		, "City"_j= "New York"
	}
	, "Hobbies"_j= _j["Reading", "Gaming", "Coding"]
};

CEJsonSorted EJson =
{
	"Name"_= "John"
	, "Age"_= 30
	, "Address"_=
	{
		"Street"_= "123 Main St"
		, "City"_= "New York"
	}
	, "Hobbies"_= _["Reading", "Gaming", "Coding"]
};
```

### 6. Simple JSON Database (`SimpleJsonDatabase`)
Provides a simple file-based JSON database with async load/save operations.

**Key Features**:
- Async file operations using futures
- Thread-safe write operations with sequencer
- Automatic JSON serialization/deserialization

**Usage Example**:
```cpp
CSimpleJsonDatabase Database("data.json");
co_await Database.f_Load();
// Modify Database.m_Data
co_await Database.f_Save();
```

### 7. ToJson Conversion (`ToJson`)
Utilities for converting various types to JSON representation.

## External Dependencies

The module integrates with several external JSON libraries for comparison and testing:
- **rapidjson** - Tencent's RapidJSON library
- **nlohmann/json** - Popular modern C++ JSON library
- **daw_json_link** - High-performance JSON library
- **header_libraries** - Supporting header libraries
- **utf_range** - UTF string range utilities

These are only included when `MalterlibEnableThirdPartyComparisonTests` is enabled.

## Code Patterns and Conventions

### Naming Conventions
Following Malterlib standards:
- Functions: `f_` prefix for members, `fg_` for global functions
- Member variables: `m_` prefix
- Private/protected members: `mp_` prefix
- Template parameters: `t_` prefix
- Constants: `mc_` prefix for member constants, `gc_` for global

### JSON Value Access Patterns
```cpp
// Type checking
if (Json.f_IsObject())
{
	// Safe member access
	if (CJsonOrdered const *pValue = Json.f_GetMember("Key"))
	{
		// Use pValue
	}

	// Direct access (creates if missing)
	Json["Key"] = "Value";

	// Get with default
	int64 Value = Json.f_GetMemberValue("Count", 0).f_Integer();
}

// Array operations
if (Json.f_IsArray())
{
	for (auto const &Element : Json.f_Array())
	{
		// Process element
	}
}
```

### Type Conversion
```cpp
// Safe type conversion with defaults
NStr::CStr StringValue = Json.f_AsString("default");
int64 IntValue = Json.f_AsInteger(0);
fp64 FloatValue = Json.f_AsFloat(0.0);
bool BoolValue = Json.f_AsBoolean(false);

// Direct type access (throws on wrong type)
NStr::CStr &String = Json.f_String();
int64 &Integer = Json.f_Integer();
fp64 &Float = Json.f_Float();
bool &Boolean = Json.f_Boolean();
```

## Performance Characteristics

### JSON Variants
- **CJsonOrdered**: Preserves insertion order, best for APIs and user-facing data
- **CJsonSorted**: Auto-sorts keys, best for comparison and hashing, uses less memory and is faster

### Stream Support
The module supports efficient streaming for large JSON documents:
```cpp
// Binary stream serialization
NContainer::CByteVector ByteVector = NStream::fg_ToByteVector(Json);
CJsonOrdered Restored = NStream::fg_FromByteVector<CJsonOrdered>(ByteVector);
```

## Testing

The module includes comprehensive tests in the `Test/` directory:
- `Test_Malterlib_Encoding_Base64.cpp` - Base64 encoding tests
- `Test_Malterlib_Encoding_Bin128.cpp` - Bin128 tests
- `Test_Malterlib_Encoding_Json.cpp` - Core JSON functionality tests
- `Test_Malterlib_Encoding_EJson.cpp` - Enhanced JSON tests
- `Test_Malterlib_Encoding_JsonPerformance.cpp` - Performance benchmarks
- `Test_Malterlib_Encoding_JsonShared.h` - Shared test utilities

Run tests with:
```bash
MalterlibBuildShowProgress=false ./mib build Tests
/opt/Deploy/Tests/RunAllTests --paths '["Malterlib/Encoding*"]'
```

## Common Use Cases

### 1. Configuration Files
```cpp
CSimpleJsonDatabase Config("app_config.json");
co_await Config.f_Load();
Config.m_Data["Settings"]["Theme"] = "dark";
co_await Config.f_Save();
```

### 2. API Response Handling
```cpp
{
	auto CaptureScope = co_await (g_CaptureExceptions % "Error parsing API response");

	CJsonOrdered Response = CJsonOrdered::fs_FromString(ApiResponseString);
}

if (Response["status"].f_AsString() == "success")
{
	auto const &Data = Response["data"];
	// Process data
}
```

### 3. Data Serialization
```cpp
struct CUserData
{
	NStr::CStr m_Name;
	int32 m_Age;

	CJsonOrdered f_ToJson() const
	{
		return
			{
				"Name"_j= m_Name
				, "Age"_j= m_Age
			}
		;
	}

	void f_FromJson(CJsonOrdered const &_Json)
	{
		m_Name = _Json["Name"].f_AsString();
		m_Age = (int32)_Json["Age"].f_AsInteger();
	}
};
```

### 4. Pretty Printing
```cpp
// Generate formatted JSON with indentation
NStr::CStr PrettyJson = Json.f_ToString();

// Generate colored JSON for terminal output
NStr::CStr ColoredJson = Json.f_ToStringColored(EAnsiEncodingFlag_AllFeatures);
```

## Important Notes

- The module uses custom memory management with Malterlib allocators
- All string operations use `NStr::CStr` instead of `std::string`
- JSON parsing supports various dialects through `EJsonDialectFlag`
- Integers that don't fit in `int64` are a parse error. For JSON you don't control, derive a parse context from the one
  the parser you use now passes to `fs_FromString<tf_CParseContext>`, and call `fs_FromString<tf_CParseContext>` with
  it, so the dialect, the EJSON decoding of `$date` and the other extended types, and the comments that `WithComments`
  types record all stay the same. The `fs_FromString*` functions in `Malterlib_Encoding_Json_Parse.hpp` and
  `Malterlib_Encoding_EJson_Parse.hpp` show which context each parser uses, such as `CJson5RecordingParseContext` for
  JSON5 with comments. `mc_bUnsignedIntegersAsSigned` keeps integers that fit in `uint64` as the `int64` with the same
  bits, also inside EJSON's extended types, so a `$date` accepts Unix milliseconds up to the largest `uint64`, and
  `mc_bOutOfRangeIntegersAsFloat` turns the integers that are still out of range into the nearest `fp64`. Integers that
  round to infinity are still an error, unless the dialect allows infinity (JSON5 or
  `EJsonDialectFlag_AllowInvalidFloat`)
- Binary streams support Base64 encoding transparently
- Thread safety is not guaranteed for individual JSON objects - use appropriate locking or `CSimpleJsonDatabase` for concurrent access
- Performance comparison tests against external libraries are available when enabled

## Error Handling

JSON operations may throw exceptions on:
- Parse errors (invalid JSON syntax)
- Type mismatches (accessing wrong type without checking)
- Invalid operations (accessing members on non-objects)

Always validate JSON structure before accessing:
```cpp
try
{
	CJsonOrdered Json = CJsonOrdered::fs_FromString(InputString);
	// Process JSON
}
catch (NException::CException const &_Exception)
{
	// Handle parse error
	DMibLog(Error, "JSON parse error: {}", _Exception);
}
```

<!-- End include: Malterlib/Encoding/CLAUDE.md -->
<!-- Begin include: Malterlib/Concurrency/CLAUDE.md -->
# CLAUDE.md - Concurrency Module

This file provides guidance to Claude Code (claude.ai/code) when working with the Concurrency module in the Malterlib framework.

## Module Overview

The Concurrency module provides a comprehensive actor-based concurrency framework with async/await support, distributed computing capabilities, and safe concurrent programming patterns. Key features include:

- **Actor Model** - Sequential execution within actors, safe concurrent execution across actors
- **Coroutines** - C++20 coroutines with `TCFuture`/`TCPromise` for async/await patterns
- **Distributed Actors** - Transparent remote actor communication across processes and hosts
- **Distributed Applications** - Framework for building distributed systems with authentication and trust management
- **Thread Management** - Run loops, thread pools, and work queues
- **Async Utilities** - AsyncResult, AsyncGenerator, futures, and promises
- **Safe Destruction** - Automatic cleanup and lifetime management

## Architecture

### Core Components

#### Actor System
- **CActor** - Base class for all actors
- **TCActor** - Template wrapper providing type-safe actor references
- **CActorHolder** - Internal management of actor lifetime and execution
- **CConcurrencyManager** - Central coordinator for actor execution and thread pools
- **CRunLoop** - Event loop for actor message processing
- **CRunQueue** - Queue for pending actor messages

#### Async/Await System
- **TCFuture** - Awaitable future type for async operations
- **TCPromise** - Promise type for setting async results
- **TCAsyncResult** - Result type containing value or exception
- **Coroutines** - C++20 coroutine support with safety checks
- **TCAsyncGenerator** - Async generator for streaming results

#### Distributed System
- **TCDistributedActor** - Remote actor reference
- **CDistributedActorManager** - Manages remote actor connections
- **CDistributedApp** - Base class for distributed applications
- **CDistributedTrustManager** - Authentication and trust for distributed actors
- **CRuntimeTypeRegistry** - Runtime type information for remote calls

### Design Principles

1. **Safe Concurrency** - Actors execute sequentially, preventing data races
2. **Always Get Result** - RAII ensures all async operations return a result or exception
3. **Safe Destruction** - Automatic cleanup when actors go out of scope
4. **Minimize Boilerplate** - Operator overloading and coroutines reduce code complexity
5. **Transparent Distribution** - Same API for local and remote actor calls
6. **Linear Scaling** - Lock-free operations and thread pool per core
7. **Low Overhead** - 100-300 cycles per actor call with saturated queue

## File Organization

```
Concurrency/
├── Include/Mib/Concurrency/       # Public headers
│   ├── Actor/                     # Actor-specific utilities
│   ├── *Actor*                    # Actor system headers
│   ├── Async*                     # Async utilities
│   ├── Coroutine                  # Coroutine support
│   ├── Distributed*               # Distributed computing
│   ├── RunLoop/RunQueue           # Execution infrastructure
│   └── ConcurrencyManager         # Central manager
├── Source/                        # Implementation files
│   ├── Actor/                     # Actor implementation
│   ├── DistributedActor/          # Distributed actor implementation
│   ├── DistributedApp/            # Distributed app framework
│   ├── DistributedTrust/          # Trust management
│   └── DistributedDDPBridge/      # DDP bridge implementation
├── Test/                          # Unit tests
├── Apps/                          # Example applications
└── Documentation/                 # Design documentation
```

## Usage Examples

### Basic Actor

```cpp
#include <Mib/Concurrency/ConcurrencyManager>

// Define an actor class
class CMyActor : public CActor
{
public:
	// Async function returning future
	TCFuture<int32> f_Calculate(int32 _Value)
	{
		// Perform async work
		co_await f_DoAsyncWork();

		// Access member data safely (single-threaded within actor)
		m_Counter += _Value;

		co_return m_Counter;
	}

	TCFuture<void> f_DoAsyncWork()
	{
		// Simulate async operation
		co_await fg_Timeout(0.1);
		co_return {};
	}

private:
	int32 m_Counter = 0;
};

// Using the actor
TCFuture<void> f_UseActor()
{
	// Create actor instance
	TCActor<CMyActor> MyActor = fg_Construct<CMyActor>();

	// Call actor method (returns future)
	int32 Result = co_await MyActor(&CMyActor::f_Calculate, 5);

	DConOut("Result: {}\n", Result);

	co_return {};
}
```

### Actor with Callbacks

```cpp
class CEventActor : public CActor
{
public:
	// Register callback with subscription for lifetime management
	TCFuture<CActorSubscription> f_Subscribe(TCActorFunctor<void(int32)> _fCallback)
	{
		auto *pCallback = &m_Callbacks.f_Insert(fg_Move(_fCallback));

		// Return subscription to track lifetime
		co_return g_ActorSubscription / [this, pCallback]
			{
				m_Callbacks.f_Remove(pCallback);
			}
		;
	}

	TCFuture<void> f_TriggerEvent(int32 _Value)
	{
		for (auto &fCallback : m_Callbacks)
		{
			co_await fCallback(_Value);
		}
		co_return {};
	}

private:
	TCLinkedList<TCActorFunctor<void(int32)>> m_Callbacks;
};

// Using subscriptions
TCFuture<void> f_UseSubscription()
{
	TCActor<CEventActor> EventActor = fg_Construct<CEventActor>();

	// Subscribe with automatic cleanup
	CActorSubscription Subscription = co_await EventActor
		(
			&CEventActor::f_Subscribe
			, g_ActorFunctor / [](int32 _Value) -> TCFuture<void>
			{
				DConOut("Event: {}\n", _Value);
				co_return {};
			}
		)
	;

	// Trigger events
	co_await EventActor(&CEventActor::f_TriggerEvent, 42);

	// Subscription automatically cleaned up when it goes out of scope
	co_return {};
}
```

### Error Handling

```cpp
class CErrorActor : public CActor
{
public:
	TCFuture<int32> f_MayFail(bool _bShouldFail)
	{
		if (_bShouldFail)
			co_return DMibErrorInstance("Operation failed");

		co_return 42;
	}
};

TCFuture<void> f_HandleErrors()
{
	TCActor<CErrorActor> Actor = fg_Construct<CErrorActor>();

	// Method 1: Using TCAsyncResult
	TCAsyncResult<int32> Result = co_await Actor(&CErrorActor::f_MayFail, true).f_Wrap();

	if (!Result)
	{
		DConErrOut("Error: {}\n", Result.f_GetExceptionStr());
		co_return {};
	}

	DConOut("Success: {}\n", *Result);

	// Method 2: Let exception propagate, the TCFuture of this function will be resolved with the error
	int32 Value = co_await Actor(&CErrorActor::f_MayFail, true);
	DConOut("Value: {}\n", Value);

	co_return {};
}
```

### Distributed TLS strength

Distribution-manager listen and connection settings default
`m_MinimumCryptoStrength` to
`NCryptography::ECryptoStrength::mc_EquivalentSymmetric256bit`.
The same setting is available in trust-manager options and through
`CDistributedAppActor_Settings::f_MinimumCryptoStrength`. It is applied when TLS
contexts are created; updating connection settings affects the next reconnect.

Tests that deliberately use P-256 credentials set
`mc_EquivalentSymmetric128bit` explicitly. Ordinary `CSSLContext` users retain
the compatible policy unless they opt into a minimum; see Network/CLAUDE.md for
its algorithm checks and TLS protocol limits.

### Exception stream versions

Exceptions sent between actors stream with a version of their own: `mc_StreamVersion` on the exception's specific data,
0 by default, read with `_Stream.f_GetVersion()` in its `f_Stream`. A newer version can add fields at the end, and readers
skip what they don't know. Peers older than `EDistributedActorProtocolVersion_ExceptionStreamVersions` get version 0.
Data that extends an inherited stream sets the version that data expects before calling it, as
`CGitHostingProviderExceptionData` does.

A plain `CExceptionPointer` can't be streamed: `_Stream << pException` fails to compile with a `static_assert`, since only
the containing data knows whether its reader has exception stream versions. Instead:

- Stream an `NException::CStreamableExceptionPointer`. By default it streams the exception with its stream version, which
  needs every reader of the data to have exception stream versions.
- When the reader can be older, give the containing data an `mc_StreamVersion` and pass `bVersioned` as
  `_Stream.f_GetVersion() >= <version>`: to `CStreamableExceptionPointer(pException, bVersioned)`, or to
  `NConcurrency::NPrivate::fg_FeedException(_Stream, pException, bVersioned)` and `fg_ConsumeException(_Stream, bVersioned)`
  for a member that stays a `CExceptionPointer`, like `CExceptionWrappedData`. Both sides must pass the same `bVersioned`;
  the stream itself doesn't say which format it holds.

### Distributed Actors

```cpp
// Define distributed interface
class CMyServiceInterface : public CActor
{
public:
	static constexpr ch8 const *mc_pDefaultNamespace = "com.company/MyService";

	enum : uint32
	{
		EProtocolVersion_Min = 0x101,
		EProtocolVersion_Current = 0x101
	};

	CMyServiceInterface()
	{
		// Publish functions for remote access
		DPublishActorFunction(CMyServiceInterface::f_ProcessData);
	}

	virtual TCFuture<CStr> f_ProcessData(CStr _Input) = 0;
};

// Implement service
class CMyService : public CActor
{
public:
	// Delegated implementation
	struct CServiceImpl : public CMyServiceInterface
	{
		TCFuture<CStr> f_ProcessData(CStr _Input) override
		{
			co_return m_pThis->fp_ProcessInternal(_Input);
		}

		DDelegatedActorImplementation(CMyService);
	};

	TCFuture<void> f_Publish()
	{
		// Publish service for remote access
		co_await m_ServiceInterface.f_Publish<CMyServiceInterface>(fg_GetDistributionManager(), this, 10.0);

		co_return {};
	}

private:
	CStr fp_ProcessInternal(CStr const &_Input)
	{
		return "Processed: {}"_f << _Input;
	}

	TCDistributedActorInstance<CServiceImpl> m_ServiceInterface;
};

// Client subscribing to service
TCFuture<void> f_UseRemoteService()
{
	// Subscribe to remote services
	auto RemoteServices = co_await g_TrustManager->f_SubscribeTrustedActors<CMyServiceInterface>();

	co_await RemoteServices.f_OnActor(g_ActorFunctor / [](TCDistributedActor<CMyServiceInterface> _Service, CTrustedActorInfo _Info) -> TCFuture<void>
		{
			// Call remote service
			CStr Result = co_await _Service.f_CallActor(&CMyServiceInterface::f_ProcessData)("Hello");

			DConOut("Remote result: {}\n", Result);
			co_return {};
		}
		, g_ActorFunctor / [](TCWeakDistributedActor<CActor> _Actor, CTrustedActorInfo _Info) -> TCFuture<void>
		{
			DConOut("Service disconnected\n");
			co_return {};
		}
	);

	co_return {};
}
```

### Parallel Execution

```cpp
// Dispatch work to thread pool
TCFuture<void> f_ParallelWork()
{
	// Get blocking actor for I/O operations
	auto BlockingActorCheckout = fg_BlockingActor();

	// Dispatch blocking operation
	CStr FileContent = co_await
		(
			g_Dispatch(BlockingActorCheckout) / []() -> CStr
			{
				// This runs on thread pool, safe for blocking
				return CFile::fs_ReadStringFromFile("/path/to/file");
			}
		)
	;

	// Parallel foreach
	TCVector<int32> Data = {1, 2, 3, 4, 5};
	co_await fg_ParallelForEach
		(
			Data
			, [](int32 &_Value) -> TCFuture<void>
			{
				_Value *= 2;
				co_return {};
			}
		)
	;

	co_return {};
}
```

### Bounded Blocking Actors

Every `fg_BlockingActor()` checkout that is not free is a thread, so code that queues
many operations at once takes turns on a bounded set instead of checking one out per
operation. `CRoundRobinBlockingActors` serves one actor or coroutine;
`CSharedRoundRobinBlockingActors` serves callers on different threads.

```cpp
TCSharedPointer<CSharedRoundRobinBlockingActors> pBlockingActors = fg_Construct(umint(4));

CStr Content = co_await
	(
		g_Dispatch(pBlockingActors->f_Next()) / [Path]() -> CStr
		{
			return CFile::fs_ReadStringFromFile(Path);
		}
	)
;
```

### Actor Destruction

```cpp
class CCleanupActor : public CActor
{
protected:
	// Override for async cleanup
	TCFuture<void> fp_Destroy() override
	{
		DConOut("Cleaning up...\n");

		// Perform async cleanup
		co_await fp_SaveState();
		co_await fp_CloseConnections();

		co_return {};
	}

private:
	TCFuture<void> fp_SaveState()
	{
		// Save state before destruction
		co_return {};
	}

	TCFuture<void> fp_CloseConnections()
	{
		// Close network connections
		co_return {};
	}
};

TCFuture<void> f_ManualDestroy()
{
	TCActor<CCleanupActor> Actor = fg_Construct<CCleanupActor>();

	// Manual destruction
	auto Result = co_await fg_Move(Actor).f_Destroy().f_Wrap();
	if (!Result)
		DConErrOut("Destroy failed: {}\n", Result.f_GetExceptionStr());

	// Actor also destroyed automatically when TCActor goes out of scope
	co_return {};
}
```

## Common Patterns

### Actor Call Syntax

```cpp
// Basic call with result
int32 Value = co_await MyActor(&CMyActor::f_Function, Param1, Param2);

// Call with error handling
TCAsyncResult<int32> Result = co_await MyActor(&CMyActor::f_Function, Param).f_Wrap();
if (!Result)
{
	// Handle error
}

// Discard result
MyActor(&CMyActor::f_Function).f_DiscardResult();

// With timeout
int32 Value = co_await MyActor(&CMyActor::f_Function).f_Timeout(5.0, "Operation timed out");

// Direct callback (without coroutines)
MyActor(&CMyActor::f_Function) > [](TCAsyncResult<int32> _Result)
	{
		// Handle result
	}
;
```

### Promise/Future Patterns

```cpp
// Creating promise/future pair
TCPromise<int32> Promise;
TCFuture<int32> Future = Promise.f_GetFuture();

// Setting result
Promise.f_SetResult(42);
// or
Promise.f_SetException(DMibErrorInstance("Failed"));

// Promise with callback
MyActor(&CMyActor::f_Function) > Promise / [Promise](int32 _Value)
	{
		// Exception handling done automatically
		Promise.f_SetResult(_Value * 2);
	}
;
```

### Actor Functors

```cpp
// Create actor functor
auto Functor = g_ActorFunctor / [this](int32 _Value) -> TCFuture<void>
	{
		DConOut("Received: {}\n", _Value);
		co_return {};
	}
;

// With subscription for cleanup
auto Functor = g_ActorFunctor
	(
		g_ActorSubscription / [this]() -> TCFuture<void>
		{
			// Called when functor goes out of scope
			co_await fp_Cleanup();
			co_return {};
		}
	)
	/ [this](int32 _Value) -> TCFuture<void>
	{
		co_await fp_HandleValue(_Value);
		co_return {};
	}
;
```

### Resource Cleanup Helpers

```cpp
// Ensure an actor is destroyed even if the coroutine exits early
TCActor<CFileTransferSend> Upload = fg_ConstructActor<CFileTransferSend>(_Path);
co_await fg_AsyncDestroy(Upload); // Schedule destruction when co-routine goes out of scope

// Destroy by value (functor/lambda) after use
co_await fg_AsyncDestroy
	(
		[&AsyncResult]() -> TCFuture<void>
		{
			co_await fg_Move(AsyncResult).f_Destroy();
			co_return {};
		}
	)
;

// Re-validate pointers after suspension
TCFuture<void> f_Process(CStr _Key)
{
	CValue *pValue = nullptr;

	co_await fg_OnResume
		(
			[&]() -> CExceptionPointer
			{
				pValue = mp_Items.f_FindEqual(_Key);
				if (!pValue)
					return DMibErrorInstance("Value disappeared");

				return {};
			}
		)
	;

	co_await pValue->f_DoWork();
	co_return {};
}
```

- Use the `fg_AsyncDestroy` helper instead of manual `g_OnScopeExit` plumbing when an actor/functor needs structured teardown.
- Schedule the helper before the first suspension and capture by reference only while the cleanup body stays before its first real suspension. `co_await ECoroutineFlag_CaptureExceptions` does not suspend, so captured references are still safe across that await. After the first actual suspension point of the cleanup function the references WILL be invalid, so copy or move anything needed into locals before that point.
- These helpers schedule destruction on the owning actor.
- An actor destroys a dispatched function and its captures after the function's result has resumed the caller. When the
  captures must be gone before the coroutine returns, as a copy of something the caller destroys afterwards, use `auto
  Synchronize = co_await fg_SynchronizeOnExit(Actor);`, which waits for a call on the actor when the coroutine returns,
  so keep it in scope through the last dispatch it covers. Given a blocking actor checkout, it also releases the
  checkout only after that call. It covers what the coroutine dispatched and awaited, not a dispatched coroutine that
  moves on to another actor. Sham actors, as `fg_ThisConcurrentActor()`, pick a real actor for each call and direct call
  actors run calls on the caller's thread, so they are refused.
- Pair `fg_OnResume` with any pointer captures when the coroutine is going to suspend before dereferencing actor-owned data. While the coroutine is cancelled if the actor dies, other actor calls can mutate or erase those structures during the suspension, so re-validation on resume avoids stale references.

## Local Command Sessions

For local command-line control, register for standard input before calling
`f_RegisterForScreenChange`. Keep a stdin subscription alive while resize notifications
are needed: Windows delivers resize events through the console input queue. Releasing
all stdin subscriptions pauses resize delivery until a reader is registered again.

## Safety Considerations

### Coroutine Safety

```cpp
// INVALID: TCFuture coroutines cannot take reference parameters (compile error)
TCFuture<void> f_Invalid(CStr const &_Str);

// SAFE: Pass by value (preferred for all TCFuture coroutines)
TCFuture<void> f_Safe(CStr _Str)
{
	co_await fg_Timeout(1.0);
	DConOut("{}\n", _Str); // Safe
	co_return {};
}

// UNSAFE: Reference parameters after suspension
TCUnsafeFuture<void> f_Unsafe(CStr const &_Str)
{
	co_await fg_Timeout(1.0);
	DConOut("{}\n", _Str); // _Str may be invalid!
	co_return {};
}

// SAFE (for TCUnsafeFuture): copy before the first suspension
TCUnsafeFuture<void> f_SafeStore(CStr const &_Str)
{
	CStr Copy = _Str; // Store before suspension
	co_await fg_Timeout(1.0);
	DConOut("{}\n", Copy); // Safe
	co_return {};
}
```

### Thread Safety

```cpp
// UNSAFE: Accessing actor internals outside actor
TCActor<CMyActor> Actor;
// Actor->m_Value = 5; // Compile error - good!

// SAFE: All access through actor calls
co_await Actor(&CMyActor::f_SetValue, 5);

// UNSAFE: Capturing 'this' in blocking dispatch
auto BlockingActorCheckout = fg_BlockingActor();
co_await
	(
		g_Dispatch(BlockingActorCheckout) / [this]()
		{
			m_Value++; // Race condition!
		}
	)
;

// SAFE: No shared state in blocking dispatch
int32 LocalCopy = m_Value;
auto BlockingActorCheckout = fg_BlockingActor();
int32 Result = co_await
	(
		g_Dispatch(BlockingActorCheckout) / [LocalCopy]()
		{
			return LocalCopy + 1; // Safe
		}
	)
;
m_Value = Result;
```

### Error Handling with Coroutines

```cpp
// INCORRECT: co_await in catch block (compilation error)
try
{
	Json = CEJsonSorted::fs_FromString(Input);
}
catch (NException::CException const &_Exception)
{
	co_await _pCommandLine->f_StdErr("Error: {}\n"_f << _Exception); // ERROR!
	co_return 1;
}

// CORRECT: Use g_CaptureExceptions
{
	auto CaptureScope = co_await (g_CaptureExceptions % "Error parsing JSON");
	Json = CEJsonSorted::fs_FromString(Input);
}

// INCORRECT: Wrong operator precedence with % and co_await
auto BlockingActorCheckout = fg_BlockingActor();
CStr Result = co_await
	(
		g_Dispatch(BlockingActorCheckout) / [Path]() -> CStr
		{
			return CFile::fs_ReadStringFromFile(Path);
		}
	) % "Error reading file"  // ERROR: % applied after co_await
;

// CORRECT: Parenthesize the % operator
auto BlockingActorCheckout = fg_BlockingActor();
CStr Result = co_await
	(
		g_Dispatch(BlockingActorCheckout) / [Path]() -> CStr
		{
			return CFile::fs_ReadStringFromFile(Path);
		}
		% "Error reading file"  // Correct: % applied to future before co_await
	)
;

```

## Testing

```bash
# Run all concurrency tests
/opt/Deploy/Tests/RunAllTests --paths '["Malterlib/Concurrency*"]'

# Run specific test suites
/opt/Deploy/Tests/RunAllTests --paths '["Malterlib/Concurrency/Actor*"]'
/opt/Deploy/Tests/RunAllTests --paths '["Malterlib/Concurrency/Coroutines*"]'
/opt/Deploy/Tests/RunAllTests --paths '["Malterlib/Concurrency/DistributedActor*"]'
```

## Dependencies

The Concurrency module depends on:
- **Core** - Basic types and utilities
- **Thread** - Threading primitives
- **Storage** - Memory management and smart pointers
- **Function** - Function wrappers and delegates
- **Exception** - Exception handling
- **Container** - Data structures
- **Database** - For distributed app persistence (indirect)
- **Web** - For distributed communication (indirect)
- **Cryptography** - For secure distributed communication (indirect)

## Configuration

Build configuration properties (UserSettings.MSettings):
```cpp
// Enable debug features
MalterlibConcurrency_DebugActorCallstacks true  // Track call stacks
MalterlibConcurrency_DebugBlockDestroy true     // Debug block destruction
MalterlibConcurrency_DebugFutures true          // Future reference debugging
MalterlibConcurrency_DebugUnobservedException true // Unobserved exceptions
MalterlibConcurrency_DebugSubscriptions true    // Subscription logging
```

## Common Pitfalls

1. **Blocking in Actors**: Never block in actor code - use `fg_BlockingActor()` for I/O
2. **Dangling References**: Use value semantics or ensure lifetime with subscriptions
3. **Unobserved Results**: Always observe async results to catch exceptions
4. **TCFuture References**: Reference parameters are rejected by the compiler
5. **TCFutureUnsace References**: Always pass by value or move data before the first `co_await`
6. **Cross-Actor Access**: Never access actor internals directly
7. **Forgotten co_return**: Always end coroutines with `co_return {};` for void
8. **Race Conditions**: Don't share mutable state between actors without synchronization
9. **Deadlocks**: Avoid circular actor dependencies
10. **co_await in catch blocks**: Cannot use `co_await` in catch handlers - use `g_CaptureExceptions` instead
11. **Exception message operator precedence**: When using `% "message"` with `co_await`, parenthesize properly: `co_await ((...) % "message")`

## Advanced Features

### Manager Singletons

```cpp
// Created on first use and destroyed by the concurrency manager, in reverse creation
// order, before it waits for the remaining actors to disappear. The create function
// runs under the singleton lock and may ask the manager for other singletons
TCWrapped<TCActor<CMyActor>> fg_GetSharedMyActor(CConcurrencyManager &_Manager)
{
	return _Manager.f_GetSingleton<CMyActor>
		(
			[&_Manager]
			{
				return _Manager.f_ConstructActor(fg_Construct<CMyActor>());
			}
		)
	;
}

TCFuture<void> f_UseSharedMyActor()
{
	// A manager that has started destroying resolves this coroutine with that error
	TCActor<CMyActor> MyActor = co_await fg_GetSharedMyActor(fg_ConcurrencyManager());

	co_await MyActor(&CMyActor::f_Work);
	co_return {};
}
```

Singletons are actors, one per actor type per manager. Users of a shared actor release
their reference instead of destroying the actor. The wrapped result carries the error
for a manager that is already destroying, so awaiting it forwards that error without a
catch; outside a coroutine, unpacking the result throws it instead.

### Thread Creation From Lowered Threads

`fg_RunApp` serves Linux thread creation for lowered threads from its run loop through
`CRunLoopThreadSpawnServer`. See `../Core/Documentation/ThreadPriority.md` before holding one on
another run loop.

### Weak Actor References
```cpp
TCWeakActor<CMyActor> WeakRef = Actor;
if (auto StrongRef = WeakRef.f_Lock())
	co_await StrongRef(&CMyActor::f_Function);
```

### Async Generators
```cpp
TCAsyncGenerator<int32> f_GenerateNumbers()
{
	for (int32 i = 0; i < 10; ++i)
	{
		co_yield i;
		co_await fg_Timeout(0.1);
	}
}

TCFuture<void> f_ConsumeNumbers()
{
	for (auto iIterator = co_await f_GenerateNumbers().f_GetIterator(); iIterator;  co_await ++iIterator)
	{
		DConOut("Number: {}\n", *iIterator);
	}

	co_return {};
}
```

### Performance Optimization
- Use `f_DiscardResult()` when you don't need the result
- Batch operations when possible to reduce actor calls
- Use `TCFutureVector` for parallel operations
- Consider actor granularity - too many actors add overhead

<!-- End include: Malterlib/Concurrency/CLAUDE.md -->

<!-- End include: Malterlib/Core/CLAUDE.md -->

<!-- End include: CLAUDE.md -->
