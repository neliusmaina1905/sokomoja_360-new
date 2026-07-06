import os
import torch
import torch.distributed as dist
import torch.nn as nn
import torch.optim as optim


class TinyDistributedModel(nn.Module):
    def __init__(self, width: int = 8):
        super().__init__()
        self.net = nn.Sequential(
            nn.Linear(width, width),
            nn.ReLU(),
            nn.Linear(width, 1),
        )

    def forward(self, x: torch.Tensor) -> torch.Tensor:
        return self.net(x)


def init_process_group_from_env() -> bool:
    required = ["RANK", "WORLD_SIZE", "MASTER_ADDR", "MASTER_PORT"]
    if not all(key in os.environ for key in required):
        return False

    backend = "nccl" if torch.cuda.is_available() else "gloo"
    dist.init_process_group(backend=backend)
    return True


def run_single_step_ddp_demo():
    """
    DDP scaffold.

    If launched with torchrun, this initializes distributed training.
    If run normally, it executes a local single-process training step.
    """
    distributed = init_process_group_from_env()

    device = torch.device("cuda", int(os.environ.get("LOCAL_RANK", 0))) if torch.cuda.is_available() else torch.device("cpu")
    model = TinyDistributedModel().to(device)

    if distributed:
        if torch.cuda.is_available():
            model = nn.parallel.DistributedDataParallel(model, device_ids=[device.index])
        else:
            model = nn.parallel.DistributedDataParallel(model)

    optimizer = optim.AdamW(model.parameters(), lr=1e-3)

    x = torch.randn(16, 8, device=device)
    target = torch.randn(16, 1, device=device)

    output = model(x)
    loss = torch.nn.functional.mse_loss(output, target)
    loss.backward()
    optimizer.step()

    if distributed:
        dist.destroy_process_group()

    return float(loss.detach().cpu())


if __name__ == "__main__":
    print("loss:", run_single_step_ddp_demo())
