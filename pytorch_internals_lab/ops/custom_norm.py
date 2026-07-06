import torch

from pytorch_internals_lab.ops.tensor_checks import require_floating_tensor


class StableVectorNorm(torch.autograd.Function):
    """
    Manual autograd implementation of:

        y = sqrt(sum(x_i^2) + eps)

    Backward:

        dy/dx_i = x_i / y

    This demonstrates explicit saved-tensor handling and backward control.
    """

    @staticmethod
    def forward(ctx, input_tensor: torch.Tensor, eps: float = 1e-12) -> torch.Tensor:
        require_floating_tensor("input_tensor", input_tensor)

        squared_sum = input_tensor.pow(2).sum()
        output = torch.sqrt(squared_sum + eps)

        ctx.save_for_backward(input_tensor, output)
        return output

    @staticmethod
    def backward(ctx, grad_output: torch.Tensor):
        input_tensor, output = ctx.saved_tensors
        grad_input = grad_output * input_tensor / output
        return grad_input, None


def stable_vector_norm(input_tensor: torch.Tensor, eps: float = 1e-12) -> torch.Tensor:
    return StableVectorNorm.apply(input_tensor, eps)
