import argparse
import os

os.environ["TF_USE_LEGACY_KERAS"] = "1"
os.environ["CUDA_VISIBLE_DEVICES"] = ""

import tensorflow as tf
import torch
import torchvision
import timm
import numpy as np
import urllib.request
from PIL import Image

import litert_torch as ai_edge_torch
from transformers import AutoModel, AutoTokenizer, LlamaForCausalLM

IMAGE_URL = ( "https://raw.githubusercontent.com/pytorch/hub/master/images/dog.jpg" )


def export_model(
    model,
    sample_inputs,
    output_path,
    analyze=False,
    input_path=None,
):
    """Convert a PyTorch model to TFLite."""
    model.eval()

    if input_path is not None:
        if len(sample_inputs) != 1:
            raise ValueError("Only single-input models can save an input tensor")

        input_layer = sample_inputs[0].detach().cpu().numpy()
        with open(input_path, "wb") as f:
            f.write(input_layer.tobytes())

    edge_model = ai_edge_torch.convert(model, sample_inputs)
    edge_model.export(output_path)

    print(f"Exported {output_path}")

    if analyze:
        tf.lite.experimental.Analyzer.analyze(model_path=output_path)


#
# CNNs
#

def export_resnet10():
    model = AutoModel.from_pretrained("helper2424/resnet10", trust_remote_code=True)

    export_model(
        model,
        (torch.randn(1, 3, 224, 224),),
        "resnet10.tflite",
        analyze=True,
        input_path="resnet10.input_layer.bin",
    )


def export_resnet18():
    model = torchvision.models.resnet18(
        weights=torchvision.models.ResNet18_Weights.IMAGENET1K_V1
    )

    export_model(
        model,
        (torch.randn(1, 3, 224, 224),),
        "resnet18.tflite",
        input_path="resnet18.input_layer.bin",
    )

def export_squeezenet(
    image_path="squeezenet.input.jpg",
    input_path="squeezenet.input_layer.bin",
    model_path="squeezenet.tflite",
):
    # Download one image
    urllib.request.urlretrieve(IMAGE_URL, image_path)

    # Load pretrained SqueezeNet
    weights = torchvision.models.SqueezeNet1_1_Weights.DEFAULT
    model = torchvision.models.squeezenet1_1(weights=weights)
    model.eval()

    # Apply the preprocessing expected by the pretrained weights.
    image = Image.open(image_path).convert("RGB")
    transform = weights.transforms()

    # Shape: [1, 3, 224, 224], dtype: float32
    input_layer = transform(image).unsqueeze(0)

    print("Input shape:", input_layer.shape)
    print("Input dtype:", input_layer.dtype)

    # Export and save the exact input tensor used for conversion.
    export_model(
        model,
        (input_layer,),
        model_path,
        analyze=True,
        input_path=input_path,
    )


def verify_vision_model(model_path, input_path, output_path):
    """Compare a vision model's TFLite output with a saved output tensor."""
    # Read input layer from file.
    with open(input_path, "rb") as f:
        input_data = f.read()

    # Interpret model.
    interpreter = tf.lite.Interpreter(model_path=model_path)
    interpreter.allocate_tensors()

    input_details = interpreter.get_input_details()
    output_details = interpreter.get_output_details()

    print("TFLite input:")
    print("  shape:", input_details[0]["shape"])
    print("  dtype:", input_details[0]["dtype"])

    print("TFLite output:")
    print("  shape:", output_details[0]["shape"])
    print("  dtype:", output_details[0]["dtype"])

    if len(input_details) != 1 or len(output_details) != 1:
        raise ValueError(
            "Vision verification currently requires one input and one output"
        )

    # Restore the original tensor shape.
    input_layer = np.frombuffer(
        input_data,
        dtype=input_details[0]["dtype"],
    ).reshape(input_details[0]["shape"])

    interpreter.set_tensor(
        input_details[0]["index"],
        input_layer,
    )
    interpreter.invoke()

    output_layer = interpreter.get_tensor(
        output_details[0]["index"]
    )

    # Read existing benchmark output.
    with open(output_path, "rb") as f:
        existing_output_layer = np.frombuffer(
            f.read(),
            dtype=output_details[0]["dtype"],
        )

    existing_output_layer = existing_output_layer.reshape(
        output_layer.shape
    )

    print("Output layer:", output_layer)
    print("Existing output layer:", existing_output_layer)

    # Compare.
    if not np.allclose(
        output_layer,
        existing_output_layer,
        rtol=1e-5,
        atol=1e-6,
    ):
        diff = np.abs(output_layer - existing_output_layer)

        print("Output layer mismatch")
        print("Max absolute difference:", diff.max())
        print("Mean absolute difference:", diff.mean())

        return False

    print("Output layer matches")
    return True


