"""frd_reader 模块单元测试。

使用与 CalculiX 一致的定宽 .frd 格式构造样本数据。
"""
import sys
import os
import tempfile

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "src"))

from frd_reader import parse_frd, hoop_stress_path


def _data_line(nid, values):
    """构造定宽数据行： ' -1' + I10 节点号 + E12.5 数值。"""
    s = " -1{:10d}".format(nid)
    for v in values:
        s += "{:12.5E}".format(v)
    return s + "\n"


def _make_sample_frd():
    """构造一份含 6 节点 + 应力结果的 .frd 文本。

    节点 1/2/3 位于中截面 z=150（r=50/55/60），
    节点 4/5/6 位于 z=0。
    """
    nodes = [
        (1, 50.0, 150.0, 0.0),
        (2, 55.0, 150.0, 0.0),
        (3, 60.0, 150.0, 0.0),
        (4, 50.0, 0.0, 0.0),
        (5, 55.0, 0.0, 0.0),
        (6, 60.0, 0.0, 0.0),
    ]
    # 环向应力 SZZ 随 r 递减：内壁 55.4545，外壁 45.4545
    stresses = {
        1: [-10.0, 22.7273, 55.4545, 0.0, 0.0, 0.0],
        2: [-5.0, 22.7273, 50.0, 0.0, 0.0, 0.0],
        3: [0.0, 22.7273, 45.4545, 0.0, 0.0, 0.0],
        4: [-10.0, 22.7273, 55.4545, 0.0, 0.0, 0.0],
        5: [-5.0, 22.7273, 50.0, 0.0, 0.0, 0.0],
        6: [0.0, 22.7273, 45.4545, 0.0, 0.0, 0.0],
    }

    lines = ["    1C\n", "    1UDATE             1\n"]
    lines.append("    2C                            6                                     1\n")
    for nid, x, y, z in nodes:
        lines.append(_data_line(nid, [x, y, z]))
    lines.append("    3C                             1                                     1\n")
    lines.append(" -2         1         3         1         2         3         4         5         6\n")
    lines.append("  100CL  101 1.000000000           6                     0    1           1\n")
    lines.append(" -4  DISP        4    1\n")
    for nid, _, _, _ in nodes:
        lines.append(_data_line(nid, [0.0, 0.0, 0.0, 0.0]))
    lines.append(" -4  STRESS      6    1\n")
    for nid in [1, 2, 3, 4, 5, 6]:
        lines.append(_data_line(nid, stresses[nid]))
    lines.append(" 9999\n")
    return "".join(lines)


def test_parse_nodes():
    with tempfile.NamedTemporaryFile("w", suffix=".frd", delete=False, encoding="utf-8") as f:
        f.write(_make_sample_frd())
        name = f.name
    data = parse_frd(name)
    os.unlink(name)
    assert len(data["nodes"]) == 6
    assert abs(data["nodes"][1][0] - 50.0) < 1e-6


def test_parse_stress():
    with tempfile.NamedTemporaryFile("w", suffix=".frd", delete=False, encoding="utf-8") as f:
        f.write(_make_sample_frd())
        name = f.name
    data = parse_frd(name)
    os.unlink(name)
    assert len(data["stress"]) == 6
    # 节点1 的环向应力 SZZ = 55.4545
    assert abs(data["stress"][1][2] - 55.4545) < 1e-4


def test_parse_disp():
    with tempfile.NamedTemporaryFile("w", suffix=".frd", delete=False, encoding="utf-8") as f:
        f.write(_make_sample_frd())
        name = f.name
    data = parse_frd(name)
    os.unlink(name)
    assert 1 in data["disp"]


def test_hoop_stress_path_midplane():
    with tempfile.NamedTemporaryFile("w", suffix=".frd", delete=False, encoding="utf-8") as f:
        f.write(_make_sample_frd())
        name = f.name
    data = parse_frd(name)
    os.unlink(name)
    path = hoop_stress_path(data["nodes"], data["stress"], 150.0)
    # 中截面 z=150 有 3 个节点（r=50,55,60），按 r 升序
    assert len(path) == 3
    rs = [r for r, _ in path]
    assert rs == sorted(rs)
    assert abs(rs[0] - 50.0) < 1e-6
    assert abs(rs[-1] - 60.0) < 1e-6
    # 内壁环向应力最大（单调递减）
    thetas = [s for _, s in path]
    assert thetas[0] > thetas[-1]
    assert abs(thetas[0] - 55.4545) < 1e-4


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
