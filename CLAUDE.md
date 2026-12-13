# dilemma

Hook DLL for SOUND VOLTEX that adds various improvements.

## Code rules

1. **No comments in code.** No inline comments, docblocks or commented-out code in C++, PowerShell or CMake. Names,
   types and small functions carry the meaning: when code needs explaining, rename or extract until it reads on its
   own, and give every magic number a named `constexpr` (shared unit constants live in `src/core/units.h`).
   `CLAUDE.md` and `README.md` are the only prose files.
2. **The C++ Core Guidelines apply, and `.clang-tidy` enforces them.** Findings are fixed in the code: `NOLINT` never
   appears. A check that does not fit the project is turned off for the whole project in `.clang-tidy`, and every
   disabled check is off by design: it conflicts with COM, the game's ABI or the hooks (COM objects own themselves
   through their reference count; hook state lives in globals the detours reach), with speed (unchecked indexing), or
   with the style that `.clang-format` and rule 7 set. `tests/.clang-tidy` turns the magic-number checks off in
   `tests/`, where rule 8 wants literal expected values.
3. **Small, cohesive units.** Functions stay inside the limits `.clang-tidy` sets for `readability-function-size`
   (40 lines, 30 statements, nesting 3) and `readability-function-cognitive-complexity` (15). A function of our own
   design takes at most four parameters and bundles more into a `struct`; the limit of eight in `.clang-tidy` exists
   for COM methods and hooked game functions, whose signatures are fixed. A source file holds one concern and stays
   under 600 lines.
4. **Unsafe operations live at the boundary.** `reinterpret_cast`, unions and C varargs appear only in `src/core/`
   and `src/hook/`, in small functions that take and return typed values: `address_of`, `function_at`, `pointer_at`,
   `read` and `write` in `core/memory.h`, and `module_base`, `export_of`, `code_pointer`, the `inline_hook_*`
   functions, `replace_pointer`, `redirect_call` and `replace_import` in `hook/game_module.h`. Features and games
   call those. `scripts/lint.ps1` enforces the boundary, and `tests/boundary_test.cpp` tests the wrappers.
   Calls into game code that pass arguments in registers go through the naked thunks in `hook/register_calls.h`,
   which hand back the game's result register as their return value. `scripts/lint.ps1` rejects inline assembly
   that stores into a variable: clang-tidy's `misc-const-correctness` cannot see that write, and its fix makes the
   variable `const` so the compiler returns the initial value.
5. **Ownership is explicit.** Every resource has one owner that releases it: the reference count for COM objects,
   standard containers and `std::unique_ptr` for memory. Raw pointers observe.
6. **No exception leaves a function the game or a COM client calls.** COM methods are `noexcept` and turn
   `std::bad_alloc` into an `HRESULT` with `out_of_memory_as_error`. Detours and thread entry points do not throw.
7. **Naming:** types `CamelCase`; functions, variables, constants and enumerators `snake_case`; private and protected
   members `m_`; globals `g_`. Names fixed by the game or an SDK keep their spelling: game RTTI class names used as
   namespaces (`CBaseScene`), COM methods, `DllMain`, and the ASIO SDK's `asioDrivers` and `loadAsioDriver`.
8. **Logic is tested red/green with Catch2.** Logic that needs no game lives in `dilemma_core`, and each of its
   behaviours has a test in `tests/`. A new behaviour or a bug fix starts with its test: watch it fail for the
   expected reason, then make it pass. A test case is named as a sentence stating the behaviour, and its expected
   values are literals worked out by hand, never values computed by the code under test; cases that share a shape go
   in one `GENERATE(table<...>)`. The suite runs in random order and in a few seconds.
9. **A change is done when it is green:** `scripts/build.ps1` builds at `/W4 /WX` and passes every test,
   `scripts/lint.ps1` passes (comments, dashes, the unsafe-operation boundary, file length, documentation files and
   clang-format over `src/` and `tests/`), `scripts/tidy.ps1` passes every check enabled in `.clang-tidy` (`-Path`
   limits a run to given files, `-Fix` applies fixes), and a change a player can see is checked in the game.
10. **Never add dead code.** Every symbol added has a caller in the same change.

## Repository rules

11. **Dependencies come from vcpkg in manifest mode** (`vcpkg.json`). Reach for a maintained library before writing
    something yourself.
12. **Tracked files carry nothing from one machine.** No absolute paths, drive letters, user or machine names. Build
    output, logs and captures are gitignored.
13. **Never use em-dashes or en-dashes** (characters or HTML entities) anywhere.
