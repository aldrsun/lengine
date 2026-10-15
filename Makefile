SRC_DIRS = src

# Collect all .c files
C_SRCS = $(shell find $(SRC_DIRS) -type f -name '*.c')

# Convert them to .o objects
C_OBJS = $(C_SRCS:.c=.o)

LIB_NAME = liblengine.a

CC = gcc
CFLAGS = -Wall -Wextra \
	 -Wstrict-prototypes \
	 -Iinclude -g -O3 \
	 -DLE_DEBUG \
	 -fno-math-errno -fno-trapping-math
LDFLAGS = -lraylib -lm


SANITIZE ?= 0
ifeq ($(SANITIZE), 1)
    CFLAGS  += -fsanitize=address,undefined -fno-omit-frame-pointer
    LDFLAGS += -fsanitize=address,undefined
endif


TEST_APP_SRC = lengine_test.c
TEST_APP_OBJ = $(TEST_APP_SRC:.c=.o)
TEST_APP_LDFLAGS = -L. -llengine $(LDFLAGS)

all: $(LIB_NAME) #lengine_test

$(LIB_NAME): $(C_OBJS)
	ar rcs $@ $(C_OBJS)

lengine_test: $(TEST_APP_OBJ) $(LIB_NAME)
	$(CC) $(CFLAGS) $(TEST_APP_OBJ) -o $@ $(TEST_APP_LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

run: lengine_test
	./lengine_test

clean:
	rm -f $(C_OBJS) $(TEST_APP_OBJ) $(LIB_NAME) lengine_test
