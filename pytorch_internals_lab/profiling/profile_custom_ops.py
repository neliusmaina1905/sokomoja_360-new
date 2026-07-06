import torch
from torch.profiler import ProfilerActivity, profile, record_function

from pytorch_internals_lab.ops.toy_block import InternalsToyBlock


def run_profile(width: int = 512, steps: int = 5):
    model = InternalsToyBlock(width)
    x = torch.randn(width, requires_grad=True)

    with profile(activities=[ProfilerActivity.CPU], record_shapes=True, profile_memory=True) as prof:
        for _ in range(steps):
            with record_function("internals_toy_block_forward_backward"):
                y = model(x)
                loss = y.pow(2).sum()
                loss.backward()
                x.grad = None

    return prof.key_averages().table(sort_by="cpu_time_total", row_limit=15)


if __name__ == "__main__":
    print(run_profile())
