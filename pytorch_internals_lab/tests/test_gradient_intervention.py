import torch

from pytorch_internals_lab.ops.gradient_scale import gradient_scale
from pytorch_internals_lab.ops.straight_through import straight_through_round


def test_gradient_scale_backward():
    x = torch.tensor([2.0], requires_grad=True)
    y = gradient_scale(x, 0.25)
    y.backward()

    assert torch.allclose(x.grad, torch.tensor([0.25]))


def test_straight_through_round_backward_identity():
    x = torch.tensor([1.2, 2.7], requires_grad=True)
    y = straight_through_round(x).sum()
    y.backward()

    assert torch.allclose(x.grad, torch.ones_like(x))
