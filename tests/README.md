# Tests and local checks

**English | [ไทย](README.th.md) | [简体中文](README.zh-CN.md)**

The checks in this folder are meant to catch things that can be verified reliably: build configuration, Android platform requirements, native binary details, exported symbols and tests that exercise real project code. They deliberately avoid rules that guess how a feature should be implemented. Those rules tend to become wrong as the code changes.

## One command for the test suite

Run these from the repository root:

```powershell
# Quick check for everyday development
python tests/check.py

# Run the full local test set
python tests/check.py --full

# Run the stricter release checks
python tests/check.py --release
```

You can also run one stage on its own:

```powershell
python tests/check.py --stage compliance
python tests/check.py --stage platform
python tests/check.py --stage abi
python tests/check.py --stage apk
python tests/check.py --stage native
python tests/check.py --stage jvm
python tests/check.py --stage lint
```

The quick check is intended for normal day-to-day work. The full and release runs take longer because they compile and execute additional tests.

## What gets checked?

| Stage | File | What it checks |
|---|---|---|
| 1 — Compliance | `checks/compliance.py` | Required license and notice files, excluded game assets and commercial fonts, ignored local files, accidental secrets or machine-specific paths, and the line endings of `gradlew`. |
| 2 — Android platform | `checks/platform.py` | Both ABIs, the pinned NDK, native packaging settings, Android manifest requirements, the game-data index and the MonetLoader package. |
| 3 — Native ABI | `checks/binary_abi.py` | ELF architecture for both ABIs; all 537 entries in `Symbols.def`; exported JNI methods; no `TEXTREL`; allowed `DT_NEEDED` dependencies; and 16 KB page-alignment information for Android 15 and newer. |
| 4 — APK | `checks/apk_verify.py` | APK contents and native libraries, the compiled manifest through `aapt2`, ZIP alignment through `zipalign`, and signing through `apksigner`. |
| 5 — Tests and lint | `checks/runners.py` | Native C++ tests, Gradle JVM unit tests and, when requested, Android Lint. |

The exact checks are kept in the Python files above. Read those files when you need to know which command or binary is being inspected.

## Native and JVM tests

The native test project lives in `tests/native/`. It builds on the host with CMake, Ninja and CTest; it is not packaged into the Android APK. The current suite covers protocol and BitStream handling, packet capture/replay, client-side core logic and selected comparisons with the open.mp reference source.

On WSL or Linux, you can run it directly:

```bash
sh tests/native/run.sh
```

JVM unit tests use the normal Gradle task:

```bash
./gradlew testDebugUnitTest
```

The test runner in `tests/check.py --full` invokes both sets for you.

## CEF checks

The `tests/cef/` folder contains protocol known-answer tests, logic checks and browser-related regression tests for the `omp-cef` integration. The main entry point is:

```bash
tests/cef/verify_all.sh
```

Some CEF checks need the relevant native build or a connected test device. Check the script output for skipped tests rather than treating a skip as a pass.

## Before making a change

Run the quick check before you start if you want a baseline. After changing code, run it again. Use `--full` for changes touching native logic, networking, game integration or Java-side behaviour. Run `--release` before preparing a release build.

A passing automated check does not replace testing in the game. It means the checks covered by the suite passed on the current machine.

## Source credit

This test suite belongs to the SA-MP Mobile working tree based on [siwode1/samp-mobile](https://github.com/siwode1/samp-mobile/). Keep the project's source attribution and the notices for third-party code when changing or redistributing it. See the repository-root [NOTICE](../NOTICE).
