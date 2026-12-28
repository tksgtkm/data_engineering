# PF (Paged File) コンポーネント用 Makefile
#
#   make          ライブラリと全テストプログラムをビルド
#   make lib      ライブラリ (build/libpf.a) のみビルド
#   make test     全テストをビルドして順に実行
#   make test-pf_test2   指定したテストだけ実行
#   make clean    生成物を削除
#
#   make clean && make SANITIZE=1 test   ASan/UBSan 付きでテスト
#   make clean && make PF_LOG=1          バッファーマネージャーのログを有効化

CXX       = g++
CXXFLAGS ?= -g -O0
CXXFLAGS += -std=c++17 -Wall
# -MMD -MP: ヘッダーの依存関係を .d ファイルに自動生成する
CPPFLAGS += -MMD -MP

ifdef SANITIZE
CXXFLAGS += -fsanitize=address,undefined -fno-omit-frame-pointer
LDFLAGS  += -fsanitize=address,undefined
endif

ifdef PF_LOG
CPPFLAGS += -DPF_LOG
endif

BUILDDIR := build
LIB      := $(BUILDDIR)/libpf.a

LIB_SRCS := pf_manager.cc \
            pf_filehandle.cc \
            pf_pagehandle.cc \
            pf_buffermgr.cc \
            pf_hashtable.cc \
            pf_error.cc
TEST_SRCS := pf_test1.cc \
             pf_test2.cc \
			 pf_test3.cc

LIB_OBJS  := $(LIB_SRCS:%.cc=$(BUILDDIR)/%.o)
TEST_OBJS := $(TEST_SRCS:%.cc=$(BUILDDIR)/%.o)
TESTS     := $(TEST_SRCS:%.cc=$(BUILDDIR)/%)
DEPS      := $(LIB_OBJS:.o=.d) $(TEST_OBJS:.o=.d)

.PHONY: all lib test clean

all: $(LIB) $(TESTS)

lib: $(LIB)

# テストは file1 / file2 をカレントに作るので build/ の中で実行する
test: $(TESTS)
	cd $(BUILDDIR) && for t in $(notdir $(TESTS)); do \
		echo "=== $$t"; ./$$t || exit 1; \
	done

# 1本だけ実行: make test-pf_test2
test-%: $(BUILDDIR)/%
	cd $(BUILDDIR) && ./$*

# テストごとに別の実行ファイルを作る (各 .cc が main を持つため)
$(TESTS): $(BUILDDIR)/%: $(BUILDDIR)/%.o $(LIB)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(LIB): $(LIB_OBJS)
	$(RM) $@
	$(AR) rcs $@ $^

$(BUILDDIR)/%.o: %.cc | $(BUILDDIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILDDIR):
	mkdir -p $@

clean:
	$(RM) -r $(BUILDDIR)

-include $(DEPS)