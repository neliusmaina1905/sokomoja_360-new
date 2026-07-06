import torch
from torch.autograd import gradcheck

from pytorch_internals_lab.ops.custom_norm import stable_vector_norm


def test_stable_vector_norm_forward_value():
    x = torch.tensor([3.0, 4.0], requires_grad=True)
    y = stable_vector_norm(x)
    assert torch.allclose(y, torch.tensor(5.0), atol=1e-6)


def test_stable_vector_norm_backward_gradient():
    x = torch.tensor([3.0, 4.0], requires_grad=True)
    y = stable_vector_norm(x)
    y.backward()

    expected_grad = torch.tensor([0.6, 0.8])
    assert torch.allclose(x.grad, expected_grad, atol=1e-6)


def test_stable_vector_norm_gradcheck():
    x = torch.randn(5, dtype=torch.double, requires_grad=True)
    assert gradcheck(lambda t: stable_vector_norm(t), (x,), eps=1e-6, atol=1e-4)