def export_mobilenet_v1():
    model = timm.create_model(
        "mobilenetv1_100.ra4_e3600_r224_in1k",
        pretrained=True,
    )

    export_model(
        model,
        (torch.randn(1, 3, 224, 224),),
        "mobilenet_v1.tflite",
        input_path="mobilenet_v1.input_layer.bin",
    )


def export_mobilenet_v2():
    model = torchvision.models.mobilenet_v2(
        weights=torchvision.models.MobileNet_V2_Weights.IMAGENET1K_V1
    )

    export_model(
        model,
        (torch.randn(1, 3, 224, 224),),
        "mobilenet_v2.tflite",
        input_path="mobilenet_v2.input_layer.bin",
    )


def export_mobilenet_v3():
    model = torchvision.models.mobilenet_v3_large(
        weights=torchvision.models.MobileNet_V3_Large_Weights.IMAGENET1K_V1
    )

    export_model(
        model,
        (torch.randn(1, 3, 224, 224),),
        "mobilenet_v3.tflite",
        input_path="mobilenet_v3.input_layer.bin",
    )


def export_efficientnet_b0():
    model = torchvision.models.efficientnet_b0(
        weights=torchvision.models.EfficientNet_B0_Weights.IMAGENET1K_V1
    )

    export_model(
        model,
        (torch.randn(1, 3, 224, 224),),
        "efficientnet_b0.tflite",
        input_path="efficientnet_b0.input_layer.bin",
    )


#
# Vision Transformers
#

def export_maxvit():
    model = torchvision.models.maxvit_t(
        weights=torchvision.models.MaxVit_T_Weights.IMAGENET1K_V1
    )

    export_model(
        model,
        (torch.randn(1, 3, 224, 224),),
        "maxvit.tflite",
        input_path="maxvit.input_layer.bin",
    )


def export_tiny_vit_5m():
    model = timm.create_model(
        "tiny_vit_5m_224.in1k",
        pretrained=True,
    )

    export_model(
        model,
        (torch.randn(1, 3, 224, 224),),
        "tiny_vit_5m.tflite",
        input_path="tiny_vit_5m.input_layer.bin",
    )


def export_tiny_vit_11m():
    model = timm.create_model(
        "tiny_vit_11m_224.in1k",
        pretrained=True,
    )

    export_model(
        model,
        (torch.randn(1, 3, 224, 224),),
        "tiny_vit_11m.tflite",
        input_path="tiny_vit_11m.input_layer.bin",
    )


#
# LLM
#

