#include <torch/extension.h>

/*
ATen-style CPU extension scaffold.

This file demonstrates:
- torch::Tensor inputs
- TORCH_CHECK validation
- shape/dtype checks
- ATen tensor operations
- pybind11 registration

Build manually with torch.utils.cpp_extension.load from cpp_extension_demo.py.
*/

torch::Tensor affine_relu_cpu(torch::Tensor input, double scale, double bias) {
    TORCH_CHECK(input.is_floating_point(), "input must be a floating-point tensor");
    TORCH_CHECK(input.device().is_cpu(), "this demo extension currently expects a CPU tensor");
    TORCH_CHECK(input.is_contiguous(), "input must be contiguous");

    return torch::relu(input.mul(scale).add(bias));
}

torch::Tensor residual_square_cpu(torch::Tensor input, torch::Tensor residual) {
    TORCH_CHECK(input.is_floating_point(), "input must be floating point");
    TORCH_CHECK(residual.is_floating_point(), "residual must be floating point");
    TORCH_CHECK(input.device().is_cpu(), "input must be CPU");
    TORCH_CHECK(residual.device().is_cpu(), "residual must be CPU");
    TORCH_CHECK(input.sizes() == residual.sizes(), "input and residual must have matching shapes");

    return input.mul(input).add(residual);
}

PYBIND11_MODULE(TORCH_EXTENSION_NAME, m) {
    m.def("affine_relu_cpu", &affine_relu_cpu, "Affine transform followed by ReLU using ATen tensors");
    m.def("residual_square_cpu", &residual_square_cpu, "Square input and add residual using ATen tensors");
}
