import torch

from pytorch_internals_lab.ops.tensor_checks import tensor_report


def test_tensor_report_contains_internals_metadata():
    x = torch.randn(2, 3, requires_grad=True)
    report = tensor_report("x", x)

    assert report["name"] == "x"
    assert report["shape"] == (2, 3)
    assert "float" in report["dtype"]
    assert report["requires_grad"] is True
    assert report["is_contiguous"] is True
