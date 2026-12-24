# Beta4 · 求解器集成与解析解验证（陈默 / 成员4）

| 项 | 内容 |
|---|---|
| 对应成员 | 陈默（成员 4，202400202056） |
| 分工 | CalculiX 求解器集成、计算功能开发；工程计算正确性验证；有限元验证的 GUI 集成 |
| 本阶段目标 | 串联“生成 `.inp` → CalculiX 求解 → 解析 `.frd` → 与 Lame 解逐点对比 → JSON 回传界面” |
| 继承自 | Beta3（几何建模、Gmsh 网格与网格统计） |

## 本阶段新增 / 修改

**源码 `src/PluginPressurePipe/`**
- `PressurePipeDialog.h/.cpp` 在 Beta3 基础上增加：
  - “有限元求解并验证”按钮 `onSolve()`：校验 `ri<ro` 与 `ccx.exe` 路径 → `buildSolveScript()` 生成并提交脚本 → 读取 `%TEMP%/fastcae_pressure_pipe_result.json` → 格式化结果文本；
  - `buildSolveScript()`：`res = verifier.verify(ri, ro, L, E, nu, p, n_r=..., ccx_exe=r"...")`，将 `fea_inner / lame_inner / err_inner / fea_outer / lame_outer / err_outer / max_err / path` 写入 JSON；
  - “解析解验证”按钮 `onVerify()`：直接按 Lame 厚壁筒公式给出内外壁环向应力；
  - 结果区显示基准网格层数、节点数 `3*(2*n_r+1)`、单元数 `n_r`、内外壁 FEA/Lame/相对误差、沿壁厚最大误差与 `max_err<1%` 结论。

**源码 `src/python/`**
- `analytical.py`：Lame 厚壁筒解、薄壁筒解、闭口轴向应力、von Mises；
- `inp_writer.py`：轴对称 CAX8 基准算例网格与边界/载荷；
- `frd_reader.py`：CalculiX `.frd` 解析与沿壁厚应力路径提取；
- `verifier.py`：`verify(...)` 全流程编排（临时目录生成 `.inp` → 调用 `ccx.exe` → 解析 `.frd` → 与 Lame 解逐点对比）；
- `validate.py`：输入校验；
- `src/tests/`：`test_analytical.py`（12）、`test_inp_writer.py`（6）、`test_frd_reader.py`（4）与 `run_tests.bat`。

**运行时 `app/`（相对 Beta3 新增）**
- 更新 `plugins/PluginPressurePipe.dll` 为 Beta4 版本；
- 拷入 `analytical.py`、`frd_reader.py`、`inp_writer.py`、`verifier.py` 到运行目录，供 FastCAE 内嵌 Python 的 `verifier.verify(...)` 调用；
- 内置 `app/bin/ccx.exe`（CalculiX 2.21），`findCCX()` 会自动探测并填入求解器路径；
- 保留 Beta3 的网格生成与 `Mesh.py` 扩展。

## 运行

```bat
run.bat
```

## 验收现象

1. 打开对话框后，“求解器 ccx.exe”自动带出 `...\beta4_solver_verification_陈默\app\bin\ccx.exe`；
2. 保持默认参数（ri=50、ro=60、L=300、E=200000、ν=0.3、p=10、n_r=8），点击 **有限元求解并验证**；
3. 求解期间光标变为等待状态，数秒后结果区显示：

   ```
   【有限元求解 + 解析解验证】

   基准网格（轴对称 CAX8，壁厚方向 8 层）：
     节点数 = 51，单元数 = 8

   内壁环向应力：FEA = 55.4446 MPa，Lame = 55.4545 MPa，相对误差 = 0.018%
   外壁环向应力：FEA = 45.4469 MPa，Lame = 45.4545 MPa，相对误差 = 0.017%
   沿壁厚最大相对误差 = 0.018%

   结论：最大误差 < 1%，数值验证通过。
   ```

4. 点击 **解析解验证** 显示：

   ```
   【Lame 解析解（厚壁圆筒，环向应力）】

   内壁 σθ(ri) = 55.4545 MPa
   外壁 σθ(ro) = 45.4545 MPa
   ```

5. “生成几何与网格”仍可正常划分并统计网格；“参数扫描”“导出报告”弹“将在 Beta5 接入”；
6. 把 `ccx.exe` 路径清空后点求解，弹出“求解器未找到”。

## Python 模块测试与端到端验证

```bat
cd /d D:\Software_Projects\Process\beta4_solver_verification_陈默\src\tests
run_tests.bat
```

结果应为 `test_analytical.py` 12/12、`test_inp_writer.py` 6/6、`test_frd_reader.py` 4/4 全部通过。

## 说明

- 求解脚本中 `ccx_exe` 使用绝对路径（`verifier.run_ccx` 在临时目录中启动子进程，相对路径会找不到文件）。
- 下一阶段由成员 5（李海阳）加入参数扫描曲线与报告导出，形成最终版 Beta5。
