# CS132A-final-project

## 构建
```powershell
$env:VCPKG_ROOT = "C:\path\to\vcpkg"
cmake -S . -B build/vcpkg -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build/vcpkg --config Release
.\build\vcpkg\Release\main.exe
```
