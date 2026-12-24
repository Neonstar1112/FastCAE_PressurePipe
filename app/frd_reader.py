"""CalculiX 结果文件 .frd 解析模块。

从 .frd 中提取节点坐标、位移与应力分量，供解析解自动验证使用。

.frd 为定宽格式：数据行以 " -1" 开头，节点号占 10 列（I10），
每个数值占 12 列（E12.5）。段标记：2C=节点，3C=单元，结果块头为
"-4 DISP"/"-4 STRESS"，"-5" 行为分量名描述行。

约定（轴对称 CAX8 结果分量映射）：
- SXX = 径向应力 σ_rr
- SYY = 轴向应力 σ_zz
- SZZ = 环向应力 σ_θθ（与 Lame 解对比的目标量）
- SXY = 剪应力 τ_rz
"""
import re


def _parse_fixed(line, ncomp):
    """解析定宽数据行：节点号(I10) + ncomp 个数值(E12.5)。"""
    nid = int(line[3:13])
    values = []
    pos = 13
    for _ in range(ncomp):
        field = line[pos:pos + 12].strip()
        values.append(float(field) if field else 0.0)
        pos += 12
    return nid, values


def parse_frd(filename):
    """解析 .frd 文件。

    返回字典：
    {
      "nodes":  {节点号: [x, y, z]},
      "elements": {单元号: [节点号...]},
      "disp":   {节点号: [d1, d2, d3, ...]},
      "stress": {节点号: [sxx, syy, szz, sxy, syz, szx]},
    }
    """
    nodes = {}
    elements = {}
    disp = {}
    stress = {}

    mode = None      # None | "nodes" | "elements" | "disp" | "stress"
    ncomp = 0
    pending_elem = None   # 单元段中 -1 头行携带的单元号

    with open(filename, encoding="utf-8", errors="replace") as f:
        lines = f.readlines()

    for raw in lines:
        stripped = raw.strip()
        if not stripped:
            continue

        # 结果块头： -4 DISP/STRESS/ERROR/... <ncomp> 1
        if stripped.startswith("-4"):
            m = re.match(r"-4\s+DISP\s+(\d+)", stripped)
            if m:
                mode = "disp"
                ncomp = int(m.group(1))
            else:
                m = re.match(r"-4\s+STRESS\s+(\d+)", stripped)
                if m:
                    mode = "stress"
                    ncomp = int(m.group(1))
                else:
                    # 其他结果块（如 -4 ERROR、-4 TOSTRAIN），跳过其数据行
                    mode = None
            continue

        # 分量描述行： -5 SXX ... （跳过）
        if stripped.startswith("-5"):
            continue

        # 段终止/结果上下文标记
        if stripped.startswith("-3") or stripped.startswith("1PSTEP") or stripped.startswith("100C"):
            continue

        # 数据行： -1 ...
        if stripped.startswith("-1"):
            if mode == "stress":
                nid, vals = _parse_fixed(raw, ncomp)
                stress[nid] = vals
            elif mode == "disp":
                nid, vals = _parse_fixed(raw, ncomp)
                disp[nid] = vals
            elif mode == "nodes":
                nid, vals = _parse_fixed(raw, 3)
                nodes[nid] = vals
            elif mode == "elements":
                # 单元头行： -1 <elem_num> <type_code> ...，单元号供随后的 -2 连通行使用
                tokens = stripped.split()
                if len(tokens) >= 2:
                    pending_elem = int(tokens[1])
            continue

        # 单元连通行： -2 <n1> <n2> ...（无单元号，紧跟 -1 头行之后）
        if stripped.startswith("-2"):
            if mode == "elements" and pending_elem is not None:
                tokens = stripped.split()
                conn = [int(v) for v in tokens[1:]]
                elements[pending_elem] = conn
                pending_elem = None
            continue

        # 段标记： 1C / 2C / 3C / 100C ...（后两者带计数字段，故用正则匹配前缀）
        m = re.match(r"(\d+)C", stripped)
        if m:
            num = int(m.group(1))
            if num == 2:
                mode = "nodes"
            elif num == 3:
                mode = "elements"
            elif num == 100:
                mode = None  # 结果段，具体由 -4 决定
            continue

    return {
        "nodes": nodes,
        "elements": elements,
        "disp": disp,
        "stress": stress,
    }


def hoop_stress_path(nodes, stress, z_target, tol=1e-6):
    """提取指定轴向位置 z=z_target 上沿径向的环向应力分布。

    返回按 r 升序排列的 [(r, sigma_theta), ...] 列表。
    """
    path = []
    for nid, coord in nodes.items():
        x, y = coord[0], coord[1]
        if abs(y - z_target) > tol:
            continue
        if nid not in stress:
            continue
        s = stress[nid]
        if len(s) < 3:
            continue
        sigma_theta = s[2]  # SZZ 为环向应力
        path.append((x, sigma_theta))
    path.sort(key=lambda t: t[0])
    return path