def export_tinyllama_15M():
    model_id = "ModelCloud/tinyllama-15M-stories"

    print(f"Loading model: {model_id}")

    tokenizer = AutoTokenizer.from_pretrained(model_id)
    
    # FIX: Set padding token
    tokenizer.pad_token = tokenizer.eos_token  # Use EOS as padding token

    model = LlamaForCausalLM.from_pretrained(
        model_id,
        torch_dtype=torch.float32,
    ).eval()

    class TinyLlamaWrapper(torch.nn.Module):
        def __init__(self, model):
            super().__init__()
            self.model = model

        def forward(self, input_ids, attention_mask):
            outputs = self.model(
                input_ids=input_ids,
                attention_mask=attention_mask,
                use_cache=False,
            )
            return outputs.logits

    wrapper = TinyLlamaWrapper(model).eval()

    prompt = "Hello, how are you?"

    inputs = tokenizer(
        prompt,
        return_tensors="pt",
        padding="max_length",
        truncation=True,
        max_length=128,
    )

    sample_input_ids = inputs["input_ids"]
    sample_attention_mask = inputs["attention_mask"]

    with torch.no_grad():
        logits = wrapper(sample_input_ids, sample_attention_mask)

    print("Input IDs:", sample_input_ids.shape)
    print("Attention mask:", sample_attention_mask.shape)
    print("Output logits:", logits.shape)

    export_model(
        wrapper,
        (sample_input_ids, sample_attention_mask),
        "tinyllama_15M.tflite",
        analyze=True,
    )

EXPORTERS = {
    "resnet10": export_resnet10,
    "resnet18": export_resnet18,
    "squeezenet": export_squeezenet,
    "mobilenet_v1": export_mobilenet_v1,
    "mobilenet_v2": export_mobilenet_v2,
    "mobilenet_v3": export_mobilenet_v3,
    "efficientnet_b0": export_efficientnet_b0,
    "maxvit": export_maxvit,
    "tiny_vit_5m": export_tiny_vit_5m,
    "tiny_vit_11m": export_tiny_vit_11m,
    "tinyllama_15M": export_tinyllama_15M,
}

VERIFIERS = {
    "resnet10": lambda output_path: verify_vision_model(
        "resnet10.tflite", "resnet10.input_layer.bin", output_path
    ),
    "resnet18": lambda output_path: verify_vision_model(
        "resnet18.tflite", "resnet18.input_layer.bin", output_path
    ),
    "squeezenet": lambda output_path: verify_vision_model(
        "squeezenet.tflite", "squeezenet.input_layer.bin", output_path
    ),
    "mobilenet_v1": lambda output_path: verify_vision_model(
        "mobilenet_v1.tflite", "mobilenet_v1.input_layer.bin", output_path
    ),
    "mobilenet_v2": lambda output_path: verify_vision_model(
        "mobilenet_v2.tflite", "mobilenet_v2.input_layer.bin", output_path
    ),
    "mobilenet_v3": lambda output_path: verify_vision_model(
        "mobilenet_v3.tflite",
        "mobilenet_v3.input_layer.bin",
        output_path,
    ),
    "efficientnet_b0": lambda output_path: verify_vision_model(
        "efficientnet_b0.tflite",
        "efficientnet_b0.input_layer.bin",
        output_path,
    ),
    "maxvit": lambda output_path: verify_vision_model(
        "maxvit.tflite", "maxvit.input_layer.bin", output_path
    ),
    "tiny_vit_5m": lambda output_path: verify_vision_model(
        "tiny_vit_5m.tflite", "tiny_vit_5m.input_layer.bin", output_path
    ),
    "tiny_vit_11m": lambda output_path: verify_vision_model(
        "tiny_vit_11m.tflite",
        "tiny_vit_11m.input_layer.bin",
        output_path,
    ),
}


def main():
    parser = argparse.ArgumentParser(
        description="Export models to TFLite."
    )
    parser.add_argument(
        "--verify_output_file",
        type=str,
        help="Output file to verify",
    )
    parser.add_argument(
        "model",
        choices=sorted(EXPORTERS.keys()),
        help="Model to export",
    )

    args = parser.parse_args()

    if args.verify_output_file:
        if args.model not in VERIFIERS:
            parser.error(f"{args.model} does not support output verification")
        VERIFIERS[args.model](output_path=args.verify_output_file)
    else:
        EXPORTERS[args.model]()


if __name__ == "__main__":
    main()
