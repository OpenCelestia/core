<p align="right"><b>English</b> | <a href="README.md">中文</a></p>

# Celestia · core

Base library used by [`framework`](https://github.com/OpenCelestia/framework), [`application`](https://github.com/OpenCelestia/application), and the other layers. No product policy lives here.

The GitHub repository name is `core`. The path inside the workspace is `system/core`. The default branch is `main`.

## Modules

| Directory | Role |
|-----------|------|
| `log/` | Logging |
| `memory/` | Memory helpers |
| `str/` | Strings |
| `file/` | Files |
| `config/` | Config parsing |
| `crypto/` | Crypto wrappers |
| `geometry/` | Geometry |
| `image_convert/` | Image format conversion |
| `include/` | Public headers |

## Build

Build from the workspace root with `build.sh`.

## License

Apache License 2.0. See [LICENSE](LICENSE) and [NOTICE](NOTICE).

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). Commits use the DCO (`git commit -s`).
