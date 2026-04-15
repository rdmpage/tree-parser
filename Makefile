CXX      ?= g++
CXXFLAGS ?= -Wall -Wextra -std=c++17 -O2
CPPFLAGS += -Isrc -MMD -MP

SRC := src/main.cpp \
       src/tree_builder.cpp \
       src/table_reader.cpp \
       src/newick_reader.cpp \
       src/newick_writer.cpp \
       src/tgf_reader.cpp \
       src/tgf_writer.cpp \
       src/stats.cpp \
       src/taxa_writer.cpp
OBJ := $(SRC:.cpp=.o)
DEP := $(OBJ:.o=.d)
BIN := tree-parser

all: $(BIN)

$(BIN): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^

%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJ) $(DEP) $(BIN)

-include $(DEP)

.PHONY: all clean
