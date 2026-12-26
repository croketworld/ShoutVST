#include "Editor.h"
#include "FakeServer.h"
#include "PluginPair.h"

#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest/doctest.h>
#include <vstgui/lib/cframe.h>
#include <vstgui/lib/coffscreencontext.h>
#include <vstgui/lib/platform/iplatformfont.h>
#include <vstgui/lib/platform/platformfactory.h>
#include <vstgui/lib/platform/win32/direct2d/d2dgraphicscontext.h>
#include <vstgui/lib/platform/win32/win32factory.h>
#include <vstgui/lib/vstguiinit.h>

#include <windows.h>
#include <d2d1_1.h>
#include <d3d11.h>
#include <dxgi.h>
#include <ole2.h>
#include <wrl/client.h>

#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <vector>

using namespace crkwshout;
using namespace crkwshout::plugin;
using namespace crkwshout::test;
using namespace VSTGUI;
using Microsoft::WRL::ComPtr;

namespace {

constexpr int leftField = 200;
constexpr int rightField = 542;

/// The middle of a row in a panel that begins at a height.
int rowAt(int panelTop, int index)
{
    return panelTop + 45 + index * 32;
}

/// Lets VSTGUI draw in memory with the processor, where Windows does not draw the window.
void addDrawingDevice()
{
    const auto& factory = *getPlatformFactory().asWin32Factory();
    const auto& devices = static_cast<const D2DGraphicsDeviceFactory&>(factory.getGraphicsDeviceFactory());
    if (devices.getDeviceForScreen(DefaultScreenIdentifier)) return;

    ComPtr<ID3D11Device> device;
    ComPtr<IDXGIDevice> output;
    ComPtr<ID2D1Factory1> direct2d;
    ComPtr<ID2D1Device> drawing;
    REQUIRE(SUCCEEDED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, nullptr)));
    REQUIRE(SUCCEEDED(device.As(&output)));
    REQUIRE(SUCCEEDED(factory.getD2DFactory()->QueryInterface(IID_PPV_ARGS(&direct2d))));
    REQUIRE(SUCCEEDED(direct2d->CreateDevice(output.Get(), &drawing)));
    devices.addDevice(std::make_shared<D2DGraphicsDevice>(drawing.Get()));
}
/// The window inside another one, as an audio program shows it.
class Window {
public:
    explicit Window(Controller& controller, Language language)
        : editor(Steinberg::owned(new Editor(controller, language)))
    {
        VSTGUI::init(GetModuleHandleW(nullptr));
        parent_ = CreateWindowExW(0, L"STATIC", L"CrkwShout", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 0, 0, 740, 580, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
        REQUIRE(parent_);
        REQUIRE(static_cast<Steinberg::IPlugView*>(editor)->attached(parent_, Steinberg::kPlatformTypeHWND) == Steinberg::kResultOk);
        REQUIRE(static_cast<bool>(frame()));
        pump(250);
    }

    ~Window()
    {
        static_cast<Steinberg::IPlugView*>(editor)->removed();
        DestroyWindow(parent_);
        editor = nullptr;
        VSTGUI::exit();
    }

    [[nodiscard]] CFrame* frame() const { return editor->getFrame(); }

    /// Lets the window work for a while.
    static void pump(int milliseconds)
    {
        const auto end = GetTickCount64() + static_cast<ULONGLONG>(milliseconds);
        do {
            for (MSG message; PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE);) {
                TranslateMessage(&message);
                DispatchMessageW(&message);
            }
            Sleep(5);
        } while (GetTickCount64() < end);
    }

    static bool until(const std::function<bool()>& condition)
    {
        for (int i = 0; i < 400; ++i) {
            if (condition()) return true;
            pump(25);
        }
        return false;
    }

    template <typename View>
    View* at(int left, int top) const
    {
        auto* view = dynamic_cast<View*>(frame()->getViewAt({static_cast<CCoord>(left), static_cast<CCoord>(top)}, GetViewOptions().deep().includeInvisible()));
        REQUIRE(static_cast<bool>(view));
        return view;
    }

