import torch


class StraightThroughRound(torch.autograd.Function):
    """
    Straight-through estimator for round(x).

    Forward:
        round(x)

    Backward:
        identity gradient

    This is useful for quantization-style experiments where the forward path is
    discrete but the backward path intentionally remains differentiable.
    """

    @staticmethod
    def forward(ctx, x: torch.Tensor) -> torch.Tensor:
        return torch.round(x)

    @staticmethod
    def backward(ctx, grad_output: torch.Tensor):
        return grad_output


def straight_through_round(x: torch.Tensor) -> torch.Tensor:
    return StraightThroughRound.apply(x)
