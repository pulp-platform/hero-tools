print("Starting imports")
import numpy as np
import os
import perf

# Load the LiteRT model and allocate tensors.
from tflite_runtime.interpreter import Interpreter
print("Loading net")
interpreter = Interpreter("./conv2d.tflite")
interpreter.allocate_tensors()

# Get input and output tensors.
input_details = interpreter.get_input_details()
output_details = interpreter.get_output_details()
print("Preparing input")
# Load and resize the image
rng = np.random.default_rng(42)
array = rng.random((1,3,224,224), dtype=np.float32)

print(array.shape)
# print(array)
# Test the model on random input data.
input_shape = input_details[0]['shape']
print(input_shape)
# input_data = np.array(np.random.random_sample(input_shape), dtype=np.float32)
input_data = array
interpreter.set_tensor(input_details[0]['index'], input_data)
print("Invoke Interpreter")
print("Without accelerator")
interpreter.invoke()
output_data_no_acc = interpreter.get_tensor(output_details[0]['index'])

print("With accelerator")
os.environ["OPENBLAS_USE_HERO"] = "1"
perf.openblas_hero_init()
# Run the inference with the accelerator
interpreter.set_tensor(input_details[0]['index'], input_data)
interpreter.invoke()

output_data_acc = interpreter.get_tensor(output_details[0]['index'])

print("Analyzing output")
# The function `get_tensor()` returns a copy of the tensor data.
# Use `tensor()` in order to get a pointer to the tensor.

print(np.allclose(output_data_no_acc, output_data_acc, rtol=1e-05, atol=1e-08))
