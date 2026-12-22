# CS132A-final-project

## TODO
- [x] 基本 GL 环境
- [x] obj 加载
- [ ] BVH 加速结构
  - [ ] 中点法
  - [ ] SAH
- [ ] 实时 as 方案切换
- [x] compute shader 路径追踪
  - [x] w/ brute-force 遍历
  - [ ] w/ BVH 遍历 
- [ ] UI
- [ ] 其它小功能
  - [ ] 键鼠控制
  - [ ] 统计信息

## 构建

项目依赖由 vcpkg manifest 安装。首次配置需要指定 vcpkg toolchain。

```powershell
$env:VCPKG_ROOT = "C:\Path\to\vcpkg"
cmake -S . -B build/vscode -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build/vscode --config Release
.\build\vscode\Release\main.exe
```
