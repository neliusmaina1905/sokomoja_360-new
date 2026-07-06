import torch
import torch.fx as fx
import torch.nn as nn


class SmallGraphModel(nn.Module):
    def __init__(self, width: int = 8):
        super().__init__()
        self.linear = nn.Linear(width, width)

    def forward(self, x: torch.Tensor) -> torch.Tensor:
        y = self.linear(x)
        y = torch.relu(y)
        return torch.sigmoid(y + 0.25)


def trace_model(width: int = 8) -> fx.GraphModule:
    model = SmallGraphModel(width)
    return fx.symbolic_trace(model)


def summarize_fx_graph(graph_module: fx.GraphModule) -> list[dict]:
    summary = []
    for node in graph_module.graph.nodes:
        summary.append(
            {
                "name": node.name,
                "op": node.op,
                "target": str(node.target),
                "num_users": len(node.users),
            }
        )
    return summary


if __name__ == "__main__":
    gm = trace_model()
    print(gm.graph)
    for item in summarize_fx_graph(gm):
        print(item)
