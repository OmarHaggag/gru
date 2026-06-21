#ifndef GRU_HTTP_CLIENT_H
#define GRU_HTTP_CLIENT_H

// Task 1: libcurl-based HTTP client for the three RAG providers.
//
// Endpoints covered:
//   * Ollama       POST /api/generate    (complete mode)
//                  POST /api/chat        (chat mode, optional)
//                  POST /api/embeddings  (embedding vectors)
//   * llama.cpp    POST /completion       (OpenAI-ish /completion)
//   * HuggingFace  POST <inference URL>  (Inference API, bearer auth)
//
// All request/response bodies are JSON and are built/parsed with
// nlohmann/json (vendored in third_party/nlohmann_json).

#include <nlohmann/json.hpp>

#include <string>
#include <vector>

namespace gru {

// ---------------------------------------------------------------------------
// Shared generation parameters.
//
// `mode` selects the request shape sent to the provider:
//   "chat"    -> multi-turn wrapper (Ollama /api/chat with a messages array)
//   "complete"-> raw prompt completion (Ollama /api/generate, llama.cpp /completion)
// ---------------------------------------------------------------------------
struct GenerateParams {
    std::string model;
    std::string prompt;
    std::string system;          // optional system prompt (chat mode)

    std::string mode = "chat";   // "chat" | "complete"

    double temperature = 0.7;
    double top_p       = 0.9;
    int    max_tokens  = 512;    // Ollama: num_predict, llama.cpp: n_predict
    int    top_k       = 40;     // llama.cpp only
    bool   stream     = false;   // we always disable streaming
};

// Result of a generation call. `ok` is true only when the HTTP call succeeded
// AND the response body parsed cleanly. On failure, `error` holds a message.
struct GenerateResult {
    bool   ok        = false;
    long   http_code = 0;
    std::string text;   // extracted generated text
    nlohmann::json raw; // full parsed JSON response (for --verbose inspection)
    std::string error; // human-readable error, empty when ok
};

// ---------------------------------------------------------------------------
// HttpClient — thin libcurl wrapper.
//
// One instance reuses a single curl easy handle across calls (cheap, avoids
// re-initialising SSL state). Not thread-safe: use one instance per thread.
// ---------------------------------------------------------------------------
class HttpClient {
public:
    HttpClient();
    ~HttpClient();

    HttpClient(const HttpClient&)            = delete;
    HttpClient& operator=(const HttpClient&) = delete;

    // --- Ollama ------------------------------------------------------------
    // host:port form e.g. "localhost:11434". Returns text + raw JSON.
    GenerateResult ollama_generate(const std::string& host_port,
                                   const GenerateParams& p);

    // Returns embedding vector for `text`. Empty vector on error (sets err).
    std::vector<float> ollama_embed(const std::string& host_port,
                                    const std::string& model,
                                    const std::string& text,
                                    std::string& err);

    // --- llama.cpp --------------------------------------------------------
    // llama.cpp server POST /completion.
    GenerateResult llama_generate(const std::string& host_port,
                                  const GenerateParams& p);

    // --- HuggingFace ------------------------------------------------------
    // Posts to the HuggingFace Inference API with a Bearer token.
    // model is the repo id e.g. "meta-llama/Llama-3-70b".
    GenerateResult hf_inference(const std::string& model,
                                const std::string& api_key,
                                const GenerateParams& p);

private:
    // Core POST: sends `body` (already a JSON string) to `url`.
    // `extra_headers` are added on top of Content-Type: application/json.
    // Writes the response body to `out_body` and the HTTP status to
    // `out_code`. Returns true if libcurl completed the transfer
    // (does NOT imply a 2xx status — caller checks out_code).
    bool post(const std::string& url,
              const std::string& body,
              const std::vector<std::string>& extra_headers,
              std::string& out_body,
              long& out_code,
              std::string& err);

    void* curl_; // CURL* kept as void* to avoid leaking curl.h into the header
};

} // namespace gru

#endif // GRU_HTTP_CLIENT_H