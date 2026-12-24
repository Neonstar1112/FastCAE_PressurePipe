"""压力管道输入参数校验模块。"""
import math


class ValidationError(ValueError):
    """输入参数非法异常，携带字段名与错误信息。"""

    def __init__(self, field, message):
        self.field = field
        self.message = message
        super().__init__(f"{field}: {message}")


def validate_geometry(ri, ro, L):
    """校验几何参数：内径、外径、长度。返回 (ri, ro, L) 浮点值。"""
    try:
        ri, ro, L = float(ri), float(ro), float(L)
    except (TypeError, ValueError):
        raise ValidationError("geometry", "几何参数必须为数值")
    if not (ri > 0):
        raise ValidationError("ri", "内半径必须大于 0")
    if not (ro > ri):
        raise ValidationError("ro", "外半径必须大于内半径")
    if not (L > 0):
        raise ValidationError("L", "长度必须大于 0")
    return ri, ro, L


def validate_material(E, nu):
    """校验材料参数：弹性模量、泊松比。返回 (E, nu) 浮点值。"""
    try:
        E, nu = float(E), float(nu)
    except (TypeError, ValueError):
        raise ValidationError("material", "材料参数必须为数值")
    if not (E > 0):
        raise ValidationError("E", "弹性模量必须大于 0")
    if not (0 < nu < 0.5):
        raise ValidationError("nu", "泊松比必须在 (0, 0.5) 之间")
    return E, nu


def validate_load(p):
    """校验载荷参数：内压。返回 p 浮点值。"""
    try:
        p = float(p)
    except (TypeError, ValueError):
        raise ValidationError("load", "内压必须为数值")
    if p < 0:
        raise ValidationError("p", "内压不能为负值")
    return p


def validate_all(params):
    """校验全部参数，返回规范化后的参数字典。"""
    ri, ro, L = validate_geometry(params["ri"], params["ro"], params["L"])
    E, nu = validate_material(params["E"], params["nu"])
    p = validate_load(params["p"])
    return {"ri": ri, "ro": ro, "L": L, "E": E, "nu": nu, "p": p}
