"""解析解自动验证模块。

将 CalculiX 轴对称有限元解与 Lame 厚壁筒解析解进行对比，
量化内壁环向应力、外壁环向应力及沿壁厚分布的相对误差，
作为数值正确性验证（V&V）的核心逻辑。

不依赖 FastCAE，可独立运行。
"""
import os
import subprocess
import tempfile

from analytical import (
    hoop_stress_inner,
    hoop_stress_outer,
    lame_stress,
)
from frd_reader import parse_frd, hoop_stress_path
from inp_writer import write_axisymmetric_pipe


def run_ccx(inp_file, ccx_exe="ccx"):
    """运行 CalculiX 求解器。返回结果 .frd 文件路径。

    CalculiX 调用方式为 `ccx -i <jobname>`（jobname 不含 .inp 扩展名），
    输出与 jobname 同名的 .frd 文件。
    """
    workdir = os.path.dirname(os.path.abspath(inp_file))
    jobname = os.path.splitext(os.path.basename(inp_file))[0]
    subprocess.run(
        [ccx_exe, "-i", jobname],
        check=True,
        cwd=workdir,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    )
    frd_file = os.path.join(workdir, jobname + ".frd")
    if not os.path.exists(frd_file):
        raise FileNotFoundError("求解未生成结果文件: {}".format(frd_file))
    return frd_file


def verify(ri, ro, L, E, nu, p, n_r=8, ccx_exe="ccx", workdir=None):
    """执行一次完整验证，返回结果字典。

    返回字段：
    - fea_inner:   内壁环向应力 FEA 值
    - lame_inner:  内壁环向应力解析值
    - err_inner:   内壁相对误差
    - fea_outer / lame_outer / err_outer: 外壁对应量
    - max_err:     沿壁厚最大相对误差
    - path:        [(r, fea_theta, lame_theta), ...] 沿壁厚分布
    """
    with tempfile.TemporaryDirectory(dir=workdir) as td:
        inp_file = os.path.join(td, "pipe.inp")
        write_axisymmetric_pipe(ri, ro, L, E, nu, p, n_r=n_r, filename=inp_file)
        frd_file = run_ccx(inp_file, ccx_exe=ccx_exe)

        data = parse_frd(frd_file)
        nodes = data["nodes"]
        stress = data["stress"]

        # 中截面（z=L/2）沿壁厚路径
        path = hoop_stress_path(nodes, stress, L / 2.0)
        if not path:
            raise ValueError("未提取到有效应力路径，检查网格与结果")

        # 内壁与外壁采样（取路径端点附近）
        r_min, fea_inner = path[0]
        r_max, fea_outer = path[-1]

        lame_inner = hoop_stress_inner(ri, ro, p)
        lame_outer = hoop_stress_outer(ri, ro, p)

        err_inner = abs(fea_inner - lame_inner) / abs(lame_inner)
        err_outer = abs(fea_outer - lame_outer) / abs(lame_outer)

        # 沿壁厚逐点对比，求最大相对误差
        path_compare = []
        max_err = 0.0
        for r, fea_theta in path:
            lame_theta, _ = lame_stress(ri, ro, p, r)  # 返回 (sigma_theta, sigma_r)
            err = abs(fea_theta - lame_theta) / abs(lame_theta)
            max_err = max(max_err, err)
            path_compare.append((r, fea_theta, lame_theta))

    return {
        "fea_inner": fea_inner,
        "lame_inner": lame_inner,
        "err_inner": err_inner,
        "fea_outer": fea_outer,
        "lame_outer": lame_outer,
        "err_outer": err_outer,
        "max_err": max_err,
        "path": path_compare,
    }
