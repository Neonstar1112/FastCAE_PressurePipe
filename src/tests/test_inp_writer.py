"""inp_writer 模块单元测试。"""
import sys
import os
import tempfile

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "src"))

from inp_writer import build_axisymmetric_mesh, write_axisymmetric_pipe


def test_mesh_node_count():
    # n_r=2, n_z=1 => (2*2+1)*(2*1+1)=5*3=15 节点
    nodes, elements = build_axisymmetric_mesh(50, 60, 300, n_r=2, n_z=1)
    assert len(nodes) == 15
    assert len(elements) == 2


def test_mesh_radius_bounds():
    nodes, _ = build_axisymmetric_mesh(50, 60, 300, n_r=4, n_z=1)
    rs = [coord[0] for coord in nodes.values()]
    assert abs(min(rs) - 50.0) < 1e-9
    assert abs(max(rs) - 60.0) < 1e-9


def test_mesh_element_connectivity():
    # 每个单元 8 节点，节点号都在合法范围内
    nodes, elements = build_axisymmetric_mesh(50, 60, 300, n_r=3, n_z=2)
    max_nid = max(nodes)
    for eid, conn in elements:
        assert len(conn) == 8
        assert len(set(conn)) == 8
        for n in conn:
            assert 1 <= n <= max_nid


def test_mesh_axial_layer_connectivity():
    # 多轴向层时，各单元应恰好跨越一个轴向层，且不重叠（回归测试：曾因 bl 行偏移错误导致层间重叠）
    L = 300
    n_r = 3
    n_z = 2
    nodes, elements = build_axisymmetric_mesh(50, 60, L, n_r=n_r, n_z=n_z)
    layer_h = L / n_z  # 每层轴向高度 150
    # 按单元编号顺序，轴向层从低到高排列
    for j in range(n_z):
        for i in range(n_r):
            eid = j * n_r + i
            conn = elements[eid][1]
            zs = [nodes[n][1] for n in conn]
            zmin, zmax = min(zs), max(zs)
            assert abs(zmin - j * layer_h) < 1e-9, "层 {} 下边界错误".format(j)
            assert abs(zmax - (j + 1) * layer_h) < 1e-9, "层 {} 上边界错误".format(j)


def test_write_inp_structure():
    with tempfile.TemporaryDirectory() as td:
        f = os.path.join(td, "pipe.inp")
        write_axisymmetric_pipe(50, 60, 300, 200000, 0.3, 10, n_r=4, n_z=1, filename=f)
        content = open(f, encoding="utf-8").read()

        # 关键关键字齐全
        for kw in ["*NODE", "*ELEMENT", "CAX8", "*MATERIAL", "*ELASTIC",
                   "*SOLID SECTION", "*BOUNDARY", "*DLOAD", "P4", "*END STEP"]:
            assert kw in content, "缺少关键字: {}".format(kw)

        # 载荷值为正（内压指向材料内部）
        assert "1.00000000E+01" in content


def test_write_inp_boundary_dof():
    # 两端约束轴向自由度（DOF=2）
    with tempfile.TemporaryDirectory() as td:
        f = os.path.join(td, "pipe.inp")
        write_axisymmetric_pipe(50, 60, 300, 200000, 0.3, 10, n_r=4, n_z=2, filename=f)
        content = open(f, encoding="utf-8").read()
        assert ", 2, 2, 0.0" in content


if __name__ == "__main__":
    tests = [v for k, v in sorted(globals().items()) if k.startswith("test_")]
    passed = 0
    for t in tests:
        try:
            t()
            passed += 1
            print(f"PASS  {t.__name__}")
        except AssertionError as e:
            print(f"FAIL  {t.__name__}: {e}")
    print(f"\n{passed}/{len(tests)} 通过")
