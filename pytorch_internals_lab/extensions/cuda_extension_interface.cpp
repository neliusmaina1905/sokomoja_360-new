#include <torch/extension.h>

/*
Optional CUDA extension scaffold.

This file is intentionally not compiled by the default tests because many
developer machines do not have a CUDA toolkit installed.

It documents the expected interface for a CUDA-backed tensor op and keeps the
project honest: CPU tests run everywhere, while CUDA work can be enabled on a
GPU machine.
*/

torch::Tensor affine_relu_cuda(torch::Tensor input, double scale, double bias);

torch::Tensor affine_relu(torch::Tensor input, double scale, double bias) {
    TORCH_CHECK(input.is_floating_point(), "input must be floating point");
    TORCH_CHECK(input.is_cuda(), "input must be a CUDA tensor for this optional path");
    return affine_relu_cuda(input, scale, bias);
}

PYBIND11_MODULE(TORCH_EXTENSION_NAME, m) {
    m.def("affine_relu", &affine_relu, "Optional CUDA affine ReLU extension");
}
