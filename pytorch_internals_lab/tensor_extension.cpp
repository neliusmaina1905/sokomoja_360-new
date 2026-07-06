#include <torch/extension.h>

torch::Tensor affine_relu(torch::Tensor input, double scale, double bias) {
    TORCH_CHECK(input.is_floating_point(), "input must be a floating-point tensor");
    TORCH_CHECK(input.device().is_cpu(), "this demo extension currently expects a CPU tensor");

    return torch::relu(input.mul(scale).add(bias));
}

PYBIND11_MODULE(TORCH_EXTENSION_NAME, m) {
    m.def("affine_relu", &affine_relu, "Affine transform followed by ReLU using ATen tensors");
}
