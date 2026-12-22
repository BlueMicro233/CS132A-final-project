# CS132A-final-project

当前渲染器读取 `assets/bunny.obj`、`assets/lucy.obj`、`assets/tdsg.obj` 和`assets/daytime.hdr`，将三个模型并排以纯色绘制，并用 HDR 图像作为背景。

## 构建

项目依赖由 vcpkg manifest 安装。首次配置需要指定 vcpkg toolchain。

```powershell
$env:VCPKG_ROOT = "C:\Path\to\vcpkg"
cmake -S . -B build/vscode -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build/vscode --config Release
.\build\vscode\Release\main.exe
```
