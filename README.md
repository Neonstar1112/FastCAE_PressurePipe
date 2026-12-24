# Beta1 · 插件框架与菜单骨架（李克滋 / 组长）

| 项 | 内容 |
|---|---|
| 对应成员 | 李克滋（组长，202400202054） |
| 分工 | 项目规划、需求分析、进度管理；FastCAE 平台编译与插件架构设计 |
| 本阶段目标 | 让 FastCAE 能加载自定义插件并在菜单栏出现入口 |
| 继承自 | `../fastcae_clean`（上游原始 FastCAE 基线） |

## 本阶段新增 / 修改

**源码 `src/`**
- `src/PluginPressurePipe/pluginPressurePipeAPI.h`：`PRESSUREPIPEPLUGINAPI` 导出宏；
- `src/PluginPressurePipe/PressurePipePlugin.h/.cpp`：`PressurePipePlugin`（继承 `PluginBase`）、`Register()` 导出、`install()/uninstall()` 菜单注册；
- `src/platform/GeoCommandCommon.h`：平台编译兼容修复参考（MSVC 新工具集下 `std::binary_function` 已被 C++17 移除，改为普通仿函数，使 FastCAE 全量编译通过）。

**运行时 `app/`（相对干净基线）**
- `plugins/PluginPressurePipe.dll`：本阶段骨架插件（Qt 5.15.2 编译）；
- `FastCAE.ini`：`[Plugins]` 注册 `PluginPressurePipe.dll`，`WorkingDir` 指向本文件夹。

## 运行

```bat
run.bat
```

或直接运行 `app\FastCAE.exe`。启动后关闭版权确认窗口进入主界面。

## 验收现象

- 主界面菜单栏出现 **压力管道** 菜单，内含 **压力管道应力分析** 动作；
- 点击后弹出提示框：“压力管道应力分析插件已加载（Beta1：插件框架与菜单骨架）。下一阶段（Beta2）将接入参数对话框。”

## 说明

- 本阶段只做插件加载与菜单骨架，暂无对话框和任何计算功能。
- 下一阶段由成员 2（陈子杰）在此基础上接入参数面板。
