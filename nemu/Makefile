NAME = nemu
INC_DIR += ./include
BUILD_DIR ?= ./build
OBJ_DIR ?= $(BUILD_DIR)/obj
BINARY ?= $(BUILD_DIR)/$(NAME)
REPO_ROOT := $(shell git rev-parse --show-toplevel)

include Makefile.git

.DEFAULT_GOAL = app

# Compilation flags
CC = gcc
LD = gcc
INCLUDES  = $(addprefix -I, $(INC_DIR))
CFLAGS   += -O2 -MMD -Wall -Werror -ggdb $(INCLUDES)

# Files to be compiled
SRCS = $(shell find src/ -name "*.c")
OBJS = $(SRCS:src/%.c=$(OBJ_DIR)/%.o)

# Compilation patterns
$(OBJ_DIR)/%.o: src/%.c
	@echo + CC $<
	@mkdir -p $(dir $@)
	@$(CC) $(CFLAGS) -c -o $@ $<

# Depencies
-include $(OBJS:.o=.d)

# Some convinient rules

.PHONY: app run submit clean count
app: $(BINARY)

ARGS ?= -l $(BUILD_DIR)/nemu-log.txt

# Command to execute NEMU
NEMU_EXEC := $(BINARY) $(ARGS)

$(BINARY): $(OBJS)
	$(call git_commit, "compile")
	@echo + LD $@
	@$(LD) -O2 -o $@ $^ -lSDL2 -lreadline

run: $(BINARY)
	$(call git_commit, "run")
	$(NEMU_EXEC)

gdb: $(BINARY)
	$(call git_commit, "gdb")
	gdb -s $(BINARY) --args $(NEMU_EXEC)

count:
	@pa0_total=$$(git -C $(REPO_ROOT) ls-tree -r --name-only pa0 -- nemu | grep -E '\.(c|h)$$' | while read -r f; do git -C $(REPO_ROOT) show pa0:$$f; done | wc -l); \
	pa0_nonblank=$$(git -C $(REPO_ROOT) ls-tree -r --name-only pa0 -- nemu | grep -E '\.(c|h)$$' | while read -r f; do git -C $(REPO_ROOT) show pa0:$$f; done | grep -hv '^[[:space:]]*$$' | wc -l); \
	pa1_total=$$(git -C $(REPO_ROOT) ls-tree -r --name-only pa1 -- nemu | grep -E '\.(c|h)$$' | while read -r f; do git -C $(REPO_ROOT) show pa1:$$f; done | wc -l); \
	pa1_nonblank=$$(git -C $(REPO_ROOT) ls-tree -r --name-only pa1 -- nemu | grep -E '\.(c|h)$$' | while read -r f; do git -C $(REPO_ROOT) show pa1:$$f; done | grep -hv '^[[:space:]]*$$' | wc -l); \
	echo "pa0 total: $$pa0_total"; \
	echo "pa0 nonblank: $$pa0_nonblank"; \
	echo "pa1 total: $$pa1_total"; \
	echo "pa1 nonblank: $$pa1_nonblank"; \
	echo "added total: $$((pa1_total - pa0_total))"; \
	echo "added nonblank: $$((pa1_nonblank - pa0_nonblank))"

clean: 
	rm -rf $(BUILD_DIR)
