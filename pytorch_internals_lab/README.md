# PyTorch Internals Lab

This extension turns the repository into a stronger ML-systems / PyTorch-internals portfolio project.

It contains:

## Core PyTorch internals work

- Custom `torch.autograd.Function` implementations
- Manual forward/backward definitions
- Saved tensor handling through `ctx.save_for_backward`
- Gradient correctness tests using `torch.autograd.gradcheck`
- Tensor dtype, shape, layout, and device validation

## Systems-oriented PyTorch work

- C++/ATen extension source code
- Optional CUDA extension scaffold
- PyTorch profiler examples
- FX graph tracing and graph inspection
- Distributed Data Parallel training scaffold
- Benchmarks for eager, compiled, and custom-autograd execution

## Purpose

This is designed to show hands-on PyTorch internals engineering rather than only high-level model training.
