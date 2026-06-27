# WeatherStation

微型气象站数据系统，使用 Qt Widgets + Qt Charts 实现桌面界面。

## 环境

- Qt 6.11.1 MinGW 64-bit
- CMake 3.30+
- Ninja
- VSCode 插件：C/C++、CMake Tools

本项目已经包含 `CMakePresets.json` 和 `.vscode` 配置，默认使用本机安装路径：

```text
C:\Qt\6.11.1\mingw_64
C:\Qt\Tools\mingw1310_64
```

## 构建

```powershell
C:\Qt\Tools\CMake_64\bin\cmake.exe --preset qt-mingw-debug
C:\Qt\Tools\CMake_64\bin\cmake.exe --build --preset qt-mingw-debug
```

生成的程序在：

```text
build\qt-mingw-debug\WeatherStation.exe
```

## VSCode 运行

打开项目文件夹后，选择 `Run WeatherStation` 调试配置即可。运行前会自动执行构建任务。

## 数据文件

程序运行时会在项目根目录生成：

- `weather_data.txt`
- `data_validation.log`

它们是运行数据和日志，已经加入 `.gitignore`，不会上传到 Git。
