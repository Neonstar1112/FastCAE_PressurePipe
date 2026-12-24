"""解析解模块单元测试。

覆盖 Lame 公式、薄壁筒公式、von Mises 等效应力及输入校验。
"""
import sys
import os

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "src"))

from analytical import (
    lame_stress,
    hoop_stress_inner,
    hoop_stress_outer,
    thin_wall_hoop,
    axial_stress_closed,
    von_mises,
    lame_von_mises,
)
from validate import validate_all, ValidationError


def test_lame_inner_hoop():
    # ri=50, ro=60, p=10 => 内壁环向应力 = 10*(3600+2500)/(3600-2500)=55.4545
    assert abs(hoop_stress_inner(50, 60, 10) - 55.454545) < 1e-4


def test_lame_outer_hoop():
    # 外壁环向应力 = 2*10*2500/1100 = 45.4545
    assert abs(hoop_stress_outer(50, 60, 10) - 45.454545) < 1e-4


def test_lame_radial_stress():
    st, sr = lame_stress(50, 60, 10, 50)  # 内壁 r=50
    assert abs(sr + 10) < 1e-6  # 径向应力 = -p
    st, sr = lame_stress(50, 60, 10, 60)  # 外壁 r=60
    assert abs(sr) < 1e-6  # 外壁径向应力 = 0


def test_thin_wall_convergence():
    # 薄壁筒随壁厚减小收敛到 Lame 解
    p = 1.0
    thin = thin_wall_hoop(95, 105, p)  # 薄壁 = 1*100/10 = 10
    lame = hoop_stress_inner(95, 105, p)  # = 10.025
    assert abs(thin - 10.0) < 1e-9
    assert abs(thin - lame) / lame < 0.005  # 相对偏差 < 0.5%


def test_von_mises():
    assert abs(von_mises(10, 0, 0) - 10.0) < 1e-9
    assert abs(von_mises(1, 1, 1)) < 1e-9


def test_axial_stress_closed():
    # 闭口筒轴向应力 = p*ri^2/(ro^2-ri^2) = 10*2500/1100 = 22.727
    assert abs(axial_stress_closed(50, 60, 10) - 22.727272) < 1e-4


def test_lame_von_mises_positive():
    v = lame_von_mises(50, 60, 10, 50)
    assert v > 0


def test_validate_ok():
    params = validate_all({"ri": 50, "ro": 60, "L": 300, "E": 200000, "nu": 0.3, "p": 10})
    assert params["ri"] == 50.0 and params["ro"] == 60.0


def test_validate_invalid_ri():
    try:
        validate_all({"ri": -1, "ro": 60, "L": 300, "E": 200000, "nu": 0.3, "p": 10})
        assert False, "应当抛出 ValidationError"
    except ValidationError as e:
        assert e.field == "ri"


def test_validate_invalid_ro_le_ri():
    try:
        validate_all({"ri": 60, "ro": 60, "L": 300, "E": 200000, "nu": 0.3, "p": 10})
        assert False
    except ValidationError as e:
        assert e.field == "ro"


def test_validate_invalid_nu():
    try:
        validate_all({"ri": 50, "ro": 60, "L": 300, "E": 200000, "nu": 0.5, "p": 10})
        assert False
    except ValidationError as e:
        assert e.field == "nu"


def test_validate_negative_p():
    try:
        validate_all({"ri": 50, "ro": 60, "L": 300, "E": 200000, "nu": 0.3, "p": -5})
        assert False
    except ValidationError as e:
        assert e.field == "p"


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
