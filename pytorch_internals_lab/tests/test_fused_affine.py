import torch
from torch.autograd import gradcheck

from pytorch_internals_lab.ops.fused_affine import fused_affine_tanh


def test_fused_affine_tanh_forward_shape():
    x = torch.randn(4, requires_grad=True)
    w = torch.ones(4, requires_grad=True)
    b = torch.zeros(4, requires_grad=True)

    y = fused_affine_tanh(x, w, b)
    assert y.shape == x.shape


def test_fused_affine_tanh_gradcheck():
    x = torch.randn(4, dtype=torch.double, requires_grad=True)
    w = torch.randn(4, dtype=torch.double, requires_grad=True)
    b = torch.randn(4, dtype=torch.double, requires_grad=True)

    assert gradcheck(lambda a, c, d: fused_affine_tanh(a, c, d), (x, w, b), eps=1e-6, atol=1e-4)
