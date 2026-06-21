# =============================================================================
# GRU build — GNU make, C++17.
#
#   make          build the 'gru' binary
#   make check    compile every src/*.cpp to .o (syntax check, no link)
#   make clean    remove build/ and the binary
#
# Linux/macOS: works once libcurl dev headers are installed (see setup.sh).
# Windows:    use WSL (Ubuntu) — run setup.sh then make, identical to Linux.
#             Or MSYS2 MinGW with: pacman -S mingw-w64-ucrt-x86_64-curl make
# =============================================================================

CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic

# Vendored header-only deps (cloned by setup.sh / setup.ps1).
INCLUDES := -Iinclude \
            -Ithird_party/nlohmann_json/single_include \
            -Ithird_party/hnswlib

# libcurl: prefer pkg-config, fall back to a plain -lcurl link.
CURL_CFLAGS := $(shell pkg-config --cflags libcurl 2>/dev/null)
CURL_LIBS   := $(shell pkg-config --libs   libcurl 2>/dev/null)
ifeq ($(CURL_LIBS),)
  CURL_LIBS := -lcurl
endif

# pthread is pulled in by libcurl on some platforms; harmless elsewhere.
LDFLAGS := $(CURL_LIBS) -lpthread

SRCS := $(wildcard src/*.cpp)
OBJS := $(patsubst src/%.cpp,build/%.o,$(SRCS))
BIN  := gru

.PHONY: all check clean
all: $(BIN)

$(BIN): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

# Compile-only check — handy while not every translation unit is complete.
check: $(OBJS)

build/%.o: src/%.cpp | build
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(CURL_CFLAGS) -c $< -o $@

build:
	mkdir -p build

clean:
	rm -rf build $(BIN)