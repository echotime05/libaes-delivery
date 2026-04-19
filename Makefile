CC=gcc
AR=ar
ARFLAGS=rcs
MKDIR=mkdir
RM=rm -rf

# 检测操作系统
ifeq ($(OS),Windows_NT)
    # Windows 环境变量
    FIX_PATH = $(subst /,\,$(1))
    RM = if exist $(subst /,\,$(1)) rmdir /s /q $(subst /,\,$(1))
    MKDIR_CMD = if not exist $(subst /,\,$(1)) mkdir $(subst /,\,$(1))
    SYSTEM_LIBS = -lbcrypt
    EXE_SUFFIX = .exe
else
    # Linux/Mac 环境变量
    FIX_PATH = $(1)
    RM = rm -rf $(1)
    MKDIR_CMD = mkdir -p $(1)
    SYSTEM_LIBS =
    EXE_SUFFIX =
endif

INC_DIR=inc
SRC_DIR=src
OBJ_DIR=obj
BUILD_DIR=build
EXAMPLE_DIR=examples
TEST_DIR=tests

IFLAGS=-I inc -I tests
CFLAGS=-g -Wall

HOST_MACHINE := $(strip $(shell $(CC) -dumpmachine))
ifneq (,$(filter x86_64% i686% i386%,$(HOST_MACHINE)))
    AESNI_SRC = $(SRC_DIR)/aes_ni.c
    AESNI_CFLAGS = -maes -msse2
else
    AESNI_SRC =
    AESNI_CFLAGS =
endif

# 库相关的源文件（核心逻辑）
LIB_SRC_FILES=$(SRC_DIR)/aes.c $(SRC_DIR)/modes.c $(SRC_DIR)/util.c $(AESNI_SRC)
LIB_OBJ_FILES=$(patsubst $(SRC_DIR)/%, $(OBJ_DIR)/%, $(patsubst %.c, %.o, $(LIB_SRC_FILES)))
LIB_NAME=libaes.a
LIB=$(BUILD_DIR)/$(LIB_NAME)

# 示例程序
EXAMPLE_SRC_FILES=$(EXAMPLE_DIR)/test_lib.c
EXAMPLE_OBJ_FILES=$(patsubst $(EXAMPLE_DIR)/%, $(OBJ_DIR)/%, $(patsubst %.c, %.o, $(EXAMPLE_SRC_FILES)))
EXAMPLE_EXE=$(BUILD_DIR)/example$(EXE_SUFFIX)

# 性能测试程序
BENCH_SRC_FILES=$(EXAMPLE_DIR)/bench.c
BENCH_OBJ_FILES=$(patsubst $(EXAMPLE_DIR)/%, $(OBJ_DIR)/%, $(patsubst %.c, %.o, $(BENCH_SRC_FILES)))
BENCH_EXE=$(BUILD_DIR)/bench$(EXE_SUFFIX)

# 纯 C 回退性能测试程序
BENCH_SOFT_SRC_FILES=$(EXAMPLE_DIR)/bench_soft.c
BENCH_SOFT_OBJ_FILES=$(patsubst $(EXAMPLE_DIR)/%, $(OBJ_DIR)/%, $(patsubst %.c, %.o, $(BENCH_SOFT_SRC_FILES)))
BENCH_SOFT_EXE=$(BUILD_DIR)/bench-soft$(EXE_SUFFIX)

# 自动化测试程序
TEST_SRC_FILES=$(TEST_DIR)/test.c $(TEST_DIR)/test_runner.c
TEST_OBJ_FILES=$(patsubst $(TEST_DIR)/%, $(OBJ_DIR)/%, $(patsubst %.c, %.o, $(TEST_SRC_FILES)))
TEST_EXE=$(BUILD_DIR)/test_suite$(EXE_SUFFIX)

# OpenSSL 对比测试程序
BENCH_OSSL_SRC_FILES=$(EXAMPLE_DIR)/bench_openssl.c
BENCH_OSSL_OBJ_FILES=$(patsubst $(EXAMPLE_DIR)/%, $(OBJ_DIR)/%, $(patsubst %.c, %.o, $(BENCH_OSSL_SRC_FILES)))
BENCH_OSSL_EXE=$(BUILD_DIR)/bench_openssl$(EXE_SUFFIX)

OTHER_DEPS=$(INC_DIR)/*.h $(TEST_DIR)/*.h Makefile

.PHONY: all clean test lib example test_lib bench bench-soft bench-openssl

all: $(LIB)

# 构建静态库
lib: $(LIB)

$(LIB): $(LIB_OBJ_FILES)
	@$(call MKDIR_CMD, $(BUILD_DIR))
	$(AR) $(ARFLAGS) $@ $^

# 构建并运行示例
example: $(EXAMPLE_EXE)
	@./$(EXAMPLE_EXE)

$(EXAMPLE_EXE): $(EXAMPLE_OBJ_FILES) $(LIB)
	@$(call MKDIR_CMD, $(BUILD_DIR))
	$(CC) $(EXAMPLE_OBJ_FILES) -L$(BUILD_DIR) -laes $(SYSTEM_LIBS) -o $@

bench: $(BENCH_EXE)
	@./$(BENCH_EXE)

$(BENCH_EXE): $(BENCH_OBJ_FILES) $(LIB)
	@$(call MKDIR_CMD, $(BUILD_DIR))
	$(CC) $(BENCH_OBJ_FILES) -L$(BUILD_DIR) -laes $(SYSTEM_LIBS) -o $@

bench-soft: $(BENCH_SOFT_EXE)
	@./$(BENCH_SOFT_EXE)

$(BENCH_SOFT_EXE): $(BENCH_SOFT_OBJ_FILES) $(LIB)
	@$(call MKDIR_CMD, $(BUILD_DIR))
	$(CC) $(BENCH_SOFT_OBJ_FILES) -L$(BUILD_DIR) -laes $(SYSTEM_LIBS) -o $@

bench-openssl: $(BENCH_OSSL_EXE)
	@./$(BENCH_OSSL_EXE)

$(BENCH_OSSL_EXE): $(BENCH_OSSL_OBJ_FILES)
	@$(call MKDIR_CMD, $(BUILD_DIR))
	$(CC) $(BENCH_OSSL_OBJ_FILES) -lcrypto -O3 -o $@

# 构建并运行自动化测试
test: $(TEST_EXE)
	@./$(TEST_EXE)

test_lib: test

$(TEST_EXE): $(TEST_OBJ_FILES) $(LIB)
	@$(call MKDIR_CMD, $(BUILD_DIR))
	$(CC) $(TEST_OBJ_FILES) -L$(BUILD_DIR) -laes $(SYSTEM_LIBS) -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c $(OTHER_DEPS)
	@$(call MKDIR_CMD, $(OBJ_DIR))
	$(CC) $(IFLAGS) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/%.o: $(TEST_DIR)/%.c $(OTHER_DEPS)
	@$(call MKDIR_CMD, $(OBJ_DIR))
	$(CC) $(IFLAGS) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/%.o: $(EXAMPLE_DIR)/%.c $(OTHER_DEPS)
	@$(call MKDIR_CMD, $(OBJ_DIR))
	$(CC) $(IFLAGS) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/aes_ni.o: $(SRC_DIR)/aes_ni.c $(OTHER_DEPS)
	@$(call MKDIR_CMD, $(OBJ_DIR))
	$(CC) $(IFLAGS) $(CFLAGS) $(AESNI_CFLAGS) -c $< -o $@

clean:
	@$(call RM, $(OBJ_DIR))
	@$(call RM, $(BUILD_DIR))
