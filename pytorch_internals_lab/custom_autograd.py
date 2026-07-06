import torch


class StableVectorNorm(torch.autograd.Function):
    """
    Custom autograd implementation of a numerically stable vector norm.

    Forward:
        y = sqrt(sum(x_i^2) + eps)

    Backward:
        dy/dx_i = x_i / sqrt(sum(x_i^2) + eps)

    This demonstrates manual control over PyTorch autograd internals.
    """

    @staticmethod
    def forward(ctx, input_tensor: torch.Tensor, eps: float = 1e-12) -> torch.Tensor:
        if not input_tensor.is_floating_point():
            raise TypeError("StableVectorNorm expects a floating-point tensor")

        squared_sum = input_tensor.pow(2).sum()
        output = torch.sqrt(squared_sum + eps)

        ctx.save_for_backward(input_tensor, output)
        ctx.eps = eps
        return output

    @staticmethod
    def backward(ctx, grad_output: torch.Tensor):
        input_tensor, output = ctx.saved_tensors
        grad_input = grad_output * input_tensor / output
        return grad_input, None


def stable_vector_norm(input_tensor: torch.Tensor, eps: float = 1e-12) -> torch.Tensor:
    return StableVectorNorm.apply(input_tensor, eps)


if __name__ == "__main__":
    x = torch.tensor([3.0, 4.0], requires_grad=True)
    y = stable_vector_norm(x)
    y.backward()

    print("Output:", y.item())
    print("Gradient:", x.grad)
