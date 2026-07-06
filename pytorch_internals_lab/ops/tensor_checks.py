import torch


def require_floating_tensor(name: str, tensor: torch.Tensor) -> None:
    if not isinstance(tensor, torch.Tensor):
        raise TypeError(f"{name} must be a torch.Tensor")
    if not tensor.is_floating_point():
        raise TypeError(f"{name} must be a floating-point tensor")


def require_same_shape(lhs_name: str, lhs: torch.Tensor, rhs_name: str, rhs: torch.Tensor) -> None:
    if lhs.shape != rhs.shape:
        raise ValueError(
            f"{lhs_name} and {rhs_name} must have the same shape; "
            f"got {tuple(lhs.shape)} and {tuple(rhs.shape)}"
        )


def tensor_report(name: str, tensor: torch.Tensor) -> dict:
    return {
        "name": name,
        "shape": tuple(tensor.shape),
        "dtype": str(tensor.dtype),
        "device": str(tensor.device),
        "requires_grad": bool(tensor.requires_grad),
        "is_contiguous": bool(tensor.is_contiguous()),
        "stride": tuple(tensor.stride()),
    }