    void click(int left, int top) const
    {
        const auto window = GetWindow(parent_, GW_CHILD);
        const auto place = MAKELPARAM(left, top);
        SendMessageW(window, WM_MOUSEMOVE, 0, place);
        SendMessageW(window, WM_LBUTTONDOWN, MK_LBUTTON, place);
        SendMessageW(window, WM_LBUTTONUP, 0, place);
        pump(150);
    }

    /// Clicks on a field, chooses its text and types another one.
    void type(int left, int top, const std::wstring& text) const
    {
        click(left, top);
        const auto field = FindWindowExW(GetWindow(parent_, GW_CHILD), nullptr, L"EDIT", nullptr);
        REQUIRE(field);
        SendMessageW(field, EM_SETSEL, 0, -1);
        if (text.empty()) SendMessageW(field, WM_CLEAR, 0, 0);
        for (const auto letter : text) SendMessageW(field, WM_CHAR, letter, 0);
        pump(50);
    }

    [[nodiscard]] std::string status() const { return at<CMultiLineTextLabel>(200, 484)->getText().getString(); }

    /// Saves a picture if CRKWSHOUT_PICTURES says where.
    void picture(const std::string& name) const
    {
        char folder[MAX_PATH]{};
        if (GetEnvironmentVariableA("CRKWSHOUT_PICTURES", folder, MAX_PATH) == 0) return;
        frame()->setFocusView(nullptr);
        addDrawingDevice();
        const auto context = COffscreenContext::create(frame()->getViewSize().getSize(), 2);
        REQUIRE(static_cast<bool>(context));
        context->beginDraw();
        frame()->drawRect(context, frame()->getViewSize());
        context->endDraw();
        const auto png = getPlatformFactory().createBitmapMemoryPNGRepresentation(context->getBitmap()->getPlatformBitmap());
        std::ofstream(std::string(folder) + "\\" + name + ".png", std::ios::binary).write(reinterpret_cast<const char*>(png.data()), static_cast<std::streamsize>(png.size()));
        CHECK(png.size() > 20000);
    }

    Steinberg::IPtr<Editor> editor;

private:
    HWND parent_ = nullptr;
};

void setServer(PluginPair& plugin, const FakeServer& server)
{
    auto settings = plugin.controller->settings();
    settings.host = "127.0.0.1";
    settings.port = server.port();
    settings.password = "secreta";
    plugin.controller->change(settings);
}

double widthOf(CFontRef font, const std::string& words)
{
    const UTF8String text(words);
    return font->getFontPainter()->getStringWidth(nullptr, text.getPlatformString(), true);
}

/// The texts that do not fit in their place.
std::vector<std::string> cutTexts(CViewContainer& container)
{
    std::vector<std::string> cut;
    container.forEachChild([&cut](CView* view) {
        if (auto* inner = view->asViewContainer()) {
            const auto more = cutTexts(*inner);
            cut.insert(cut.end(), more.begin(), more.end());
        }
        if (dynamic_cast<CTextEdit*>(view) || dynamic_cast<CMultiLineTextLabel*>(view)) return;
        if (auto* label = dynamic_cast<CTextLabel*>(view); label && widthOf(label->getFont(), label->getText().getString()) > label->getWidth()) cut.push_back(label->getText().getString());
        if (auto* button = dynamic_cast<CTextButton*>(view); button && widthOf(button->getFont(), button->getTitle().getString()) > button->getWidth() - 10) cut.push_back(button->getTitle().getString());
    });
    return cut;
}

std::string joined(const std::vector<std::string>& words)
{
    std::string line;
    for (const auto& word : words) line += word + "; ";
    return line;
}

} // namespace

