import torch

from pytorch_internals_lab.ops.toy_block import InternalsToyBlock


def test_toy_block_forward_backward():
    model = InternalsToyBlock(width=8)
    x = torch.randn(8, requires_grad=True)

    y = model(x)
    loss = y.pow(2).sum()
    loss.backward()

    assert y.shape == x.shape
    assert x.grad is not None
    assert model.weight.grad is not None
    assert model.bias.grad is not None
