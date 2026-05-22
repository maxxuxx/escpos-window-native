# escpos-window-native

Windows ESC/POS native library for serial, TCP, and RAW Winspool printing

## Targets

- Native C++ library with C ABI exports
- P/Invoke friendly API for .NET Framework 3.5 x86 and x64 apps
- MSVC builds for Win32, x64, ARM, and ARM64
- Epson ESC/POS standard command builder with raw command escape hatch

## Build

Use a Visual Studio Developer PowerShell or Developer Command Prompt

```powershell
cmake --preset windows-msvc-x86
cmake --build build/x86 --config Release

cmake --preset windows-msvc-x64
cmake --build build/x64 --config Release

cmake --preset windows-msvc-arm
cmake --build build/arm --config Release

cmake --preset windows-msvc-arm64
cmake --build build/arm64 --config Release
```

For a DLL that does not require the MSVC runtime redistributable, use the static runtime presets

```powershell
cmake --preset windows-msvc-x86-static-runtime
cmake --build build/x86-static-runtime --config Release

cmake --preset windows-msvc-x64-static-runtime
cmake --build build/x64-static-runtime --config Release

cmake --preset windows-msvc-arm-static-runtime
cmake --build build/arm-static-runtime --config Release

cmake --preset windows-msvc-arm64-static-runtime
cmake --build build/arm64-static-runtime --config Release
```

Use the static runtime build first on Windows 7 machines that report `MSVCP140.dll` or `VCRUNTIME140.dll` is missing

`windows-msvc-arm` requires a Windows SDK that still includes 32-bit ARM desktop libraries

`windows-msvc-arm64` requires the MSVC ARM64 build tools and Windows SDK ARM64 libraries

Without presets

```powershell
cmake -S . -B build/x86 -G "Visual Studio 17 2022" -A Win32
cmake -S . -B build/x64 -G "Visual Studio 17 2022" -A x64
cmake -S . -B build/arm -G "Visual Studio 17 2022" -A ARM
cmake -S . -B build/arm64 -G "Visual Studio 17 2022" -A ARM64
cmake -S . -B build/x64-static-runtime -G "Visual Studio 17 2022" -A x64 -DESCPOS_MSVC_STATIC_RUNTIME=ON
```

## Test

```powershell
ctest --test-dir build/x64 -C Release --output-on-failure
```

## .NET 3.5 sample

Build `samples/dotnet35/EscposDotNet35Sample.csproj` with MSBuild that supports .NET Framework 3.5

Copy `escpos_native.dll` next to the sample executable before running

```powershell
msbuild samples\dotnet35\EscposDotNet35Sample.csproj /p:Configuration=Release /p:Platform=x86
msbuild samples\dotnet35\EscposDotNet35Sample.csproj /p:Configuration=Release /p:Platform=x64

EscposDotNet35Sample.exe
EscposDotNet35Sample.exe spooler "Printer Name"
```

The first command prints generated ESC/POS bytes to the console

The second command sends the bytes to a RAW spooler printer

## Public API shape

- `escpos_open_serial`
- `escpos_open_serial_ex`
- `escpos_open_tcp`
- `escpos_open_spooler`
- `escpos_write`
- `escpos_flush`
- `escpos_close`
- `escpos_command_*`

The C ABI uses fixed size integer types and `StdCall` on Windows for stable .NET Framework 3.5 P/Invoke.

`escpos_open_serial_ex` supports configured, direct, and auto serial open modes. Auto mode first tries normal serial configuration, then falls back to direct `CreateFile` based writes if the driver rejects `GetCommState`, `SetCommState`, or timeout setup. It also accepts DTR/RTS options for devices that require line signals.