TEST_CASE("The window shows the settings and keeps what the user types")
{
    PluginPair plugin;
    const Window window(*plugin.controller, Language::Spanish);
    CHECK(window.at<CTextEdit>(leftField, rowAt(52, 0))->getText().getString() == "localhost");
    CHECK(window.at<CTextEdit>(leftField, rowAt(52, 1))->getText().getString() == "8000");
    CHECK(window.at<COptionMenu>(leftField, rowAt(314, 2))->getCurrentIndex() >= 0);

    window.type(leftField, rowAt(52, 0), L"radio.example");
    window.type(leftField, rowAt(52, 1), L"8010");
    window.type(leftField, rowAt(52, 3), L"clave ñ");
    window.type(rightField, rowAt(52, 5), L"Música en directo");
    const auto& settings = plugin.controller->settings();
    CHECK(settings.host == "radio.example");
    CHECK(settings.port == 8010);
    CHECK(settings.password == "clave ñ");
    CHECK(settings.description == "Música en directo");
    CHECK(plugin.project().find("radio.example") != std::string::npos);
    CHECK(window.at<CTextEdit>(leftField, rowAt(52, 3))->getSecureStyle());
}

TEST_CASE("Only the bitrates that work are offered")
{
    PluginPair plugin;
    const Window window(*plugin.controller, Language::Spanish);
    auto* format = window.at<COptionMenu>(leftField, rowAt(314, 0));
    auto* bitrate = window.at<COptionMenu>(leftField, rowAt(314, 2));
    const auto forMp3 = bitrate->getNbEntries();
    format->setCurrent(1);
    format->valueChanged();
    CHECK(plugin.controller->settings().format == AudioFormat::OggVorbis);
    CHECK(bitrate->getNbEntries() != forMp3);
    bitrate->setCurrent(bitrate->getNbEntries() - 1);
    bitrate->valueChanged();
    CHECK(std::to_string(plugin.controller->settings().bitrate) == bitrate->getCurrent()->getTitle().getString());
}

TEST_CASE("Connecting again after a cut is off until the user asks for it")
{
    PluginPair plugin;
    const Window window(*plugin.controller, Language::Spanish);
    CHECK_FALSE(plugin.controller->settings().reconnect);
    window.click(378, 433);
    CHECK(Window::until([&] { return plugin.controller->settings().reconnect; }));
    CHECK(window.at<CCheckBox>(378, 433)->getValue() == 1.0F);
    window.click(378, 433);
    CHECK(Window::until([&] { return !plugin.controller->settings().reconnect; }));
}

TEST_CASE("Wrong data is told in the window")
{
    PluginPair plugin;
    const Window window(*plugin.controller, Language::Spanish);
    CHECK(window.status() == "Sin conectar");
    window.click(504, 484);
    CHECK(Window::until([&] { return window.status() == "Escribe la contraseña."; }));
    window.type(leftField, rowAt(52, 3), L"x");
    window.type(leftField, rowAt(52, 1), L"99999");
    window.click(504, 484);
    CHECK(Window::until([&] { return window.status() == "El puerto debe ser un número entre 1 y 65535."; }));
    window.type(leftField, rowAt(52, 1), L"");
    CHECK(plugin.controller->settings().port == -1);
}

TEST_CASE("A whole broadcast from the window")
{
    for (const auto language : {Language::Spanish, Language::English}) {
        const std::string suffix = language == Language::Spanish ? "-es" : "-en";
        const FakeServer server(ServerKind::Icecast);
        PluginPair plugin;
        setServer(plugin, server);
        const Window window(*plugin.controller, language);
        CHECK_FALSE(window.at<CTextButton>(628, 484)->getMouseEnabled());
        CHECK_FALSE(window.at<CTextButton>(435, 382)->getMouseEnabled());
        window.picture("ventana" + suffix);

        window.click(504, 484);
        REQUIRE(Window::until([&] { return window.status() == text(TextId::Live, language); }));
        CHECK_FALSE(window.at<CTextEdit>(leftField, rowAt(52, 0))->getMouseEnabled());
        CHECK_FALSE(window.at<CTextButton>(504, 484)->getMouseEnabled());
        window.type(rightField, 341, language == Language::Spanish ? L"Canción de prueba" : L"Test song");
        window.click(435, 382);
        CHECK(Window::until([&] { return server.titles().size() == 1; }));
        window.picture("directo" + suffix);

        window.click(628, 484);
        REQUIRE(Window::until([&] { return window.status() == text(TextId::Stopped, language); }));
        CHECK(window.at<CTextEdit>(leftField, rowAt(52, 0))->getMouseEnabled());
        CHECK(server.ended());
    }
}

