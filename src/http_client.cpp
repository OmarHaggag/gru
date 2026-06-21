// Task 1: HTTP client implementation.
//
// Wraps libcurl's easy interface to POST JSON to the Ollama, llama.cpp and
// HuggingFace inference endpoints. Request bodies are built with
// nlohmann/json; responses are parsed back out of it too.

#include "http_client.h"

#include <curl/curl.h>

#include <sstream>
#include <utility>

namespace gru {

namespace {

// libcurl write callback: append downloaded bytes into a std::string.
// `userdata` points at the std::string we are filling.
size_t write_cb(char* ptr, size_t size, size_t nmemb, void* userdata) {
    auto* out = static_cast<std::string*>(userdata);
    out->append(ptr, size * nmemb);
    return size * nmemb;
}

// Build "http://<host_port><path>". host_port is taken verbatim so the caller
// can pass "localhost:11434" or "10.0.0.5:8080" without splitting it.
std::string url(const std::string& host_port, const std::string& path) {
    std::string s = "http://";
    s += host_port;
    s += path;
    return s;
}

// Convenience: fill a GenerateResult from an exception/error string.
GenerateResult make_error(const std::string& msg, long http_code = 0) {
    GenerateResult r;
    r.ok        = false;
    r.http_code = http_code;
    r.error     = msg;
    return r;
}

} // namespace

// ---------------------------------------------------------------------------
// ctor / dtor — own one CURL easy handle for the lifetime of the instance.
// ---------------------------------------------------------------------------
HttpClient::HttpClient() : curl_(nullptr) {
    curl_ = curl_easy_init();
}

HttpClient::~HttpClient() {
    if (curl_) curl_easy_cleanup(static_cast<CURL*>(curl_));
}

// ---------------------------------------------------------------------------
// Core POST helper.
// ---------------------------------------------------------------------------
bool HttpClient::post(const std::string& full_url,
                       const std::string& body,
                       const std::vector<std::string>& extra_headers,
                       std::string& out_body,
                       long& out_code,
                       std::string& err) {
    if (!curl_) {
        err = "curl handle not initialised";
        return false;
    }

    // Reset everything from any previous call on this handle.
    curl_easy_reset(static_cast<CURL*>(curl_));

    // Headers: always JSON; caller may add Authorization etc.
    struct curl_slist* hdrs = nullptr;
    hdrs = curl_slist_append(hdrs, "Content-Type: application/json");
    hdrs = curl_slist_append(hdrs, "Accept: application/json");
    for (const auto& h : extra_headers) {
        hdrs = curl_slist_append(hdrs, h.c_str());
    }

    out_body.clear();
    out_code = 0;

    curl_easy_setopt(static_cast<CURL*>(curl_), CURLOPT_URL, full_url.c_str());
    curl_easy_setopt(static_cast<CURL*>(curl_), CURLOPT_POST, 1L);
    curl_easy_setopt(static_cast<CURL*>(curl_), CURLOPT_POSTFIELDS, body.c_str());
    curl_easy_setopt(static_cast<CURL*>(curl_), CURLOPT_POSTFIELDSIZE,
                     static_cast<long>(body.size()));
    curl_easy_setopt(static_cast<CURL*>(curl_), CURLOPT_HTTPHEADER, hdrs);
    curl_easy_setopt(static_cast<CURL*>(curl_), CURLOPT_WRITEFUNCTION, write_cb);
    curl_easy_setopt(static_cast<CURL*>(curl_), CURLOPT_WRITEDATA, &out_body);
    curl_easy_setopt(static_cast<CURL*>(curl_), CURLOPT_TIMEOUT, 300L);   // 5 min
    curl_easy_setopt(static_cast<CURL*>(curl_), CURLOPT_CONNECTTIMEOUT, 30L);
    curl_easy_setopt(static_cast<CURL*>(curl_), CURLOPT_NOSIGNAL, 1L);

    CURLcode rc = curl_easy_perform(static_cast<CURL*>(curl_));
    curl_slist_free_all(hdrs);

    if (rc != CURLE_OK) {
        err = std::string("libcurl: ") + curl_easy_strerror(rc);
        return false;
    }

    long code = 0;
    curl_easy_getinfo(static_cast<CURL*>(curl_), CURLINFO_RESPONSE_CODE, &code);
    out_code = code;
    return true;
}

// ---------------------------------------------------------------------------
// Ollama generation.
//   chat mode     -> POST /api/chat   {model, messages:[{role,content}]}
//   complete mode -> POST /api/generate {model, prompt, ...}
// ---------------------------------------------------------------------------
GenerateResult HttpClient::ollama_generate(const std::string& host_port,
                                            const GenerateParams& p) {
    std::string body;
    std::string path;

    nlohmann::json j;
    j["model"]        = p.model;
    j["stream"]       = p.stream;
    j["temperature"]  = p.temperature;
    j["top_p"]        = p.top_p;
    j["num_predict"]  = p.max_tokens;

    if (p.mode == "chat") {
        path = "/api/chat";
        nlohmann::json messages = nlohmann::json::array();
        if (!p.system.empty()) {
            messages.push_back({{"role", "system"}, {"content", p.system}});
        }
        messages.push_back({{"role", "user"}, {"content", p.prompt}});
        j["messages"] = messages;
    } else {
        path = "/api/generate";
        j["prompt"] = p.prompt;
    }

    body = j.dump();

    std::string resp;
    long code = 0;
    std::string err;
    if (!post(url(host_port, path), body, {}, resp, code, err)) {
        return make_error(err, code);
    }
    if (code != 200) {
        return make_error("Ollama returned HTTP " + std::to_string(code)
                           + ": " + resp, code);
    }

    GenerateResult r;
    r.http_code = code;
    try {
        r.raw = nlohmann::json::parse(resp);
        // /api/chat -> response.message.content; /api/generate -> response.response
        if (p.mode == "chat") {
            r.text = r.raw.at("message").at("content").get<std::string>();
        } else {
            r.text = r.raw.at("response").get<std::string>();
        }
        r.ok = true;
    } catch (const std::exception& e) {
        return make_error(std::string("Ollama: bad JSON: ") + e.what(), code);
    }
    return r;
}

// ---------------------------------------------------------------------------
// Ollama embeddings: POST /api/embeddings -> {"embedding": [..]}.
// ---------------------------------------------------------------------------
std::vector<float> HttpClient::ollama_embed(const std::string& host_port,
                                             const std::string& model,
                                             const std::string& text,
                                             std::string& err) {
    err.clear();
    nlohmann::json j;
    j["model"] = model;
    j["prompt"] = text;
    std::string body = j.dump();

    std::string resp;
    long code = 0;
    if (!post(url(host_port, "/api/embeddings"), body, {}, resp, code, err)) {
        return {};
    }
    if (code != 200) {
        err = "Ollama embeddings HTTP " + std::to_string(code) + ": " + resp;
        return {};
    }

    std::vector<float> vec;
    try {
        auto parsed = nlohmann::json::parse(resp);
        for (const auto& v : parsed.at("embedding")) {
            vec.push_back(v.get<float>());
        }
    } catch (const std::exception& e) {
        err = std::string("Ollama: bad embedding JSON: ") + e.what();
        return {};
    }
    if (vec.empty()) {
        err = "Ollama returned an empty embedding vector";
    }
    return vec;
}

// ---------------------------------------------------------------------------
// llama.cpp: POST /completion.
//   {prompt, n_predict, temperature, top_p, top_k, stream}
//   response: {"content": "...", ...}
// ---------------------------------------------------------------------------
GenerateResult HttpClient::llama_generate(const std::string& host_port,
                                           const GenerateParams& p) {
    nlohmann::json j;
    j["prompt"]       = p.prompt;
    j["temperature"]  = p.temperature;
    j["top_p"]        = p.top_p;
    j["top_k"]        = p.top_k;
    j["n_predict"]   = p.max_tokens;
    j["stream"]       = p.stream;

    // llama.cpp has no first-class chat wrapper; fold system prompt into prompt.
    std::string prompt = p.prompt;
    if (!p.system.empty()) {
        prompt = p.system + "\n\n" + prompt;
    }
    j["prompt"] = prompt;

    std::string body = j.dump();
    std::string resp;
    long code = 0;
    std::string err;
    if (!post(url(host_port, "/completion"), body, {}, resp, code, err)) {
        return make_error(err, code);
    }
    if (code != 200) {
        return make_error("llama.cpp HTTP " + std::to_string(code)
                          + ": " + resp, code);
    }

    GenerateResult r;
    r.http_code = code;
    try {
        r.raw  = nlohmann::json::parse(resp);
        r.text = r.raw.at("content").get<std::string>();
        r.ok   = true;
    } catch (const std::exception& e) {
        return make_error(std::string("llama.cpp: bad JSON: ") + e.what(), code);
    }
    return r;
}

// ---------------------------------------------------------------------------
// HuggingFace Inference API.
//   URL: https://api-inference.huggingface.co/models/<model>
//   Header: Authorization: Bearer <api_key>
//   Body  : {"inputs": prompt, "parameters": {temperature, top_p, max_new_tokens}}
//   Response: [{"generated_text": "..."}]
// ---------------------------------------------------------------------------
GenerateResult HttpClient::hf_inference(const std::string& model,
                                        const std::string& api_key,
                                        const GenerateParams& p) {
    if (api_key.empty()) {
        return make_error("HuggingFace provider requires --api <key>");
    }

    nlohmann::json j;
    j["inputs"] = p.prompt;
    nlohmann::json params;
    params["temperature"]     = p.temperature;
    params["top_p"]           = p.top_p;
    params["max_new_tokens"]  = p.max_tokens;
    params["return_full_text"] = false;
    j["parameters"] = params;

    std::string body = j.dump();

    std::string full =
        std::string("https://api-inference.huggingface.co/models/") + model;

    std::vector<std::string> hdrs;
    hdrs.push_back(std::string("Authorization: Bearer ") + api_key);

    std::string resp;
    long code = 0;
    std::string err;
    if (!post(full, body, hdrs, resp, code, err)) {
        return make_error(err, code);
    }
    if (code != 200) {
        return make_error("HuggingFace HTTP " + std::to_string(code)
                          + ": " + resp, code);
    }

    GenerateResult r;
    r.http_code = code;
    try {
        r.raw = nlohmann::json::parse(resp);
        // HF returns an array of {generated_text}; sometimes an object on
        // error. Handle both.
        if (r.raw.is_array() && !r.raw.empty()) {
            r.text = r.raw[0].at("generated_text").get<std::string>();
        } else if (r.raw.is_object() && r.raw.contains("generated_text")) {
            r.text = r.raw.at("generated_text").get<std::string>();
        } else {
            return make_error("HuggingFace: unexpected response shape", code);
        }
        r.ok = true;
    } catch (const std::exception& e) {
        return make_error(std::string("HuggingFace: bad JSON: ") + e.what(), code);
    }
    return r;
}

} // namespace gru