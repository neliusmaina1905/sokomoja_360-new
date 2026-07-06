import torch

from pytorch_internals_lab.ops.tensor_checks import require_floating_tensor, require_same_shape


class FusedAffineTanh(torch.autograd.Function):
    """
    Custom autograd implementation of:

        y = tanh(x * weight + bias)

    This imitates a fused operator pattern often used when replacing several
    small eager-mode operations with one custom primitive.
    """

    @staticmethod
    def forward(ctx, x: torch.Tensor, weight: torch.Tensor, bias: torch.Tensor) -> torch.Tensor:
        require_floating_tensor("x", x)
        require_floating_tensor("weight", weight)
        require_floating_tensor("bias", bias)
        require_same_shape("x", x, "weight", weight)
        require_same_shape("x", x, "bias", bias)

        z = x * weight + bias
        y = torch.tanh(z)

        ctx.save_for_backward(x, weight, y)
        return y

    @staticmethod
    def backward(ctx, grad_output: torch.Tensor):
        x, weight, y = ctx.saved_tensors

        local_grad = 1.0 - y.pow(2)
        grad_z = grad_output * local_grad

        grad_x = grad_z * weight
        grad_weight = grad_z * x
        grad_bias = grad_z

        return grad_x, grad_weight, grad_bias


def fused_affine_tanh(x: torch.Tensor, weight: torch.Tensor, bias: torch.Tensor) -> torch.Tensor:
    return FusedAffineTanh.apply(x, weight, bias)
