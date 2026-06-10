# ==========================================
# Compiler Settings & OS Detection
# ==========================================
CXX      := g++
CC       := gcc
CXXFLAGS := -Wall -Wextra -g -Iinclude -std=c++17
CFLAGS   := -Wall -Wextra -g -Iinclude

# Detect the Operating System
UNAME_S := $(shell uname -s)

ifeq ($(UNAME_S), Darwin)
    # macOS doesn't have or need librt
    LDFLAGS := -lpthread
else
    # Linux and others need both librt and lpthread
    LDFLAGS := -lrt -lpthread
endif

# ==========================================
# Directories
# ==========================================
SRC_DIR  := src
TEST_DIR := tests
INC_DIR  := include
OBJ_DIR  := obj

# ==========================================
# File Discovery (The "Future-Proof" part)
# ==========================================
SRC_CPP  := $(wildcard $(SRC_DIR)/*.cc)
SRC_C    := $(wildcard $(SRC_DIR)/*.c)
TEST_CPP := $(wildcard $(TEST_DIR)/*.cc)

OBJS     := $(patsubst $(SRC_DIR)/%.cc, $(OBJ_DIR)/%.o, $(SRC_CPP)) \
            $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRC_C)) \
            $(patsubst $(TEST_DIR)/%.cc, $(OBJ_DIR)/%.o, $(TEST_CPP))

TARGET   := os_app

# ==========================================
# Build Rules
# ==========================================
all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $^ -o $@ $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cc | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/%.o: $(TEST_DIR)/%.cc | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

clean:
	rm -rf $(OBJ_DIR) $(TARGET)

.PHONY: all clean