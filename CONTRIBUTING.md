# Contributing to Romano

Romano builds on the work of the [Azahar](https://github.com/azahar-emu/azahar) and [Citra](https://citra.azahar-emu.org/) contributors. Open pull requests against `main` in [ProjectBarista/Romano](https://github.com/ProjectBarista/Romano).

## Reporting an issue

Search the [issue tracker](https://github.com/ProjectBarista/Romano/issues) for an existing report. Include the Romano version or commit, operating system and steps to reproduce the problem. For a GamePad issue, include the Barista version and say whether it also occurs with GamePad support turned off. Redact personal information, network credentials and console identifiers from logs. Keep game files, keys and system data private.

## Submitting a change

- Start a branch from the current `main` and keep the change focused. Preserve upstream copyright notices, authorship and license terms. When cherry-picking from Azahar, use `git cherry-pick -x` to record the original commit.
- Use the existing style in the affected files. The C++ formatting rules are in [src/.clang-format](src/.clang-format).
- Explain what the change fixes, how to exercise it and what you observed. Include the operating system, build configuration and any checks you could not run. For CPU, GPU or system library changes, include relevant test results comparing expected and observed behavior.
- Review every change, understand the code and take responsibility for it. If AI generated a substantial part, identify the affected code and describe how you tested it. See [Romano's AI policy](AI-POLICY.md) for details.
