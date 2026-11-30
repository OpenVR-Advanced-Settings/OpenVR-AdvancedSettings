<a name="top"></a>
# How to contribute to OpenVR Advanced Settings

 > * [You found a bug or have a suggestion for improvement](#bug_improvement)
 > * [You wrote a patch](#patch)
 >   * [Building](#building)
 >   * [Formatting](#formatting)
 >   * [Style guide](#style)
 >   * [AI Contributions](#AI)
 > * [Additional License Requirements](#License)

<a name="bug_improvement"></a>
## You found a bug or have a suggestion for improvement

First, update to the newest release.

If the issue persists, look through the [issues page](https://github.com/OpenVR-Advanced-Settings/OpenVR-AdvancedSettings/issues) and see if there are any open issues relevant to yours. If there are, describe your issue in detail and why you think it's relevant to the already open issue. 

If there aren't any open issues relevant to yours, create a new issue and give as much detail as possible.

For bug reports include what you expect to happen, what happened, version number of the application, operating system, SteamVR version number (if possible) and any other information you find relevant.

For improvement requests include what you're expecting to do, why you want the feature this way, the problem that you're solving and any other information that you find relevant.

Include logs if possible. Logs can be found in `%APPDATA%\AdvancedSettings-Team\AdvancedSettings.log` on Windows.

<a name="patch"></a>
## You want to submit changes

<a name="building"></a>
### Building

If you haven't already, read the [build instructions](building.md). Your patch must build on all platforms without errors. Notice that different compilers have different warning messages, being able to successfully compile on one does not mean that all of them will pass. The pull request will be built on both Windows (msvc) and Linux (Clang).

<a name="formatting"></a>
### Formatting

This project uses `clang-format` (part of [LLVM](https://github.com/llvm/llvm-project/releases)) on all `*.cpp` and `*.h` files in the `src` directory, using the `.clang-format` file in the root of the repository.

You need clang-format **20 or later**, and **23** is recommended. Different major versions can format the same code slightly differently, so using 23 keeps your diffs free of unrelated formatting changes. See [Code formatting](building.md#code-formatting) in the build instructions for how to install it.

Before opening a pull request, format the lines you changed:

```bash
git clang-format --extensions cpp,h master
```

`git clang-format` needs Python 3 available as `python3`. On Windows, the python.org installer only provides `python`, so see [Code formatting](building.md#code-formatting) for a quick fix.

To check the whole tree without changing anything:

```bash
git ls-files 'src/*.cpp' 'src/*.h' | xargs clang-format --dry-run --Werror
```

Please keep formatting-only changes to code you didn't otherwise touch out of your pull request.

Most IDEs can run `clang-format` for you:

- **Visual Studio:** *Tools > Options > Text Editor > C/C++ > Code Style > Formatting*. Enable ClangFormat and point the custom path at your LLVM `clang-format.exe`. The copy bundled with Visual Studio may be a different version.
- **VS Code:** set `C_Cpp.clang_format_path` (or use clangd, which reads `.clang-format` automatically).
- **Qt Creator:** *Preferences > C++ > Code Style*, or the [Beautifier](https://doc.qt.io/qtcreator/creator-beautifier.html) plugin.

<a name="style"></a>
### Style guide

Currently, there are no directives for style other than `clang-format`.

<a name="AI"></a>
### AI Contributions

- No User Facing Generative content. I.E. you cannot use AI in producing translations, images, sounds etc, if the end user sees/interacts with it it should not be made with AI. The Use of tools to help code etc. is permissible.
- No AI generated PR's, This is mainly to ensure at least some human review and reduce support burden on maintainers.
- Please try to keep AI generated PR's to single issues, PR's may be flatly declined, as AI often will touch things without good reasons, limiting it to single issues should help reduce this.
- These are obviously subject to change as the field is rapidly evolving, but the rules are there to reduce true slop, and reduce the support burden.

<a name="License"></a>
## Licensing

By submitting a Pull Request to this Repo you are also granting a [GNU Lesser General Public License 3.0](https://opensource.org/licenses/lgpl-3.0.html) for your contributions to the project for the github user https://github.com/ykeara/ for the purpose of distributing on platforms such as Steam. If you have any questions or concerns, about this clause please email ykeara1@gmail.com BEFORE you submit your pull request.
