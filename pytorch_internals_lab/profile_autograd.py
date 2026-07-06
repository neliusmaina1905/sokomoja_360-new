import torch
from torch.profiler import ProfilerActivity, profile, record_function

from pytorch_internals_lab.custom_autograd import stable_vector_norm


def run_profile():
    x = torch.randn(10000, requires_grad=True)

    with profile(activities=[ProfilerActivity.CPU], record_shapes=True) as prof:
        with record_function("stable_vector_norm_forward_backward"):
            y = stable_vector_norm(x)
            y.backward()

    print(prof.key_averages().table(sort_by="cpu_time_total", row_limit=10))


if __name__ == "__main__":
    run_profile()
