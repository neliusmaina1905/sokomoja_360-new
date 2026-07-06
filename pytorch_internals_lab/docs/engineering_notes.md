# PyTorch Internals Engineering Notes

## 1. Custom autograd

The project implements multiple custom `torch.autograd.Function` classes:

- `StableVectorNorm`
- `FusedAffineTanh`
- `StraightThroughRound`
- `GradientScale`

These demonstrate explicit forward/backward control, saved tensors, custom gradient paths, and gradient intervention.

## 2. ATen-style extension

The `extensions/tensor_extension.cpp` file demonstrates a CPU-side PyTorch C++ extension using:

- `torch::Tensor`
- `TORCH_CHECK`
- ATen tensor operations
- pybind11 module registration

This is the kind of structure used before moving an operation into a lower-level optimized kernel.

## 3. Distributed scaffold

The DDP scaffold supports both:

- normal single-process execution
- `torchrun`-style distributed execution when environment variables are present

## 4. FX and compile workflows

The FX tools inspect traced PyTorch graphs and test compatibility with `torch.compile`.

## 5. Profiling

The profiler module captures forward/backward activity and memory metadata through `torch.profiler`.
