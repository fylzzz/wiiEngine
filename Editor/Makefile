CXX := g++
CC  := gcc

HOST   := EnGen7Editor.exe
MODULE := engine.dll
BUILD  := build

RAYLIB_DIR  := ../thirdparty/raylib-desktop/src
IMGUI_DIR   := ../thirdparty/imgui
RLIMGUI_DIR := ../thirdparty/rlImgui
ENGINE      := ../Engine

HOST_SRC_DIRS   := host
EDITOR_SRC_DIRS := src
ENGINE_SRC_DIRS := $(ENGINE)/src $(ENGINE)/src/ECS $(ENGINE)/src/Systems
INC_DIRS := src host $(ENGINE)/include $(ENGINE)/include/ECS $(ENGINE)/include/Systems \
            ../GFSAcademyGame/Scenes \
            $(RAYLIB_DIR) $(IMGUI_DIR) $(RLIMGUI_DIR)

ENGINE_CPP := $(filter-out main.cpp,$(notdir $(foreach d,$(ENGINE_SRC_DIRS),$(wildcard $(d)/*.cpp))))
ENGINE_C   := $(notdir $(foreach d,$(ENGINE_SRC_DIRS),$(wildcard $(d)/*.c)))
EDITOR_CPP := $(notdir $(foreach d,$(EDITOR_SRC_DIRS),$(wildcard $(d)/*.cpp)))
HOST_CPP   := $(notdir $(foreach d,$(HOST_SRC_DIRS),$(wildcard $(d)/*.cpp)))
THIRD_CPP  := imgui.cpp imgui_draw.cpp imgui_tables.cpp imgui_widgets.cpp imgui_demo.cpp rlImGui.cpp

THIRD_OBJS  := $(addprefix $(BUILD)/,$(THIRD_CPP:.cpp=.o))
HOST_OBJS   := $(addprefix $(BUILD)/,$(HOST_CPP:.cpp=.o)) $(THIRD_OBJS)
ENGINE_OBJS := $(addprefix $(BUILD)/,$(ENGINE_CPP:.cpp=.o) $(ENGINE_C:.c=.o))
MODULE_OBJS := $(addprefix $(BUILD)/,$(EDITOR_CPP:.cpp=.o)) $(ENGINE_OBJS) $(THIRD_OBJS)

vpath %.cpp $(HOST_SRC_DIRS) $(EDITOR_SRC_DIRS) $(ENGINE_SRC_DIRS) $(IMGUI_DIR) $(RLIMGUI_DIR)
vpath %.c   $(ENGINE_SRC_DIRS)

CPPFLAGS := $(addprefix -I,$(INC_DIRS)) -DENGEN7_DESKTOP -MMD -MP
CFLAGS   := -g -O0 -Wall
CXXFLAGS := $(CFLAGS) -std=c++20 -fno-rtti -fno-exceptions
LDLIBS   := -L$(RAYLIB_DIR) -lraylibdll -lopengl32 -lgdi32 -lwinmm -limm32

RUNTIME_DLLS := $(RAYLIB_DIR)/raylib.dll \
                /ucrt64/bin/libstdc++-6.dll \
                /ucrt64/bin/libgcc_s_seh-1.dll \
                /ucrt64/bin/libwinpthread-1.dll

all: $(HOST) $(MODULE)

$(HOST): $(HOST_OBJS) | dlls
	$(CXX) $^ -o $@ $(LDLIBS)

$(MODULE): $(MODULE_OBJS)
	$(CXX) -shared $^ -o $@ $(LDLIBS)

module: $(MODULE)
engine: $(ENGINE_OBJS)

$(BUILD)/%.o: %.cpp | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD)/%.o: %.c | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD):
	mkdir -p $@

dlls:
	cp -u $(RUNTIME_DLLS) .

clean:
	rm -rf $(BUILD) $(HOST) $(MODULE) engine_loaded.dll

.PHONY: all module engine dlls clean
-include $(wildcard $(BUILD)/*.d)