# Group Shifter - remapping core only
Target integration: Geode 6.1.0, Android ARM64. This is not an installable mod.
The pure C++17 planner accepts a set of all occupied IDs, including named-only and reference-only IDs. The caller must supply the verified game limit. Apply the mapping once to each original reference, never recursively. The tests use an illustrative limit of 9999, not a verified game constant.

Remaining integration: verify bindings and enumerate every typed group reference, vanilla names, spawn remap semantics, group parents and editor caches; implement transactional backup/undo and the left-side REMAP button with Move/Insert/Shift preview; compile and test on Android. Unknown reference formats must block application rather than be silently skipped.

Run tests: `c++ -std=c++17 test.cpp -o test && ./test`.
