import time

import torch

from pytorch_internals_lab.ops.custom_norm import stable_vector_norm
from pytorch_internals_lab.ops.toy_block import InternalsToyBlock


def time_call(fn, repeats: int = 100):
    start = time.perf_counter()
    for _ in range(repeats):
        fn()
    end = time.perf_counter()
    return (end - start) / repeats


def benchmark_custom_norm(width: int = 4096, repeats: int = 100):
    x = torch.randn(width, requires_grad=True)

    def eager_norm():
        y = torch.sqrt(x.pow(2).sum() + 1e-12)
        y.backward()
        x.grad = None

    def custom_norm():
        y = stable_vector_norm(x)
        y.backward()
        x.grad = None

    return {
        "width": width,
        "repeats": repeats,
        "eager_seconds_per_call": time_call(eager_norm, repeats),
        "custom_seconds_per_call": time_call(custom_norm, repeats),
    }


def benchmark_toy_block(width: int = 512, repeats: int = 100):
    model = InternalsToyBlock(width)
    x = torch.randn(width, requires_grad=True)

    def run():
        y = model(x)
        loss = y.pow(2).sum()
        loss.backward()
        x.grad = None

    return {
        "width": width,
        "repeats": repeats,
        "seconds_per_call": time_call(run, repeats),
    }


if __name__ == "__main__":
    print(benchmark_custom_norm())
    print(benchmark_toy_block())
