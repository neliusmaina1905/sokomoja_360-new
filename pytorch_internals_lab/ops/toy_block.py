import torch
import torch.nn as nn

from pytorch_internals_lab.ops.custom_norm import stable_vector_norm
from pytorch_internals_lab.ops.fused_affine import fused_affine_tanh
from pytorch_internals_lab.ops.gradient_scale import gradient_scale
from pytorch_internals_lab.ops.straight_through import straight_through_round


class InternalsToyBlock(nn.Module):
    """
    A compact model block using several custom autograd primitives.

    This is intentionally small enough for tests but rich enough to exercise:
    - manual autograd
    - parameter gradients
    - non-standard gradient flow
    - tensor validation
    """

    def __init__(self, width: int):
        super().__init__()
        self.weight = nn.Parameter(torch.ones(width))
        self.bias = nn.Parameter(torch.zeros(width))

    def forward(self, x: torch.Tensor) -> torch.Tensor:
        y = fused_affine_tanh(x, self.weight, self.bias)
        y = gradient_scale(y, 0.5)
        y = straight_through_round(y * 3.0) / 3.0
        norm = stable_vector_norm(y)
        return y / (norm + 1e-6)
