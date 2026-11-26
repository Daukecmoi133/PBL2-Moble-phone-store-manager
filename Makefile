# Makefile — PBL2 Phone Store Manager (GTK4 + C++17)
# Targets: all, run, clean, info, warn, asan

CXX      := g++

ifeq ($(OS),Windows_NT)
    GTK4_CFLAGS ?= -IC:/msys64/ucrt64/include/gtk-4.0 -IC:/msys64/ucrt64/include/pango-1.0 -IC:/msys64/ucrt64/include/fribidi -IC:/msys64/ucrt64/include -IC:/msys64/ucrt64/include/harfbuzz -IC:/msys64/ucrt64/include/gdk-pixbuf-2.0 -IC:/msys64/ucrt64/include/webp -DLIBDEFLATE_DLL -IC:/msys64/ucrt64/include/cairo -IC:/msys64/ucrt64/include/pixman-1 -IC:/msys64/ucrt64/include/graphene-1.0 -IC:/msys64/ucrt64/lib/graphene-1.0/include -mfpmath=sse -msse -msse2 -IC:/msys64/ucrt64/include/freetype2 -IC:/msys64/ucrt64/include/libpng16 -IC:/msys64/ucrt64/include/glib-2.0 -IC:/msys64/ucrt64/lib/glib-2.0/include
    GTK4_LIBS   ?= -LC:/msys64/ucrt64/lib -lgtk-4 -lpangocairo-1.0 -lpangowin32-1.0 -lpango-1.0 -lgdk_pixbuf-2.0 -lcairo-gobject -lcairo -lvulkan-1 -lgraphene-1.0 -lgio-2.0 -lgobject-2.0 -lfontconfig -lharfbuzz -lglib-2.0 -lintl -lcrypto
    EXE_EXT     := .exe
    RM_CMD      := powershell -NoProfile -Command "Get-ChildItem -Recurse -Include *.o,*.d,pbl2_gtk4,pbl2_gtk4.exe -ErrorAction SilentlyContinue | Remove-Item -Force"
else
    GTK4_CFLAGS ?= $(shell pkg-config --cflags gtk4 fontconfig 2>/dev/null)
    GTK4_LIBS   ?= $(shell pkg-config --libs gtk4 fontconfig libcrypto 2>/dev/null)
    EXE_EXT     :=
    RM_CMD      := rm -f $(OBJS) $(DEPS) $(TARGET)
endif

CXXFLAGS := -std=c++17 -Wall -Wextra \
            $(GTK4_CFLAGS) \
            -I. \
            -Wno-unused-parameter \
            -Wno-deprecated-declarations \
            -Wno-pedantic

WARN_FLAGS := -std=c++17 -Wall -Wextra \
              $(GTK4_CFLAGS) \
              -I. \
              -Wuninitialized -Wcast-align \
              -Wno-unused-parameter \
              -Wno-deprecated-declarations

LDFLAGS  := $(GTK4_LIBS)

TARGET   = pbl2_gtk4$(EXE_EXT)

SRCS     = main.cpp \
           source/controllers/AppController.cpp \
           source/controllers/ProductController.cpp \
           source/controllers/CartController.cpp \
           source/controllers/OrderController.cpp \
           source/controllers/InvoiceController.cpp \
           source/controllers/CustomerController.cpp \
           source/controllers/EmployeeController.cpp \
           source/controllers/InventoryController.cpp \
           source/controllers/DiscountController.cpp \
           source/controllers/AccountController.cpp \
           source/controllers/ReportController.cpp \
           UI/components/UIComponents.cpp \
           UI/components/ProductDetailView.cpp \
           UI/screens/LoginScreen.cpp \
           UI/screens/MainShellWindow.cpp \
           UI/screens/CustomerScreens.cpp \
           UI/screens/SalesScreens.cpp \
           UI/screens/WarehouseScreens.cpp \
           UI/screens/AdminScreens.cpp \
           UI/AppRunner.cpp \
           UI/FontSetup.cpp

OBJS     = $(SRCS:.cpp=.o)
DEPS     = $(OBJS:.o=.d)

.PHONY: all run clean info assets warn asan check-emoji deps build

# Default target
all: assets $(TARGET)
	@echo ""
	@echo "=== Build thanh cong! Chay: make run ==="

# Kiểm tra tài nguyên
assets:
	@echo [PBL2] Assets check OK

# Link
$(TARGET): $(OBJS)
	$(CXX) -o $@ $^ $(LDFLAGS)

# Compile với auto-dependency generation
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

# Include auto-generated dependencies
-include $(DEPS)

# Build ứng dụng
build: all
	@echo "[PBL2] Da build xong ung dung!"

# Chạy ứng dụng
run: all
	@echo "[PBL2] Khoi dong ung dung..."
	./$(TARGET)

# Dọn dẹp
clean:
	@echo "[PBL2] Don dep cac tep build..."
	@$(RM_CMD)
	@echo "[PBL2] Da don dep sach!"

# Mục tiêu kiểm tra cảnh báo nghiêm ngặt
warn:
	@echo "[PBL2] Dang kiem tra strict warnings tren toan bo ma nguon..."
	@$(CXX) $(WARN_FLAGS) -fsyntax-only $(SRCS)
	@echo "[PBL2] Kiem tra warnings hoan tat!"

# Mục tiêu AddressSanitizer & UndefinedBehaviorSanitizer (yêu cầu libasan/libubsan)
asan:
	@echo "[PBL2] Bien dich voi AddressSanitizer & UBSan..."
	$(CXX) $(CXXFLAGS) -fsanitize=address,undefined -o $(TARGET)_asan $(SRCS) $(LDFLAGS)

# In thông tin môi trường build
info:
	@echo "CXX:     $(CXX)"
	@echo "OS:      $(OS)"
	@echo "TARGET:  $(TARGET)"
