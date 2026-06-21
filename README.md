# GRU (Generalized RAG Utility)

A minimalist, high-performance C++ CLI tool for local Retrieval-Augmented Generation (RAG).
Designed to parse hardware description languages (Verilog/SystemVerilog), build local vector indexes using `hnswlib`, and interface with local LLMs via `Ollama`/`llama.cpp` or cloud LLMs via `HuggingFace`.

## Architecture

- **Language**: C++17
- **Dependencies**: `hnswlib` (header-only), `nlohmann/json` (header-only), `libcurl` (HTTP client)
- **Inference**: Ollama, llama.cpp, or HuggingFace Inference API
- **Entry source**: `src/gru.cpp` (compiles to the `gru` binary)

## Setup & Build

The two header-only libraries are **not** committed — a bootstrap script
fetches them into `third_party/`. `libcurl` is a system dependency you install
via your package manager.

### Linux / macOS

```bash
# 1. install libcurl dev headers (one-time, system)
sudo apt-get install -y libcurl4-openssl-dev   # Debian/Ubuntu
# sudo dnf install -y libcurl-devel            # Fedora
# brew install curl                            # macOS

# 2. fetch header-only deps + build
bash setup.sh
make
./gru --help
```

### Windows

The Makefile is GNU make. Easiest path is **WSL (Ubuntu)** — then the steps
above run unchanged:

```powershell
# from PowerShell, fetch deps into third_party\
powershell -ExecutionPolicy Bypass -File setup.ps1

# then in WSL (Ubuntu):
#   sudo apt-get install -y libcurl4-openssl-dev build-essential
#   bash setup.sh && make && ./gru --help
```

Native Windows alternatives (if you avoid WSL): MSYS2 MinGW
(`pacman -S mingw-w64-ucrt-x86_64-curl make`), or vcpkg + CMake (not yet
provided — switch the build to CMake if you need this path).

### Build targets

| Command       | Effect                                             |
|---------------|----------------------------------------------------|
| `make`        | Build the `gru` binary from `src/*.cpp`            |
| `make check`  | Compile each `src/*.cpp` to `.o` (no link)         |
| `make clean`  | Remove `build/` and the `gru` binary               |

## Supported File Types

| Extension | Type | Notes |
|-----------|------|-------|
| `.v` | Verilog | Chunked by `module`...`endmodule` |
| `.sv` | SystemVerilog | Chunked by `module`/`endmodule` and `interface`/`endinterface` |
| `.csv` | CSV | Text extracted, chunked by size/overlap |
| `.pdf` | PDF | Text extracted, chunked by size/overlap |
| `.html` | HTML | Text extracted, chunked by size/overlap |

## Usage

```bash
gru --path ./data --provider ollama --model llama3
```

## CLI Flags

```
Data selection:
  --path <path>               File or directory (required)
  --recursive                 Recurse into subdirectories

Provider:
  --provider <name>           ollama | llama.cpp | huggingface (required)
  --model <name>              LLM model name (required)
  --api <key>                 API key for HuggingFace (required if provider=huggingface)
  --host <addr>               Server host (default: localhost)
  --port <n>                  Server port (default: 11434 for ollama, 8080 for llama.cpp)

Embeddings:
  --embed-model <name>        Embedding model (default: provider-specific)

Chunking & Retrieval:
  --chunk-size <n>            Size of text chunks in tokens/chars (default: 1000)
  --chunk-overlap <n>        Overlap between chunks (default: 200)
  --top-k <n>                 Number of chunks to retrieve (default: 5)

Generation:
  --temperature <f>           Sampling temperature (default: 0.7)
  --top-p <f>                Nucleus sampling threshold (default: 0.9)
  --max-tokens <n>           Max tokens to generate (default: 512)
  --mode <mode>              chat | complete (default: chat)

Index:
  --index-dir <dir>           Where to store/load the hnswlib index (default: ./index)
  --rebuild                   Force rebuild index even if exists

System & Context:
  --system <string>           Custom system prompt
  --check-hardware            Check system VRAM/RAM capabilities

Output:
  --verbose                   Show retrieved chunks
  --help                     Show this help message
  --version                  Show version
```

## Examples

```bash
# Chat mode with local Ollama
gru --path ./data --provider ollama --model llama3 --verbose

# Chat mode with llama.cpp
gru --path ./data --provider llama.cpp --model llama3 --port 8080

# Chat mode with HuggingFace cloud
gru --path ./data --provider huggingface --model meta-llama/Llama-3-70b --api hf_xxx

# Complete mode (no chat wrapper)
gru --path ./rtl --provider ollama --model llama3 --mode complete

# Custom chunking and retrieval
gru --path ./data --provider ollama --model llama3 --chunk-size 500 --chunk-overlap 100 --top-k 10
```

## File Validation

- **Single file**: must have a supported extension (.csv, .pdf, .html, .v, .sv)
- **Directory**: all files must have supported extensions; unsupported files cause an error listing the offending paths
