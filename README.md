Dcus External
-------------

A standalone Windows overlay built with ImGui and DirectX 11.

### Build
Open `Dcus External.sln` in Visual Studio 2022, select the `Release | x64`
configuration, and build. The output is a single self-contained EXE at
`x64\Release\Dcus External.exe`.

### Run
The EXE requires Administrator privileges to launch (UAC manifest embedded).
All assets (logos, icons, default theme) are compiled into the binary, so no
loose files are needed at runtime.
