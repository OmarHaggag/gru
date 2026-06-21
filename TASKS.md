# Demo Day Tasks

- [x] **Task 1**: Implement `http_client.cpp` using `libcurl` to send POST requests to:
  - `http://localhost:11434/api/generate` (Ollama)
  - `http://localhost:11434/api/embeddings` (Ollama)
  - HuggingFace Inference API (for `--provider huggingface`)
- [ ] **Task 2**: Implement `parser.cpp` to chunk supported file types:
  - `.v` (Verilog): chunk by `module`...`endmodule`
  - `.sv` (SystemVerilog): chunk by `module`...`endmodule` and `interface`...`endinterface`
  - `.csv`, `.pdf`, `.html`: text extraction + chunking by `--chunk-size` / `--chunk-overlap`
- [ ] **Task 3**: Implement `rag_engine.cpp` to initialize and use a 1-layer `hnswlib` L2 space index
- [ ] **Task 4**: Implement `main.cpp` with full CLI flag parsing:
  - `--path`, `--provider`, `--model`, `--api`, `--embed-model`, `--mode`
  - `--index-dir`, `--rebuild`
  - `--chunk-size`, `--chunk-overlap`, `--top-k`
  - `--temperature`, `--top-p`, `--max-tokens`
  - `--system`, `--check-hardware`
  - `--verbose`, `--help`, `--version`
  - Cross-platform directory scanning (Windows `DIR /S`, Linux `ls -R`)
  - File extension validation against supported types
  - Error on unsupported file extensions with clear message listing offending files
- [ ] **Task 5**: Write a clean `Makefile` to compile the `gru` binary

## Implementation Notes

- Use standard POSIX `getopt_long()` or hand-rolled `argv` parsing
- `--path` validation:
  - Single file: check extension matches supported list
  - Directory: scan recursively, error if any unsupported extension found
- Binary output name: `gru`
