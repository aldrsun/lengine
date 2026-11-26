SRC_DIRS = src
BUILD_DIR = build

C_SRCS = $(shell find $(SRC_DIRS) -type f -name '*.c')

C_OBJS = $(patsubst %.c, $(BUILD_DIR)/%.o, $(C_SRCS))
DEPS   = $(C_OBJS:.o=.d)

LIB_NAME = $(BUILD_DIR)/liblengine.a

PKGS = raylib freetype2 harfbuzz

CC = gcc
CFLAGS = -Wall -Wextra \
	 -Wstrict-prototypes \
	 -Iinclude/lengine -g -O3 \
         -std=gnu11 \
	 -DLE_DEBUG \
	 -fno-math-errno -fno-trapping-math \
	 $(shell pkg-config --cflags $(PKGS)) \
         -MMD -MP

LDFLAGS = $(shell pkg-config --libs $(PKGS)) -lm

SANITIZE ?= 0
ifeq ($(SANITIZE), 1)
    CFLAGS  += -fsanitize=address,undefined -fno-omit-frame-pointer
    LDFLAGS += -fsanitize=address,undefined
endif


TEST_APP_SRC = lengine_test.c
TEST_APP_OBJ = $(TEST_APP_SRC:.c=.o)
TEST_APP_LDFLAGS = -L. -llengine $(LDFLAGS)

all: $(LIB_NAME)

$(LIB_NAME): $(C_OBJS)
	@mkdir -p $(dir $@)
	ar rcs $@ $(C_OBJS)

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

-include $(DEPS) $(BUILD_DIR)/$(TEST_APP_SRC:.c=.d)

clean:
	rm -rf $(BUILD_DIR)

