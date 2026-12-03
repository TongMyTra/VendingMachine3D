#include "Animation.h"
#include "Camera.h"
#include "CashInteraction.h"
#include "HeldDrink.h"
#include "SceneOptions.h"
#include "StaffMode.h"
#include "Sound.h"
#include "Interaction.h"
#include "Payment.h"
#include "Renderer.h"
#include "VendingMachine.h"

#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {
constexpr float sceneRatio = 1.0f;

struct AppState {
    Camera* camera{};
    Interaction* interaction{};
    CashInteraction* cash{};
    Payment* payment{};
    Animation* animation{};
    HeldDrink* drink{};
    SceneOptions* options{};
    VendingMachine* machine{};
    StaffMode* staff{};
    bool exitRequested{};
    bool mouseCaptured{true};
    float viewportRatio{1.0f};
    bool hasPreviousCursor{};
    double previousX{};
    double previousY{};
};

AppState* appState(GLFWwindow* window) {
    return static_cast<AppState*>(glfwGetWindowUserPointer(window));
}

void captureMouse(GLFWwindow* window, AppState& state, bool capture) {
    state.mouseCaptured = capture;
    state.hasPreviousCursor = false;
    glfwSetInputMode(window, GLFW_CURSOR, capture ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    if (capture) ImGui::SetWindowFocus(nullptr);
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    ImGui_ImplGlfw_MouseButtonCallback(window, button, action, mods);
    AppState* state = appState(window);
    if (!state || button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS) return;
    if (state->drink->inspecting() || state->camera->presentationActive()) return;
    if (state->staff->active()) {
        if (!ImGui::GetIO().WantCaptureMouse && !state->staff->cratePlacing() &&
            !state->staff->doorBusy() && !state->staff->transferActive())
            state->staff->placeHeldItem(*state->camera, *state->machine);
        return;
    }
    if (!state->camera->interacting()) {
        if (!state->mouseCaptured && !ImGui::GetIO().WantCaptureMouse)
            captureMouse(window, *state, true);
        return;
    }
    if (state->cash->active()) {
        if (!state->mouseCaptured && !ImGui::GetIO().WantCaptureMouse)
            captureMouse(window, *state, true);
        return;
    }
    if (state->camera->transitioning() || state->drink->opening() || ImGui::GetIO().WantCaptureMouse) return;
    double x = 0.0, y = 0.0;
    int width = 0, height = 0, windowWidth = 0, windowHeight = 0;
    glfwGetCursorPos(window, &x, &y);
    glfwGetFramebufferSize(window, &width, &height);
    glfwGetWindowSize(window, &windowWidth, &windowHeight);
    if (windowWidth <= 0 || windowHeight <= 0) return;
    const float cursorX = static_cast<float>(x * width / windowWidth);
    const int sceneWidth = static_cast<int>(width * state->viewportRatio);
    if (cursorX < sceneWidth)
        state->interaction->click(cursorX, static_cast<float>(y * height / windowHeight),
                                  sceneWidth, height, *state->camera);
}

void cursorPositionCallback(GLFWwindow* window, double x, double y) {
    ImGui_ImplGlfw_CursorPosCallback(window, x, y);
    AppState* state = appState(window);
    if (state && state->drink->inspecting()) {
        if (state->hasPreviousCursor && !ImGui::GetIO().WantCaptureMouse && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
            state->drink->inspectRotate(static_cast<float>(x - state->previousX), static_cast<float>(y - state->previousY));
        state->previousX = x; state->previousY = y; state->hasPreviousCursor = true;
        return;
    }
    if (state && (state->camera->presentationActive())) return;
    if (!state || !state->mouseCaptured || (state->camera->interacting() && !state->cash->active())) return;
    if (state->cash->busy()) { state->hasPreviousCursor = false; return; }
    if (state->hasPreviousCursor)
        state->camera->look(static_cast<float>(x - state->previousX),
                            static_cast<float>(y - state->previousY));
    state->previousX = x;
    state->previousY = y;
    state->hasPreviousCursor = true;
}

void scrollCallback(GLFWwindow* window, double xOffset, double yOffset) {
    ImGui_ImplGlfw_ScrollCallback(window, xOffset, yOffset);
    if (auto* state = appState(window); state && state->drink->inspecting() && !ImGui::GetIO().WantCaptureMouse) state->drink->inspectZoom(static_cast<float>(yOffset));
}

void focusCallback(GLFWwindow* window, int focused) {
    ImGui_ImplGlfw_WindowFocusCallback(window, focused);
    if (AppState* state = appState(window)) {
        state->hasPreviousCursor = false;
        if (!focused) captureMouse(window, *state, false);
    }
}

void performAction(GLFWwindow* window, int key) {
    AppState* state = appState(window);
    if (!state) return;
    if (key == GLFW_KEY_X) { state->options->xray = !state->options->xray; return; }
    if (key == GLFW_KEY_Z) { state->options->wireframe = !state->options->wireframe; return; }
    if (key == GLFW_KEY_V) { state->options->cinematic = !state->options->cinematic; return; }
    if (key == GLFW_KEY_N) { state->options->nightMode = !state->options->nightMode; return; }
    if (key == GLFW_KEY_C && !state->staff->active() && !state->cash->active() && !state->animation->active() && !state->drink->opening()) {
        if (state->drink->inspecting()) state->drink->toggleInspect();
        state->camera->toggleExternal();
        captureMouse(window, *state, !state->camera->external());
        return;
    }
    if (key == GLFW_KEY_R && !state->cash->active() && !state->camera->presentationActive() && !state->camera->interacting()) {
        if (state->drink->toggleInspect()) captureMouse(window, *state, !state->drink->inspecting());
        return;
    }
    if (key == GLFW_KEY_F && !state->drink->inspecting()) {
        const bool busy = state->cash->active() || state->animation->active() || state->animation->pressing() ||
                          state->drink->opening() || state->drink->pickingUp() || state->camera->transitioning();
        if (!state->staff->active() && state->drink->holding()) {
            if (!busy) state->drink->open();
            return;
        }
        if (state->staff->switchRole(state->drink->hasProduct(), busy, *state->machine)) {
            if (state->camera->interacting()) state->camera->endInteraction();
            if (state->camera->external()) state->camera->toggleExternal();
            captureMouse(window, *state, true);
        }
        return;
    }
    if (key == GLFW_KEY_ESCAPE && state->drink->inspecting()) {
        state->drink->toggleInspect();
        captureMouse(window, *state, true);
        return;
    }
    if (state->drink->inspecting() || state->camera->presentationActive()) return;
    if (key == GLFW_KEY_ESCAPE) {
        if (state->camera->interacting()) {
            if (state->animation->active() || state->animation->pressing() || state->drink->opening()) return;
            state->exitRequested = true;
            state->cash->cancel(*state->payment);
        } else {
            captureMouse(window, *state, false);
        }
        return;
    }

    if (state->staff->active()) {
        if (key == GLFW_KEY_TAB) { state->staff->toggleInventory(); return; }
        if (key == GLFW_KEY_LEFT) { state->staff->selectSupply(-1, *state->machine); return; }
        if (key == GLFW_KEY_RIGHT) { state->staff->selectSupply(1, *state->machine); return; }
        if (key == GLFW_KEY_E) { state->staff->handleInteract(*state->camera); return; }
        if (key == GLFW_KEY_B) { state->staff->openSupplyCrate(*state->camera); return; }
        if (key == GLFW_KEY_ENTER || key == GLFW_KEY_KP_ENTER) {
            state->staff->takeSelectedSupply(*state->machine);
            return;
        }
        if (key == GLFW_KEY_O) { state->staff->openDoor(); return; }
        if (key == GLFW_KEY_L) { state->staff->lockDoor(); return; }
        return;
    }

    if (key == GLFW_KEY_E && state->cash->state() == CashInteraction::State::AwaitingCollection) {
        state->cash->collect();
        return;
    }
    if (key == GLFW_KEY_F && state->drink->holding() && !state->cash->active() &&
        !state->animation->active() && !state->animation->pressing()) {
        state->drink->open();
        return;
    }
    if (key == GLFW_KEY_Q && state->drink->empty() && state->camera->canUseTrash()) {
        state->drink->throwAway({-4.9f, 1.0f, 0.4f}); return;
    }
    if (key == GLFW_KEY_E && !state->camera->interacting() && !state->cash->active() && !state->drink->opening()) {
        if (state->drink->empty() && state->camera->canUseTrash()) {
            state->drink->throwAway({-4.9f, 1.0f, 0.4f}); return;
        }
        if (!state->drink->hasProduct() && state->animation->delivered() &&
            state->camera->aimingAt({-0.43f, 0.49f, 1.17f}, 0.55f, 4.5f)) {
            const int index = state->animation->productIndex();
            if (state->drink->pickUp(state->machine->products()[index], {-0.43f, 0.49f, 1.17f})) state->animation->collect();
            return;
        }
    }
    if (key == GLFW_KEY_E && state->drink->holding() && !state->camera->interacting()) return;
    if (key == GLFW_KEY_E && state->cash->state() == CashInteraction::State::Held &&
        state->camera->aimingAtPaymentSlot()) {
        state->cash->insert();
        return;
    }
    if (state->cash->active() || state->exitRequested || state->drink->opening()) return;
    if (state->camera->interacting() && !state->camera->transitioning() &&
        !state->animation->active() && !state->animation->pressing()) {
        if (key >= GLFW_KEY_1 && key <= GLFW_KEY_3) {
            const int values[] = {10000, 20000, 50000};
            state->cash->hold(values[key - GLFW_KEY_1]);
            return;
        }
        if (key == GLFW_KEY_E && state->animation->delivered() && !state->drink->hasProduct()) {
            const int index = state->animation->productIndex();
            if (state->drink->pickUp(state->machine->products()[index], {-0.43f, 0.49f, 1.17f})) {
                state->animation->collect();
                state->camera->endInteraction();
                captureMouse(window, *state, true);
            }
            return;
        }
    }
    if (key == GLFW_KEY_E && state->camera->beginInteraction()) {
        captureMouse(window, *state, false);
        return;
    }
    if (!state->camera->interacting() || state->camera->transitioning()) return;
    if (key == GLFW_KEY_LEFT) state->interaction->selectNext(-1);
    else if (key == GLFW_KEY_RIGHT) state->interaction->selectNext(1);
    else if (key == GLFW_KEY_ENTER || key == GLFW_KEY_KP_ENTER) state->interaction->purchase();
}

void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    ImGui_ImplGlfw_KeyCallback(window, key, scancode, action, mods);
    if (action != GLFW_PRESS) return;
    if (ImGui::GetIO().WantCaptureKeyboard && key != GLFW_KEY_ESCAPE) return;
    performAction(window, key);
}

ImFont* loadVietnameseFont() {
    ImGuiIO& io = ImGui::GetIO();
    const ImWchar* glyphRanges = io.Fonts->GetGlyphRangesVietnamese();
    const char* fontCandidates[] = {
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/tahoma.ttf",
        "/System/Library/Fonts/Supplemental/Arial Unicode.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/Library/Fonts/Arial Unicode.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
    };

    for (const char* path : fontCandidates) {
        FILE* f = std::fopen(path, "rb");
        if (f) {
            std::fclose(f);
            ImFont* font = io.Fonts->AddFontFromFileTTF(path, 17.0f, nullptr, glyphRanges);
            if (font) return font;
        }
    }
    return io.Fonts->AddFontDefault();
}

std::string money(float amount) {
    std::ostringstream stream;
    const std::string digits = std::to_string(static_cast<int>(std::lround(amount)));
    for (std::size_t i = 0; i < digits.size(); ++i) {
        if (i && (digits.size() - i) % 3 == 0) stream << '.';
        stream << digits[i];
    }
    stream << "đ";
    return stream.str();
}

void drawContextHints(const AppState& state) {
    const auto& camera = *state.camera;
    const auto& cash = *state.cash;
    const auto& drink = *state.drink;
    const auto& animation = *state.animation;
    ImGui::SetNextWindowPos(ImVec2(16, 16));
    ImGui::SetNextWindowBgAlpha(0.94f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 12);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16, 14));
    ImGui::Begin("Hướng dẫn theo tình huống", nullptr, ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs |
        ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoSavedSettings);
    ImGui::TextColored(ImVec4(0.18f, 0.46f, 0.35f, 1), "MINT FRESH");
    ImGui::Separator();
    if (state.staff->active()) {
        ImGui::TextColored(ImVec4(0.48f, 0.30f, 0.17f, 1), "STAFF MODE");
        if (state.staff->cratePlacing()) {
            ImGui::TextUnformatted("Đang đặt thùng xuống nhẹ nhàng...");
        } else if (state.staff->crateCarried()) {
            ImGui::TextUnformatted("[E] Đặt thùng bên phải máy");
        } else if (!state.staff->crateOpen()) {
            ImGui::TextUnformatted("[B] Mở thùng (nhìn vào thùng)");
        } else if (state.staff->heldProduct() < 0) {
            const int index = state.staff->selectedSupply();
            const auto& item = state.machine->products()[static_cast<std::size_t>(index)];
            ImGui::TextUnformatted("[← / →] Chọn chai  [Enter] Cầm  [B] Đóng thùng");
            ImGui::Text("%s | Kho còn: %d", item.name.c_str(), state.staff->reserve(index));
        } else {
            const int slot = state.staff->hoveredSlot();
            ImGui::TextUnformatted("[Chuột trái] Đặt chai vào ô đang ngắm  [L] Trả chai và khóa");
            if (slot >= 0) {
                const auto& item = state.machine->products()[static_cast<std::size_t>(slot)];
                ImGui::Text("%s — %s — %d/%d", productCode(slot).c_str(), item.name.c_str(), item.stock, productSlotCapacity);
            } else ImGui::TextUnformatted("Nhìn vào ô kệ còn chỗ để xem trước vị trí đặt.");
        }
        if (state.staff->fullStockActive())
            ImGui::Text("Đã thêm %d chai — có thể dừng bất cứ lúc nào", state.staff->fullStockAdded());
        if (state.staff->doorBusy()) ImGui::TextUnformatted("Cửa đang chuyển động...");
        else if (!state.staff->doorOpen()) ImGui::TextUnformatted("[O] Mở cửa máy");
        else ImGui::TextUnformatted("[L] Đóng và khóa cửa (không cần ngắm)");
        ImGui::TextUnformatted("[F] Customer Mode khi cửa đã khóa");
        ImGui::TextWrapped("%s", state.staff->status().c_str());
    } else if (camera.presentationActive()) {
        ImGui::TextUnformatted(camera.external() ? "[C] Trở lại POV" : "Đang theo dõi sản phẩm...");
    } else if (drink.inspecting()) {
        ImGui::TextUnformatted("[Kéo chuột trái] Xoay sản phẩm");
        ImGui::TextUnformatted("[Cuộn chuột] Phóng to / thu nhỏ");
        ImGui::TextUnformatted("[R / Esc] Thoát quan sát");
    } else if (cash.busy()) {
        ImGui::TextUnformatted("Đang xử lý tiền, vui lòng chờ...");
    } else if (cash.state() == CashInteraction::State::AwaitingCollection) {
        ImGui::TextUnformatted("[E] Nhận tiền hoàn / tiền thừa");
    } else if (cash.state() == CashInteraction::State::Held) {
        ImGui::TextUnformatted("[Chuột] Nhìn vào khe nhận tiền");
        if (camera.aimingAtPaymentSlot()) ImGui::TextUnformatted("[E] Đưa tiền vào khe");
        ImGui::TextUnformatted("[Esc] Hủy giao dịch");
    } else if (animation.active() || animation.pressing() || drink.opening() || camera.transitioning()) {
        ImGui::TextUnformatted("Đang thực hiện thao tác...");
    } else if (camera.interacting()) {
        ImGui::TextUnformatted("[1] 10.000đ  [2] 20.000đ  [3] 50.000đ");
        ImGui::TextUnformatted("[Chuột trái] Nhấn nút trên máy");
        ImGui::TextUnformatted("[Mũi tên trái / phải] Chọn đồ uống");
        if (animation.delivered() && !drink.hasProduct()) ImGui::TextUnformatted("[E] Nhận nước trong khay");
        else if (!animation.delivered()) ImGui::TextUnformatted("[Enter] Xác nhận mua");
        ImGui::TextUnformatted("[Esc] Hủy / hoàn tiền / thoát");
        if (const auto* product = state.machine->selectedProduct())
            ImGui::Text("%s %s | %s | Còn %d", productCode(state.machine->selectedIndex()).c_str(),
                product->name.c_str(), money(product->price).c_str(), product->stock);
        ImGui::Text("Số dư: %s", money(state.payment->balance()).c_str());
        ImGui::TextWrapped("%s", state.machine->status());
    } else {
        ImGui::TextUnformatted("[W A S D] Di chuyển  [Shift] Đi nhanh");
        ImGui::TextUnformatted("[Chuột] Nhìn xung quanh");
        if (!state.mouseCaptured) ImGui::TextUnformatted("[Chuột trái] Tiếp tục điều khiển POV");
        if (drink.empty() && camera.canUseTrash())
            ImGui::TextUnformatted("[E / Q] Bỏ vỏ vào sọt");
        else if (!drink.hasProduct() && animation.delivered() && camera.aimingAt({-0.43f, 0.49f, 1.17f}, 0.55f, 4.5f))
            ImGui::TextUnformatted("[E] Nhận nước trong khay");
        else if (!drink.holding() && camera.canInteract()) ImGui::TextUnformatted("[E] Tương tác với máy");
        if (drink.holding() && !drink.pickingUp()) {
            ImGui::TextUnformatted("[R] Quan sát sản phẩm");
            if (!drink.opened()) ImGui::TextUnformatted("[F] Khui lon / mở nắp");
            else if (!drink.empty()) ImGui::TextUnformatted("[Giữ chuột trái / E] Uống");
        }
    }
    if (state.staff->inventoryVisible()) {
        ImGui::SetNextWindowPos(ImVec2(350, 20), ImGuiCond_Always);
        ImGui::SetNextWindowBgAlpha(0.95f);
        ImGui::Begin("Tồn kho máy", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoSavedSettings);
        ImGui::TextColored(ImVec4(0.18f, 0.46f, 0.35f, 1), "TỒN KHO  |  12 Ô × 6 SẢN PHẨM");
        ImGui::Separator();
        for (int i = 0; i < static_cast<int>(state.machine->products().size()); ++i) {
            const auto& item = state.machine->products()[static_cast<std::size_t>(i)];
            const ImVec4 color = item.stock == productSlotCapacity ? ImVec4(0.16f, 0.52f, 0.32f, 1) :
                item.stock == 0 ? ImVec4(0.76f, 0.25f, 0.22f, 1) : ImVec4(0.76f, 0.55f, 0.16f, 1);
            ImGui::TextColored(color, "%s  %-16s  %d/%d  | Kho: %d", productCode(i).c_str(), item.name.c_str(),
                item.stock, productSlotCapacity, state.staff->reserve(i));
        }
        ImGui::End();
    }
    if (drink.hasProduct()) {
        ImGui::Separator();
        ImGui::TextUnformatted(drink.product().name.c_str());
        char volume[40];
        std::snprintf(volume, sizeof(volume), "%.0f / %.0f ml", drink.remaining(), drink.capacity());
        ImGui::ProgressBar(drink.remaining() / drink.capacity(), ImVec2(265, 22), volume);
    }
    if (!state.staff->active() && !cash.active() && !animation.active() && !drink.opening()) ImGui::TextUnformatted("[C] Camera ngoài / POV");
    ImGui::Separator();
    ImGui::TextUnformatted("[Z] Solid / Wireframe  [X] X-Ray");
    ImGui::TextUnformatted("[V] Bật / tắt camera điện ảnh");
    ImGui::TextColored(state.options->nightMode ? ImVec4(0.35f, 0.65f, 1.0f, 1.0f) : ImVec4(0.85f, 0.55f, 0.15f, 1.0f),
                       "%s", state.options->nightMode ? "[N] Chế độ: Ban Đêm (Night Mode)" : "[N] Chế độ: Ban Ngày (Day Mode)");
    ImGui::End();
    ImGui::PopStyleVar(2);
}


}

