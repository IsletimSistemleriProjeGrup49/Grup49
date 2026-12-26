# ----------------------------------------------------------------------
# Makefile — Grup49 Isletim Sistemleri Donem Projesi
# Sorumlu: Suat Yikit (B251208011) (Makefile ve dokumantasyon),
#          Ahmet Aziz Uyar (b241210023) (dizin/hedef dogrulama)
#
# Kullanim:
#   make        -> bin/uretici_tuketici_sistemi dosyasini olusturur
#   make clean  -> derleme ciktilarini (build/, bin/) siler
#
# Gereksinimler: Linux, gcc, POSIX threads (pthread)
# ----------------------------------------------------------------------

CC      := gcc
CSTD    := -std=gnu11
WARN    := -Wall -Wextra
CFLAGS  := $(CSTD) $(WARN) -g -Isrc
# Her .o icin kullandigi header'lari listeleyen .d dosyasi uretir
DEPFLAGS := -MMD -MP
LDFLAGS := -pthread

SRC_DIR   := src
BUILD_DIR := build
BIN_DIR   := bin
TARGET    := $(BIN_DIR)/uretici_tuketici_sistemi

# src/ altindaki tum .c dosyalari + src/common/ altindakiler
SRCS := $(wildcard $(SRC_DIR)/*.c) $(wildcard $(SRC_DIR)/common/*.c)
OBJS := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	@mkdir -p $(BIN_DIR)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDFLAGS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(DEPFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR)

# Header bagimliliklari (ilk derlemede henuz yoktur, bu yuzden "-")
-include $(DEPS)
