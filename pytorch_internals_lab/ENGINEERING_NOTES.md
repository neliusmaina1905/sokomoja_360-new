# PyTorch Internals Extension Notes

This branch adds a small but concrete PyTorch internals module:

1. `custom_autograd.py`
   - Implements manual forward/backward using `torch.autograd.Function`.
   - Saves tensors through `ctx.save_for_backward`.
   - Validates tensor dtype and controls gradient computation directly.

2. `tensor_extension.cpp`
   - Demonstrates a PyTorch C++ extension using ATen tensors.
   - Uses `torch::Tensor`, `TORCH_CHECK`, and pybind11 module registration.

3. `profile_autograd.py`
   - Shows CPU profiling with `torch.profiler`.
   - Captures forward/backward execution.

4. `tests/test_custom_autograd.py`
   - Verifies forward correctness.
   - Verifies backward gradient.
   - Uses PyTorch `gradcheck` for numerical autograd validation.
