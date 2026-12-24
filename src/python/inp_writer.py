"""CalculiX 基准模型 .inp 生成模块。

生成厚壁圆筒在内压作用下的二维轴对称（CAX8）有限元网格，
用于与 Lame 解析解进行数值正确性验证（V&V 基准算例）。

约定：
- 单位制：mm / N / MPa（应力输出单位即 MPa）
- 网格：壁厚方向 n_r 个单元，轴向 n_z 个单元，二阶四边形 CAX8
- 载荷：内壁（r=ri）施加均匀内压 p（*DLOAD，正压力指向材料内部）
- 边界：两端 z=0 与 z=L 约束轴向位移，近似无限长圆筒（平面应变）
"""


def build_axisymmetric_mesh(ri, ro, L, n_r, n_z):
    """生成轴对称网格节点与单元。

    返回 (nodes, elements)：
    - nodes:  字典 {节点号: (r, z)}，节点号从 1 开始
    - elements: 列表 [(el号, [8 个节点号])]，单元号从 1 开始
    """
    nodes = {}
    nid = 0
    # 每层 (n_r*2+1) 个节点，共 (n_z*2+1) 层
    for j in range(2 * n_z + 1):
        z = L * j / (2 * n_z)
        for i in range(2 * n_r + 1):
            r = ri + (ro - ri) * i / (2 * n_r)
            nid += 1
            nodes[nid] = (r, z)

    elements = []
    eid = 0
    for j in range(n_z):
        for i in range(n_r):
            eid += 1
            # 单元左下角节点在网格中的行/列下标
            # 每个单元跨 2 行 2 列，故轴向层 j 的起始行下标为 2*j
            bl = (2 * j) * (2 * n_r + 1) + i * 2 + 1    # 节点1 (r_min, z_min)
            # CAX8 节点顺序：1 2 3 4 为角点，5 6 7 8 为中点
            n1 = bl
            n2 = bl + 2                                 # (r_max, z_min)
            n3 = bl + 2 + (2 * n_r + 1) * 2             # (r_max, z_max)
            n4 = bl + (2 * n_r + 1) * 2                 # (r_min, z_max)
            n5 = bl + 1                                 # 底边中点
            n6 = bl + 2 + (2 * n_r + 1)                 # 右边中点
            n7 = bl + 1 + (2 * n_r + 1) * 2             # 顶边中点
            n8 = bl + (2 * n_r + 1)                     # 左边中点
            elements.append((eid, [n1, n2, n3, n4, n5, n6, n7, n8]))

    return nodes, elements


def _inner_edge_elements(n_r, n_z):
    """返回内壁（r=ri，面 P4）所在单元的编号列表。"""
    return [j * n_r + 1 for j in range(n_z)]


def _format(value):
    """按 CalculiX 兼容的科学计数法格式化浮点数。"""
    return "{:.8E}".format(float(value))


def _wrap_entries(entries, per_line=16):
    """将编号列表按每行最多 per_line 个条目换行，返回行列表。"""
    entries = list(entries)
    lines = []
    for i in range(0, len(entries), per_line):
        lines.append(",".join(str(e) for e in entries[i:i + per_line]))
    return lines


def write_axisymmetric_pipe(ri, ro, L, E, nu, p, n_r=8, n_z=1, filename="pipe.inp"):
    """生成厚壁圆筒轴对称基准算例 .inp 文件。

    参数：
    - ri, ro, L：内半径、外半径、长度 (mm)
    - E, nu：弹性模量 (MPa)、泊松比
    - p：内压 (MPa)
    - n_r, n_z：壁厚方向、轴向单元数
    - filename：输出 .inp 路径
    """
    nodes, elements = build_axisymmetric_mesh(ri, ro, L, n_r, n_z)
    inner_els = _inner_edge_elements(n_r, n_z)

    lines = []
    lines.append("*NODE, NSET=NALL")
    for nid in sorted(nodes):
        r, z = nodes[nid]
        lines.append("{},{},{}".format(nid, _format(r), _format(z)))

    lines.append("*ELEMENT, TYPE=CAX8, ELSET=EALL")
    for eid, conn in elements:
        lines.append(",".join([str(eid)] + [str(n) for n in conn]))

    # 内壁单元集（用于施加内压）
    lines.append("*ELSET, ELSET=EINNER")
    lines.extend(_wrap_entries(inner_els))

    # 材料：线弹性各向同性
    lines.append("*MATERIAL, NAME=STEEL")
    lines.append("*ELASTIC")
    lines.append("{}, {}".format(_format(E), _format(nu)))

    # 截面：轴对称实体
    lines.append("*SOLID SECTION, ELSET=EALL, MATERIAL=STEEL")

    # 边界条件：两端约束轴向位移（近似平面应变 / 无限长筒）
    # z = 0 端节点
    z0_nodes = [nid for nid, (r, z) in nodes.items() if abs(z - 0.0) < 1e-12]
    zL_nodes = [nid for nid, (r, z) in nodes.items() if abs(z - L) < 1e-12]
    lines.append("*NSET, NSET=NZ0")
    lines.extend(_wrap_entries(sorted(z0_nodes)))
    lines.append("*NSET, NSET=NZL")
    lines.extend(_wrap_entries(sorted(zL_nodes)))
    lines.append("*BOUNDARY")
    for n in sorted(z0_nodes):
        lines.append("{}, 2, 2, 0.0".format(n))
    for n in sorted(zL_nodes):
        lines.append("{}, 2, 2, 0.0".format(n))

    # 载荷步：内压作用于内壁（面 P4，正压力指向材料内部）
    lines.append("*STEP")
    lines.append("*STATIC")
    lines.append("*DLOAD")
    for e in inner_els:
        lines.append("{}, P4, {}".format(e, _format(p)))

    lines.append("*NODE FILE")
    lines.append("U, S")
    lines.append("*EL FILE")
    lines.append("S")
    lines.append("*END STEP")

    with open(filename, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")

    return filename
