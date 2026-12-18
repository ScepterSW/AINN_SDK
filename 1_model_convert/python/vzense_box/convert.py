import sys
import os
from ruamel import yaml
from rknn.api import RKNN

curdir_ = os.path.dirname(os.path.abspath(__file__)) + '/'

# the path of ONNX model file
MODEL_FILE_PATH = curdir_ + './model/vzense_box.onnx'

# a input data set for rectifying quantization parameters.
DATASET_CONFIG_PATH = curdir_ + '../../datasets/vzense_box/vzense_box.txt'

# the path of generated RKNN model file
OUT_PATH = curdir_ + './out'


class Config:
    def __init__(self) -> None:
        self.target_platform = 'rv1126b'
        self.model_type = 'yolov5'

        # Mean and std deviation are used for the normalization of input data, with the formula: normalize = (value - mean) / std.
        # The values of mean and std must be consistent with the settings used during the model training.
        self.mean_values = [[0, 0, 0]]
        self.std_values = [[255, 255, 255]]

        self.model_file_path = MODEL_FILE_PATH
        self.dataset = DATASET_CONFIG_PATH
        self.out_path = OUT_PATH

    def __str__(self):
        print('*'*10, 'config', '*'*10)
        print("target_platform = ", self.target_platform)
        print("model_type = ", self.model_type)
        print("model_file_path = ", self.model_file_path)
        print("dataset = ", self.dataset)
        print("out_path = ", self.out_path)
        return '*'*25

if __name__ == '__main__':
    config = Config()
    print(config)

    # Create RKNN object
    rknn = RKNN(verbose=False)

    # Pre-process config
    print('--> Config model')
    rknn.config(mean_values=config.mean_values, std_values=config.std_values,
                target_platform=config.target_platform)
    print('done')

    # Load model
    print('--> Loading model')
    ret = rknn.load_onnx(model=config.model_file_path)

    if ret != 0:
        print('Load model failed!')
        exit(ret)
    print('done')

    # Build model
    print('--> Building model')
    ret = rknn.build(do_quantization=True,
                     dataset=config.dataset)
    if ret != 0:
        print('Build model failed!')
        exit(ret)
    print('done')

    # Export rknn model
    os.makedirs(config.out_path, exist_ok=True)
    output_path = os.path.join(config.out_path, os.path.basename(
        config.model_file_path).split('.')[0]+'.rknn')
    print('--> Exporting rknn model:', output_path)
    ret = rknn.export_rknn(output_path)
    if ret != 0:
        print('Export rknn model failed!')
        exit(ret)
    print('done')

    # Release
    rknn.release()
