from pathlib import Path

import torch
from torch.utils.cpp_extension import load


def load_cpu_extension(verbose: bool = True):
    source_path = Path(__file__).with_name("tensor_extension.cpp")
    return load(
        name="sokomoja_tensor_extension",
        sources=[str(source_path)],
        verbose=verbose,
        extra_cflags=["-O2"],
    )


def demo():
    ext = load_cpu_extension(verbose=True)

    x = torch.tensor([-2.0, -0.5, 0.0, 1.0, 3.0]).contiguous()
    residual = torch.ones_like(x)

    print("affine_relu_cpu:", ext.affine_relu_cpu(x, 2.0, -1.0))
    print("residual_square_cpu:", ext.residual_square_cpu(x, residual))


if __name__ == "__main__":
    demo()
