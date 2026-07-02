CC       ?= gcc
CFLAGS   ?= -std=c11 -Wall -Wextra -pedantic -fvisibility=hidden -I include
AR       ?= ar
ARFLAGS  ?= rcs

SRC_DIR  := src
INC_DIR  := include
TGT_DIR  := target
EXAM_DIR := examples
TEST_DIR := tests

FEATURES ?=

ifneq (,$(findstring everything,$(FEATURES)))
    CFLAGS += -DJAVAMGR_EVERYTHING
endif
ifneq (,$(findstring download,$(FEATURES)))
    CFLAGS += -DJAVAMGR_ENABLE_DOWNLOAD
endif
ifneq (,$(findstring parallel,$(FEATURES)))
    CFLAGS += -DJAVAMGR_PARALLEL -pthread
endif

SRCS := $(SRC_DIR)/*.c

UNAME := $(shell uname -s)

LIBS :=
ifeq ($(UNAME),Linux)
    LIBS += -ldl -lpthread
endif
ifeq ($(UNAME),Darwin)
    LIBS += -ldl -lpthread
endif
ifneq (,$(findstring MINGW,$(UNAME)))
    LIBS += -ladvapi32 -lole32 -lshlwapi
    LIB_SHARED := javamgr.dll
    LIB_STATIC := libjavamgr.a
else
    LIB_SHARED := libjavamgr.so
    LIB_STATIC := libjavamgr.a
endif

ifneq (,$(findstring download,$(FEATURES)))
    LIBS += -lcurl
endif

.PHONY: all build build.debug build.release example test clean

all: build

build: build.debug

build.debug:
	@mkdir -p $(TGT_DIR)/debug $(TGT_DIR)/examples
	$(CC) -shared $(CFLAGS) -g -o $(TGT_DIR)/debug/$(LIB_SHARED) $(SRCS) $(LIBS)
	cd $(SRC_DIR) && $(CC) -c $(CFLAGS) -g $(notdir $(SRCS)) 2>/dev/null; true
	$(AR) $(ARFLAGS) $(TGT_DIR)/debug/$(LIB_STATIC) $(addprefix $(SRC_DIR)/, $(notdir $(SRCS:.c=.o))) 2>/dev/null; true
	cd $(SRC_DIR) && rm -f $(notdir $(SRCS:.c=.o)) 2>/dev/null; true

build.release:
	@mkdir -p $(TGT_DIR)/release $(TGT_DIR)/examples
	$(CC) -shared $(CFLAGS) -O2 -DNDEBUG -o $(TGT_DIR)/release/$(LIB_SHARED) $(SRCS) $(LIBS)
	cd $(SRC_DIR) && $(CC) -c $(CFLAGS) -O2 -DNDEBUG $(notdir $(SRCS)) 2>/dev/null; true
	$(AR) $(ARFLAGS) $(TGT_DIR)/release/$(LIB_STATIC) $(addprefix $(SRC_DIR)/, $(notdir $(SRCS:.c=.o))) 2>/dev/null; true
	cd $(SRC_DIR) && rm -f $(notdir $(SRCS:.c=.o)) 2>/dev/null; true

example: build.debug
	@[ -n "$(name)" ] || (echo "Usage: make example name=quick-start"; exit 1)
	$(CC) $(CFLAGS) -g -L$(TGT_DIR)/debug $(EXAM_DIR)/$(name).c -ljavamgr -o $(TGT_DIR)/examples/$(name) $(LIBS)
	$(TGT_DIR)/examples/$(name)

test: build.debug
	@for t in $(TEST_DIR)/*.c; do \
		name=$$(basename "$$t" .c); \
		$(CC) $(CFLAGS) -g -L$(TGT_DIR)/debug "$$t" -ljavamgr -o $(TGT_DIR)/$$name $(LIBS); \
		$(TGT_DIR)/$$name; \
	done

clean:
	rm -rf $(TGT_DIR)
