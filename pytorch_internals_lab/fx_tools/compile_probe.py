import torch

from pytorch_internals_lab.ops.toy_block import InternalsToyBlock


def try_compile_model(width: int = 8):
    model = InternalsToyBlock(width)
    x = torch.randn(width)

    eager_output = model(x)

    if not hasattr(torch, "compile"):
        return {
            "compiled": False,
            "reason": "torch.compile is not available in this PyTorch version",
            "eager_output_shape": tuple(eager_output.shape),
        }

    compiled_model = torch.compile(model, backend="eager")
    compiled_output = compiled_model(x)

    return {
        "compiled": True,
        "eager_output_shape": tuple(eager_output.shape),
        "compiled_output_shape": tuple(compiled_output.shape),
        "outputs_close": bool(torch.allclose(eager_output, compiled_output, atol=1e-5)),
    }


if __name__ == "__main__":
    print(try_compile_model())