TEST_CASE("The page about the plug-in opens, links and closes")
{
    PluginPair plugin;
    std::vector<std::string> pages;
    plugin.controller->openPage = [&pages](const std::string& page) { pages.push_back(page); };
    for (const auto language : {Language::Spanish, Language::English}) {
        const Window window(*plugin.controller, language);
        for (int turn = 0; turn < 2; ++turn) {
            window.click(624, 26);
            if (turn == 0) window.picture(language == Language::Spanish ? "acerca-es" : "acerca-en");
            window.click(245, 287);
            window.click(447, 287);
            window.click(210, 337);
            Window::pump(300);
            CHECK(static_cast<bool>(window.at<CTextEdit>(leftField, rowAt(52, 0))));
        }
    }
    REQUIRE(pages.size() == 8);
    CHECK(pages[0] == "https://github.com/croketworld/CrkwShout");
    CHECK(pages[1] == "https://github.com/croketworld/CrkwShout/issues/new");
}

TEST_CASE("Another project changes the window, and it can be opened again")
{
    PluginPair plugin;
    PluginPair other;
    auto settings = other.controller->settings();
    settings.name = "Otra radio";
    other.controller->change(settings);
    auto project = other.project();
    {
        const Window window(*plugin.controller, Language::Spanish);
        Steinberg::MemoryStream stream(project.data(), static_cast<Steinberg::TSize>(project.size()));
        CHECK(plugin.controller->setComponentState(&stream) == Steinberg::kResultOk);
        Window::pump(300);
        CHECK(window.at<CTextEdit>(rightField, rowAt(52, 0))->getText().getString() == "Otra radio");
    }
    const Window again(*plugin.controller, Language::Spanish);
    CHECK(again.at<CTextEdit>(rightField, rowAt(52, 0))->getText().getString() == "Otra radio");
}

TEST_CASE("Every text fits, also at 150 %")
{
    for (const auto language : {Language::Spanish, Language::English}) {
        PluginPair plugin;
        const Window window(*plugin.controller, language);
        CHECK(joined(cutTexts(*window.frame())) == "");
        const auto* status = window.at<CMultiLineTextLabel>(200, 484);
        for (int error = 1; error <= static_cast<int>(StreamError::NetworkTooSlow); ++error) {
            const std::string words = text(static_cast<StreamError>(error), language);
            CAPTURE(words);
            CHECK(widthOf(status->getFont(), words) < status->getWidth() * 1.8);
        }
        window.click(624, 26);
        CHECK(joined(cutTexts(*window.frame())) == "");
        window.click(210, 337);
        Window::pump(300);
        CHECK(window.editor->setContentScaleFactor(1.5F) == Steinberg::kResultOk);
        Window::pump(200);
        CHECK(window.frame()->getZoom() == doctest::Approx(1.5));
        Steinberg::ViewRect size;
        CHECK(static_cast<Steinberg::IPlugView*>(window.editor)->getSize(&size) == Steinberg::kResultTrue);
        CHECK(size.getWidth() == 1050);
    }
}

/// These tests open windows, so they only run where someone has said that it does not matter.
int main(int count, char** arguments)
{
    char answer[2]{};
    if (GetEnvironmentVariableA("CRKWSHOUT_DISPOSABLE_WINDOWS", answer, 2) != 1 || answer[0] != '1') return 0;
    // The audio program does this before it opens the window.
    if (FAILED(OleInitialize(nullptr))) return 1;
    const auto result = doctest::Context(count, arguments).run();
    OleUninitialize();
    return result;
}