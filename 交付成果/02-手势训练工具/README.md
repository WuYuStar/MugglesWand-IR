# Windows 手势训练工具

[下载已发布的 Windows x64 训练工具 1.1.0](https://github.com/WuYuStar/MugglesWand-IR/releases/download/v0.2.0-rc1/MugglesWand-Trainer-1.1.0-Windows-x64.zip)。建议搭配魔杖固件 6.4 使用。

1. 完整解压 ZIP，双击「魔杖手势训练.exe」。保留同目录的 `app` 和 `runtime` 文件夹。Windows 缺少显示组件时，运行包内的「显示组件安装.exe」。
2. 连接魔杖热点。训练工具默认连接 `192.168.4.1:8080`。
3. 依次录制、检查、训练、测试。动作前后停稳，每类按工具要求录满有效样本。
4. 在工具里上传模型。魔杖重启后，回到网页「配置 → 手势与灯效」为手势分配功能。

训练工具的「测试识别」显示电脑上的测试结果。要验证手势绑定的灯光或红外功能，结束测试后在魔杖网页「挥杖练习」里挥一次检查。

此版本的记录默认在 `%LOCALAPPDATA%\MugglesWandTrainer`，迁移电脑前先备份该目录。[进入训练工具源码和详细说明](../../3.Software/4.GestureTrainer/README.md)