int main() {
    if (glfwInit() != GLFW_TRUE) {
        std::cerr << "Failed to initialize GLFW.\n";
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif

    GLFWwindow* window =
        glfwCreateWindow(1600, 960, "MINT FRESH | Beverage Studio", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create an OpenGL 3.3 window.\n";
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    if (gladLoadGL(glfwGetProcAddress) == 0) {
        std::cerr << "Failed to initialize GLAD.\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImFont* vietnameseFont = loadVietnameseFont();
    if (!vietnameseFont) {
        std::cerr << "Không tìm thấy phông chữ hỗ trợ tiếng Việt trong macOS.\n";
        ImGui::DestroyContext();
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }
    ImGui::GetIO().FontDefault = vietnameseFont;
    ImGui::StyleColorsLight();
    auto& colors = ImGui::GetStyle().Colors;
    colors[ImGuiCol_Text] = ImVec4(0.13f, 0.29f, 0.24f, 1.0f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.36f, 0.48f, 0.41f, 1.0f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.97f, 0.96f, 0.91f, 0.97f);
    colors[ImGuiCol_Header] = ImVec4(0.74f, 0.86f, 0.77f, 1);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.64f, 0.81f, 0.70f, 1);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.55f, 0.75f, 0.64f, 1);
    colors[ImGuiCol_Button] = ImVec4(0.71f, 0.86f, 0.76f, 1.0f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.58f, 0.79f, 0.66f, 1.0f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.43f, 0.69f, 0.55f, 1.0f);
    ImGui::GetStyle().FrameRounding = 7.0f;
    ImGui::GetStyle().GrabRounding = 7.0f;
    ImGui_ImplGlfw_InitForOpenGL(window, false);
    ImGui_ImplOpenGL3_Init("#version 330");

    int exitCode = 0;
    try {
        VendingMachine machine;
        Payment payment;
        Animation animation;
        Camera camera(true);
        Interaction interaction(machine, payment, animation);
        CashInteraction cash;
        HeldDrink drink;
        StaffMode staff;
        SceneOptions options;
        Sound sound;
        AppState state;
        state.camera = &camera;
        state.interaction = &interaction;
        state.cash = &cash;
        state.payment = &payment;
        state.animation = &animation;
        state.drink = &drink;
        state.options = &options;
        state.machine = &machine;
        state.staff = &staff;
        glfwSetWindowUserPointer(window, &state);
        glfwSetMouseButtonCallback(window, mouseButtonCallback);
        glfwSetCursorPosCallback(window, cursorPositionCallback);
        glfwSetScrollCallback(window, scrollCallback);
        glfwSetKeyCallback(window, keyCallback);
        glfwSetWindowFocusCallback(window, focusCallback);
        captureMouse(window, state, true);

        Renderer renderer(VM3D_SHADER_DIR);
        double previousTime = glfwGetTime();
        while (glfwWindowShouldClose(window) == GLFW_FALSE) {
            glfwPollEvents();
            const double currentTime = glfwGetTime();
            const float deltaTime = std::clamp(static_cast<float>(currentTime - previousTime), 0.0f, 0.25f);
            renderer.update(deltaTime);
            staff.update(deltaTime, machine);
            if (const int effect = staff.takeSound()) sound.effect(effect);
            camera.setDoorClearance(staff.doorBusy());
            animation.update(deltaTime);
            if (animation.takeArrival()) {
                machine.setStatus("Giao dịch thành công! Đồ uống đã ở khay nhận hàng.");
                cash.returnChange(payment);
            }
            if (const int effect = animation.takeSound()) sound.effect(effect);
            const auto previousCashState = cash.state();
            const bool wasChange = cash.isChange();
            cash.update(deltaTime, payment);
            if (previousCashState == CashInteraction::State::Inserting && !cash.active())
                machine.setStatus("Máy đã nhận tiền. Có thể nạp thêm hoặc chọn đồ uống.");
            if (previousCashState == CashInteraction::State::Collecting && !cash.active())
                machine.setStatus(wasChange ? "Đã trả tiền thừa. Đồ uống đang ở khay nhận hàng." : "Đã nhận lại tiền. Giao dịch đã hủy.");
            if (cash.takeSound()) sound.cashMotor();
            if (state.exitRequested && !cash.active()) {
                if (!cash.cancel(payment)) {
                    state.exitRequested = false;
                    camera.endInteraction();
                    captureMouse(window, state, true);
                }
            }
            const bool canUseDrink = !staff.active() && !cash.active() && !animation.active() && !animation.pressing() &&
                                     !camera.interacting() && !camera.presentationActive() && !drink.inspecting() &&
                                     glfwGetWindowAttrib(window, GLFW_FOCUSED) &&
                                     (state.mouseCaptured && !ImGui::GetIO().WantCaptureMouse);
            drink.update(deltaTime, canUseDrink &&
                (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS));
            if (const int effect = drink.takeSound()) sound.effect(effect);
            camera.setDrinkMotion(drink.drinkBlend(), drink.time());
            camera.setPickupMotion(drink.pickingUp() && !drink.pickupFromTable() ?
                std::sin(drink.pickupProgress() * 3.14159265f) : 0.0f);
            if (!camera.presentationActive()) camera.focusPayment(cash.active());
            if (camera.interacting() && !camera.transitioning() && !cash.active() && state.mouseCaptured)
                captureMouse(window, state, false);
            const bool walking = state.mouseCaptured && !staff.doorBusy() && !staff.cratePlacing() && !camera.interacting() && !camera.presentationActive() && !drink.inspecting() &&
                                 glfwGetWindowAttrib(window, GLFW_FOCUSED) &&
                                 !ImGui::GetIO().WantCaptureKeyboard;
            const auto down = [&](int key) { return walking && glfwGetKey(window, key) == GLFW_PRESS; };
            int frameWidth = 0, frameHeight = 0;
            glfwGetFramebufferSize(window, &frameWidth, &frameHeight);
            if (frameHeight > 0)
                camera.setInteractionAspect(static_cast<float>(frameWidth) * sceneRatio / frameHeight);
            camera.update(deltaTime, static_cast<float>(down(GLFW_KEY_W)) - down(GLFW_KEY_S),
                          static_cast<float>(down(GLFW_KEY_D)) - down(GLFW_KEY_A),
                          down(GLFW_KEY_LEFT_SHIFT) || down(GLFW_KEY_RIGHT_SHIFT));
            if (staff.active()) staff.updateAim(camera, machine);
            const auto moving = animation.productIndex() >= 0 ?
                animation.deliveryPosition(machine.productPosition(animation.productIndex())) : glm::vec3(0, 2.65f, 0);
            camera.updatePresentation(deltaTime, options.cinematic, animation.active(), animation.progress(), moving);
            const float targetRatio = camera.interacting() && !camera.presentationActive() ?
                1.0f - (1.0f - sceneRatio) * camera.interactionBlend() : 1.0f;
            state.viewportRatio += (targetRatio - state.viewportRatio) *
                                   (1.0f - std::exp(-12.0f * deltaTime));
            previousTime = currentTime;

            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();

            int width = 0;
            int height = 0;
            int windowWidth = 0;
            int windowHeight = 0;
            glfwGetFramebufferSize(window, &width, &height);
            glfwGetWindowSize(window, &windowWidth, &windowHeight);
            const int sceneWidth = static_cast<int>(static_cast<float>(width) * state.viewportRatio);
            const float sceneWidthPoints =
                static_cast<float>(windowWidth) * state.viewportRatio;
            double cursorX = windowWidth * state.viewportRatio * 0.5, cursorY = windowHeight * 0.5;
            if (!state.mouseCaptured) glfwGetCursorPos(window, &cursorX, &cursorY);
            if (!staff.active() && !cash.active() && !camera.transitioning() && width > 0 && height > 0 &&
                windowWidth > 0 && windowHeight > 0 && cursorX < sceneWidthPoints)
                interaction.hover(static_cast<float>(cursorX * width / windowWidth),
                                  static_cast<float>(cursorY * height / windowHeight), sceneWidth, height, camera);
            else if (!staff.active()) machine.hover(-1);
            renderer.render(machine, animation, camera, cash, payment, drink, options, sceneWidth, height, &staff);
            if (drink.pickingUp() && !camera.interacting() && !state.mouseCaptured) captureMouse(window, state, true);
            if (cash.active() && !state.mouseCaptured && glfwGetWindowAttrib(window, GLFW_FOCUSED)) {
                camera.focusPayment(true);
                captureMouse(window, state, true);
            }
            drawContextHints(state);
            if ((!camera.interacting() || cash.state() == CashInteraction::State::Held) &&
                state.mouseCaptured && !camera.presentationActive() && !drink.inspecting()) {
                auto* draw = ImGui::GetForegroundDrawList();
                draw->AddCircleFilled(ImVec2(sceneWidthPoints * 0.5f, windowHeight * 0.5f), 2,
                                      IM_COL32(35, 90, 65, 220));
            }
            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            glfwSwapBuffers(window);
        }
    } catch (const std::exception& error) {
        std::cerr << "Application error: " << error.what() << '\n';
        exitCode = 1;
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return exitCode;
}
