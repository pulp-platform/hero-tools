import ai_edge_torch
import numpy
import torch
# import torchvision

import torch.nn as nn

class SimpleConvNet(nn.Module):
    def __init__(self):
        super(SimpleConvNet, self).__init__()
        # 1 input channel, 8 output channels, 3x3 kernel
        self.conv1 = nn.Conv2d(in_channels=3, out_channels=64, kernel_size=3, padding=1, stride=1)

    def forward(self, x):
        x = self.conv1(x)
        return x
# Example usage
model = SimpleConvNet()
sample_inputs = (torch.randn(1, 3, 224, 224),)  # Batch of 1, input_dim = 10
output = model(*sample_inputs)

print("Output:", output)


edge_model = ai_edge_torch.convert(model.eval(), sample_inputs)

edge_output = edge_model(*sample_inputs)

if (numpy.allclose(
    output.detach().numpy(),
    edge_output,
    atol=1e-7,
    rtol=1e-5,
)):
    print("Inference result with Pytorch andnp.random.seed(42) TfLite was within tolerance")
else:
    print("Something wrong with Pytorch --> TfLite")


#from google.colab import files
edge_model.export('./conv2d.tflite')

# Download the tflite flatbuffer which can be used with the existing TfLite APIs.
# files.download('resnet.tflite')


# import model_explorer
# model_explorer.visualize('conv2d.tflite')
