<p align="right"><a href="README.en.md">English</a> | <b>中文</b></p>

# Celestia · core

Celestia 基础库，提供与业务无关的通用能力，被 [`framework`](https://github.com/OpenCelestia/framework)、[`application`](https://github.com/OpenCelestia/application) 等各层复用。

> GitHub 仓库名是 `core`，在工程里的路径是 `system/core`。默认分支 `main`。

## 模块

| 目录 | 说明 |
|------|------|
| `log/` | 日志 |
| `memory/` | 内存管理 |
| `str/` | 字符串工具 |
| `file/` | 文件操作 |
| `config/` | 配置解析 |
| `crypto/` | 加解密封装 |
| `geometry/` | 几何计算 |
| `image_convert/` | 图像格式转换 |
| `include/` | 对外头文件 |

## 构建

由顶层 `repo` 工程统一构建，使用工程根目录的 `build.sh`。

## 许可

以 **Apache License 2.0** 授权，详见 [LICENSE](LICENSE) 与 [NOTICE](NOTICE)。

## 贡献

见 [CONTRIBUTING.md](CONTRIBUTING.md)（采用 DCO，提交需 `-s` 签名）。
