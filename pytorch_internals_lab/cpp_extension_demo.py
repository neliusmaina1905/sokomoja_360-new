from pathlib import Path

import torch
from torch.utils.cpp_extension import load


def load_extension():
    source_path = Path(__file__).with_name("tensor_extension.cpp")
    return load(
        name="sokomoja_tensor_extension",
        sources=[str(source_path)],
        verbose=True,
    )


if __name__ == "__main__":
    ext = load_extension()

    x = torch.tensor([-2.0, -0.5, 0.0, 1.0, 3.0])
    y = ext.affine_relu(x, 2.0, -1.0)

    print("Input:", x)
    print("Output:", y)
