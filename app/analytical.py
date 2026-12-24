"""压力管道解析解计算模块。

提供厚壁筒 Lame 公式、薄壁筒公式及 von Mises 等效应力计算，
用于与有限元计算结果进行数值正确性验证。
"""
import math


def lame_stress(ri, ro, p, r):
    """厚壁筒在内压 p 作用下的 Lame 应力解。

    返回 (sigma_theta, sigma_r)：环向应力与径向应力。
    适用条件：ri <= r <= ro，p >= 0。
    """
    if not (ri > 0 and ro > ri and p >= 0 and ri <= r <= ro):
        raise ValueError("参数超出 Lame 公式适用范围")
    a2 = ri * ri
    b2 = ro * ro
    k = p * a2 / (b2 - a2)
    sigma_theta = k * (1.0 + b2 / (r * r))
    sigma_r = k * (1.0 - b2 / (r * r))
    return sigma_theta, sigma_r


def hoop_stress_inner(ri, ro, p):
    """内壁处最大环向应力 sigma_theta(ri)。"""
    return p * (ro * ro + ri * ri) / (ro * ro - ri * ri)


def hoop_stress_outer(ri, ro, p):
    """外壁处环向应力 sigma_theta(ro)。"""
    return 2.0 * p * ri * ri / (ro * ro - ri * ri)


def thin_wall_hoop(ri, ro, p):
    """薄壁筒环向应力 sigma_theta = p * rm / t。

    rm 为平均半径，t 为壁厚。
    """
    t = ro - ri
    rm = (ri + ro) / 2.0
    return p * rm / t


def axial_stress_closed(ri, ro, p):
    """闭口圆筒轴向应力 sigma_z = p * ri^2 / (ro^2 - ri^2)。"""
    return p * ri * ri / (ro * ro - ri * ri)


def von_mises(s1, s2, s3):
    """由三个主应力计算 von Mises 等效应力。"""
    return math.sqrt(0.5 * ((s1 - s2) ** 2 + (s2 - s3) ** 2 + (s3 - s1) ** 2))


def lame_von_mises(ri, ro, p, r, closed_ends=True):
    """厚壁筒在半径 r 处的 von Mises 等效应力。

    主应力取 (sigma_theta, sigma_z, sigma_r)。
    closed_ends=True 时按闭口筒计入轴向应力，否则轴向应力为 0。
    """
    st, sr = lame_stress(ri, ro, p, r)
    sz = axial_stress_closed(ri, ro, p) if closed_ends else 0.0
    return von_mises(st, sz, sr)
