CXX    := g++
CC     := gcc
TARGET := EnGen7Editor.exe
BUILD  := build

RAYLIB_DIR := ../thirdparty/raylib-desktop/src
IMGUI_DIR  := ../thirdparty/imgui
RLIMGUI_DIR := ../thirdparty/rlImgui
ENGINE     := ../Engine

ENGINE_SRC_DIRS := $(ENGINE)/src $(ENGINE)/src/ECS $(ENGINE)/src/Systems
EDITOR_SRC_DIRS := src
INC_DIRS := src $(ENGINE)/include $(ENGINE)/include/ECS $(ENGINE)/include/Systems \
            ../GFSAcademyGame/Scenes \
            $(RAYLIB_DIR) $(IMGUI_DIR) $(RLIMGUI_DIR)

ENGINE_CPP := $(filter-out main.cpp,$(notdir $(foreach d,$(ENGINE_SRC_DIRS),$(wildcard $(d)/*.cpp))))
ENGINE_C   := $(notdir $(foreach d,$(ENGINE_SRC_DIRS),$(wildcard $(d)/*.c)))
EDITOR_CPP := $(notdir $(foreach d,$(EDITOR_SRC_DIRS),$(wildcard $(d)/*.cpp)))
THIRD_CPP := imgui.cpp imgui_draw.cpp imgui_tables.cpp imgui_widgets.cpp imgui_demo.cpp rlImGui.cpp
THIRD_OBJS := $(addprefix $(BUILD)/,$(THIRD_CPP:.cpp=.o))

ENGINE_OBJS := $(addprefix $(BUILD)/,$(ENGINE_CPP:.cpp=.o) $(ENGINE_C:.c=.o))
EDITOR_OBJS := $(addprefix $(BUILD)/,$(EDITOR_CPP:.cpp=.o))

# editor dirs first, so its main.cpp wins over the engine's
vpath %.cpp $(EDITOR_SRC_DIRS) $(ENGINE_SRC_DIRS) $(IMGUI_DIR) $(RLIMGUI_DIR)
vpath %.c   $(ENGINE_SRC_DIRS)

CPPFLAGS := $(addprefix -I,$(INC_DIRS)) -DENGEN7_DESKTOP -MMD -MP
CFLAGS   := -g -O0 -Wall
CXXFLAGS := $(CFLAGS) -std=c++20 -fno-rtti -fno-exceptions
LDLIBS   := -L$(RAYLIB_DIR) -lraylibdll -lopengl32 -lgdi32 -lwinmm -limm32

RUNTIME_DLLS := $(RAYLIB_DIR)/raylib.dll /ucrt64/bin/libstdc++-6.dll /ucrt64/bin/libgcc_s_seh-1.dll /ucrt64/bin/libwinpthread-1.dll

$(TARGET): $(EDITOR_OBJS) $(ENGINE_OBJS) $(THIRD_OBJS) | dlls
	$(CXX) $^ -o $@ $(LDLIBS)

dlls:
	cp -u $(RUNTIME_DLLS) .

engine: $(ENGINE_OBJS)

$(BUILD)/%.o: %.cpp | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD)/%.o: %.c | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD):
	mkdir -p $@

clean:
	rm -rf $(BUILD) $(TARGET)

.PHONY: engine clean dlls
-include $(wildcard $(BUILD)/*.d)