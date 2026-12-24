# Beta3 · 几何建模、网格划分与网格统计（曹毅 / 成员3）

| 项 | 内容 |
|---|---|
| 对应成员 | 曹毅（成员 3，202400202059） |
| 分工 | 几何建模、网格划分、参数/工况设置、网格统计；功能测试、边界值测试 |
| 本阶段目标 | 打通“参数 → 空心圆筒 → Gmsh 三维网格 → 网格统计”链路，并实现 CAX8 轴对称网格生成模块 |
| 继承自 | Beta2（参数面板与插件入口） |

## 本阶段新增 / 修改

**源码 `src/`**
- `src/PluginPressurePipe/PressurePipeDialog.h/.cpp`：
  - `buildScript()`：生成 CAD/Mesher Python 脚本——外圆柱 `Pipe_Outer`、内圆柱 `Pipe_Inner`、`BooLOperation("Cut")` 布尔差、`Mesher.Gmsher`（3D、Tet、二阶、method 1、sizeFactor 1.0、minSize 2.0、maxSize 8.0、meshID 1、`startGenerationThread()`）；
  - `onGenerate()`：参数检查后提交脚本；
  - `queryMeshInfo()`：调用 `Mesh.getKernalCount()/getPointCount(i)/getCellCount(i)`，写入临时 JSON 并累计显示节点/单元总数；本 Beta 使用轮询（800 ms 起、每 500 ms 一次、最多约 15 秒）等待异步网格完成。
- `src/platform/MeshPy.h/.cpp`：`MeshData` 新增 `getKPointCountPy/getKCellCountPy` 导出；
- `src/python/Mesh.py`：新增 `getPointCount(index)`、`getCellCount(index)`；
- `src/python/inp_writer.py`：轴对称 CAX8 基准算例 `.inp` 生成（含内压载荷、端部轴向约束、`_wrap_entries` 每行 16 项换行、多轴向层连通性修复）；
- `src/python/validate.py`：几何/材料/载荷输入校验（ri>0、ro>ri、L>0、E>0、0<ν<0.5、p≥0）；
- `src/tests/test_inp_writer.py` + `run_tests.bat`：6 个基准算例生成测试。

**运行时 `app/`**
- 更新 `plugins/PluginPressurePipe.dll` 为 Beta3 版本；
- `app/Mesh.py` 替换为带 `getPointCount/getCellCount` 的版本（`MeshData.dll` 基线运行时已包含对应导出）。

## 运行

```bat
run.bat
```

## 验收现象

1. 菜单 **压力管道 → 压力管道应力分析** 打开对话框；
2. 保持默认参数（ri=50、ro=60、L=300）点击 **生成几何与网格**；
3. 状态区先显示“已提交几何建模与网格剖分命令……正在等待 Gmsh 网格生成完成并轮询节点/单元数……”；
4. 约 3 秒后图形窗口出现空心圆筒并显示网格（默认尺寸下约 2.7 万节点、2.3 万单元），结果区自动刷新为：

   ```
   【软件内网格统计】

   网格组件数 = 1
   节点总数 = ...
   单元总数 = ...
   ```

5. 点“有限元求解并验证”“解析解验证”“参数扫描”“导出报告”仍提示将在后续 Beta 接入；
6. 输入 ri ≥ ro（例如把内半径改为 60）再点“生成几何与网格”，弹出“内半径必须小于外半径”。

## Python 模块测试

```bat
cd /d D:\Software_Projects\Process\beta3_modeling_meshing_曹毅\src\tests
run_tests.bat
```

`test_inp_writer.py` 应 6/6 通过。

## 说明

- **路径不能含空格**：FastCAE 的 `GmshThread::generate()` 在 `gmsh.exe` 路径含空格时会把整条命令用一对引号包住，`QProcess` 无法启动 gmsh，表现为进度条一直走、不出网格；本 Beta 位于 `D:\Software_Projects\Process\...`（无空格）可正常启动。
- 下一阶段由成员 4（陈默）接入 CalculiX 求解与解析解对比验证。
