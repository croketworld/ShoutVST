#include "Editor.h"

#ifdef __linux__
#include "LinuxRunLoop.h"
#endif
#include "PluginIds.h"
#include "crkwshout/SettingsValidator.h"

#include <vstgui/lib/cframe.h>
#include <vstgui/lib/cgradient.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <iterator>

using namespace VSTGUI;

namespace crkwshout::plugin {
namespace {

constexpr CCoord windowWidth = 700;
constexpr CCoord windowHeight = 520;
constexpr CCoord panelWidth = 326;
constexpr CCoord rowHeight = 32;
constexpr CCoord labelWidth = 122;
constexpr CCoord leftPanel = 16;
constexpr CCoord rightPanel = 358;
constexpr Steinberg::int32 refreshEvery = 100; // milliseconds

const CColor windowColour{24, 27, 32};
const CColor panelColour{37, 41, 48};
const CColor fieldColour{18, 20, 24};
const CColor lineColour{92, 99, 112};
const CColor textColour{238, 240, 243};
const CColor quietColour{176, 182, 193};
const CColor startColour{23, 105, 60};
const CColor stopColour{168, 38, 38};
const CColor plainColour{58, 64, 75};
const CColor errorColour{255, 138, 128};
const CColor liveColour{122, 214, 153};

#ifdef _WIN32
constexpr const char* fontName = "Segoe UI";
#else
constexpr const char* fontName = "DejaVu Sans";
#endif

// Steinberg asks for these very words, in every language.
constexpr const char* trademark = "VST is a registered trademark of Steinberg Media Technologies GmbH.";

const std::array<std::string, 4> protocolNames{"Icecast", "Icecast 1.x", "SHOUTcast", "RoarAudio"};
const std::array<std::string, 2> formatNames{"MP3", "OGG Vorbis"};

SharedPointer<CFontDesc> font(CCoord size, int32_t style = 0)
{
    return makeOwned<CFontDesc>(fontName, size, style);
}

CRect box(CCoord left, CCoord top, CCoord width, CCoord height)
{
    return {left, top, left + width, top + height};
}

/// The place of a row inside a panel.
CRect row(CCoord panelLeft, CCoord panelTop, int index)
{
    return box(panelLeft + 12, panelTop + 32 + index * rowHeight, panelWidth - 24, 26);
}

CTextLabel* makeLabel(const CRect& place, const std::string& words, CCoord size, CColor colour, int32_t style = 0)
{
    auto* label = new CTextLabel(place, words.c_str());
    label->setFont(font(size, style));
    label->setFontColor(colour);
    label->setBackColor(kTransparentCColor);
    label->setStyle(CParamDisplay::kNoFrame);
    label->setHoriAlign(kLeftText);
    return label;
}

CMultiLineTextLabel* makeParagraph(const CRect& place, CColor colour)
{
    auto* label = new CMultiLineTextLabel(place);
    label->setLineLayout(CMultiLineTextLabel::LineLayout::wrap);
    label->setFont(font(13));
    label->setFontColor(colour);
    label->setBackColor(kTransparentCColor);
    label->setStyle(CParamDisplay::kNoFrame);
    label->setHoriAlign(kLeftText);
    return label;
}

void dress(CParamDisplay& field)
{
    field.setFont(font(13));
    field.setFontColor(textColour);
    field.setBackColor(fieldColour);
    field.setFrameColor(lineColour);
    field.setHoriAlign(kLeftText);
    field.setTextInset({6, 0});
}

void allow(CControl& control, bool isAllowed)
{
    control.setMouseEnabled(isAllowed);
    control.setWantsFocus(isAllowed);
    control.setAlphaValue(isAllowed ? 1.0F : 0.5F);
}

template <typename Container, typename Value>
int32_t indexOf(const Container& values, const Value& wanted)
{
    const auto place = std::ranges::find(values, wanted);
    return place == std::ranges::end(values) ? 0 : static_cast<int32_t>(std::distance(std::ranges::begin(values), place));
}

} // namespace

Editor::Editor(Controller& controller, Language language)
    : VSTGUIEditor(&controller)
    , controller_(controller)
    , language_(language)
{
    Steinberg::ViewRect size(0, 0, static_cast<Steinberg::int32>(windowWidth), static_cast<Steinberg::int32>(windowHeight));
    setRect(size);
    setIdleRate(refreshEvery);
}

bool PLUGIN_API Editor::open(void* parent, const PlatformType& platformType)
{
    frame = new CFrame(box(0, 0, windowWidth, windowHeight), this);
    frame->setBackgroundColor(windowColour);
    buildConnection();
    buildAudio();
    buildDetails();
    buildNowPlaying();
    buildReconnect();
    buildFooter();
    if (!openFrame(parent, platformType)) {
        close();
        return false;
    }

    frame->setZoom(scale_);
    load();
    refresh();
    return true;
}

bool Editor::openFrame(void* parent, const PlatformType& platformType)
{
#ifdef __linux__
    VSTGUI::X11::FrameConfig config;
    config.runLoop = LinuxRunLoop::from(plugFrame);
    return config.runLoop && frame->open(parent, platformType, &config);
#else
    return frame->open(parent, platformType);
#endif
}

#ifdef __linux__
Steinberg::tresult PLUGIN_API Editor::isPlatformTypeSupported(Steinberg::FIDString type)
{
    // The SDK says yes to Wayland too, but this window only knows X11.
    return type && std::strcmp(type, Steinberg::kPlatformTypeX11EmbedWindowID) == 0 ? Steinberg::kResultTrue : Steinberg::kResultFalse;
}
#endif

void PLUGIN_API Editor::close()
{
    if (!frame) return;
    actions_.clear();
    settingControls_.clear();
    textFields_.clear();
    shownState_.reset();
    about_.reset();
    isAboutLeaving_ = false;
    auto* old = frame;
    frame = nullptr;
    old->forget();
}

Steinberg::tresult PLUGIN_API Editor::setContentScaleFactor(ScaleFactor factor)
{
    if (!(factor >= 0.5F && factor <= 8.0F)) return Steinberg::kResultFalse;
    scale_ = factor;
    Steinberg::ViewRect size(0, 0, static_cast<Steinberg::int32>(std::lround(windowWidth * scale_)),
        static_cast<Steinberg::int32>(std::lround(windowHeight * scale_)));
    setRect(size);
    if (!frame) return Steinberg::kResultOk;
    frame->setZoom(scale_);
    if (plugFrame) plugFrame->resizeView(this, &size);
    return Steinberg::kResultOk;
}

void Editor::buildConnection()
{
    constexpr CCoord top = 52;
    addPanel(box(leftPanel, top, panelWidth, 250), TextId::Connection);
    addField(row(leftPanel, top, 0), TextId::Host, &Settings::host);
    const auto portRow = row(leftPanel, top, 1);
    frame->addView(makeLabel(box(portRow.left, portRow.top, labelWidth, 26), text(TextId::Port, language_), 13, textColour));
    port_ = addEdit(box(portRow.left + labelWidth, portRow.top, 80, 26), [this] { store(); });
    settingControls_.push_back(port_);
    addField(row(leftPanel, top, 2), TextId::User, &Settings::user);
    addField(row(leftPanel, top, 3), TextId::Password, &Settings::password);
    textFields_.back().edit->setSecureStyle(true);
    addField(row(leftPanel, top, 4), TextId::Mount, &Settings::mount);
    protocol_ = addMenu(row(leftPanel, top, 5), TextId::Protocol, protocolNames, [this] { store(); });
    frame->addView(makeLabel(box(leftPanel + 12, top + 226, panelWidth - 24, 18), text(TextId::PasswordNotSaved, language_), 11, quietColour));
}

void Editor::buildAudio()
{
    constexpr CCoord top = 314;
    addPanel(box(leftPanel, top, panelWidth, 134), TextId::Encoding);
    std::vector<std::string> rates;
    for (const auto rate : acceptedSampleRates()) rates.push_back(std::to_string(rate));
    format_ = addMenu(row(leftPanel, top, 0), TextId::Format, formatNames, [this] { fillBitrates(); });
    sampleRate_ = addMenu(row(leftPanel, top, 1), TextId::SampleRate, rates, [this] { fillBitrates(); });
    bitrate_ = addMenu(row(leftPanel, top, 2), TextId::Bitrate, {}, [this] { store(); });
}

void Editor::buildDetails()
{
    constexpr CCoord top = 52;
    addPanel(box(rightPanel, top, panelWidth, 230), TextId::StreamInfo);
    addField(row(rightPanel, top, 0), TextId::Name, &Settings::name);
    addField(row(rightPanel, top, 1), TextId::Url, &Settings::url);
    addField(row(rightPanel, top, 2), TextId::Genre, &Settings::genre);
    addField(row(rightPanel, top, 3), TextId::Artist, &Settings::artist);
    addField(row(rightPanel, top, 4), TextId::Title, &Settings::title);
    addField(row(rightPanel, top, 5), TextId::Description, &Settings::description);
}

void Editor::buildNowPlaying()
{
    constexpr CCoord top = 294;
    addPanel(box(rightPanel, top, panelWidth, 116), TextId::CurrentTitle);
    title_ = addEdit(box(rightPanel + 12, top + 34, panelWidth - 24, 26), [this] { nowPlaying_ = singleLine(title_->getText().getString()); });
    sendTitle_ = addButton(*frame, box(rightPanel + 12, top + 72, 130, 32), TextId::SendTitle, plainColour, [this] { controller_.sendTitle(nowPlaying_); });
}

void Editor::buildReconnect()
{
    reconnect_ = new CCheckBox(box(rightPanel + 12, 420, panelWidth - 24, 26), this, -1, text(TextId::Reconnect, language_));
    reconnect_->setFont(font(13));
    reconnect_->setFontColor(textColour);
    reconnect_->setBoxFillColor(fieldColour);
    reconnect_->setBoxFrameColor(lineColour);
    reconnect_->setCheckMarkColor(textColour);
    frame->addView(reconnect_);
    onChange(reconnect_, [this] { store(); });
    settingControls_.push_back(reconnect_);
}

void Editor::buildFooter()
{
    frame->addView(makeLabel(box(leftPanel, 10, 300, 32), "CrkwShout", 20, textColour, kBoldFace));
    addButton(*frame, box(windowWidth - 136, 12, 120, 28), TextId::About, plainColour, [this] { showAbout(); });
    statusLine_ = makeParagraph(box(leftPanel, 460, 420, 48), textColour);
    statusLine_->setVerticalCentered(true);
    frame->addView(statusLine_);
    connect_ = addButton(*frame, box(448, 466, 112, 36), TextId::Connect, startColour, [this] { controller_.goLive(); });
    disconnect_ = addButton(*frame, box(572, 466, 112, 36), TextId::Disconnect, stopColour, [this] { controller_.endLive(); });
}

void Editor::addPanel(const CRect& place, TextId title)
{
    auto* panel = makeLabel(place, "", 13, textColour);
    panel->setStyle(CParamDisplay::kRoundRectStyle | CParamDisplay::kNoFrame);
    panel->setRoundRectRadius(6);
    panel->setBackColor(panelColour);
    panel->setMouseEnabled(false);
    frame->addView(panel);
    frame->addView(makeLabel(box(place.left + 12, place.top + 6, place.getWidth() - 24, 20), text(title, language_), 13, textColour, kBoldFace));
}

CTextEdit* Editor::addEdit(const CRect& place, Action action)
{
    auto* edit = new CTextEdit(place, this, -1);
    dress(*edit);
    edit->setImmediateTextChange(true);
    frame->addView(edit);
    onChange(edit, std::move(action));
    return edit;
}

void Editor::addField(const CRect& place, TextId label, std::string Settings::* member)
{
    frame->addView(makeLabel(box(place.left, place.top, labelWidth, 26), text(label, language_), 13, textColour));
    auto* edit = addEdit({place.left + labelWidth, place.top, place.right, place.bottom}, [this] { store(); });
    textFields_.push_back({edit, member});
    settingControls_.push_back(edit);
}

COptionMenu* Editor::addMenu(const CRect& place, TextId label, std::span<const std::string> names, Action action)
{
    frame->addView(makeLabel(box(place.left, place.top, labelWidth, 26), text(label, language_), 13, textColour));
    auto* menu = new COptionMenu({place.left + labelWidth, place.top, place.right, place.bottom}, this, -1);
    dress(*menu);
    menu->setStyle(COptionMenu::kCheckStyle);
    for (const auto& name : names) menu->addEntry(name.c_str());
    frame->addView(menu);
    onChange(menu, std::move(action));
    settingControls_.push_back(menu);
    return menu;
}

CTextButton* Editor::addButton(CViewContainer& parent, const CRect& place, TextId label, CColor colour, Action action)
{
    auto* button = new CTextButton(place, this, -1, text(label, language_));
    const auto plain = owned(CGradient::create(0, 1, colour, colour));
    button->setFont(font(13));
    button->setTextColor(textColour);
    button->setTextColorHighlighted(textColour);
    button->setGradient(plain);
    button->setGradientHighlighted(plain);
    button->setFrameColor(lineColour);
    button->setFrameColorHighlighted(textColour);
    button->setRoundRadius(5);
    parent.addView(button);
    onChange(button, std::move(action));
    return button;
}

void Editor::onChange(CControl* control, Action action)
{
    control->setTag(static_cast<int32_t>(actions_.size()));
    actions_.emplace_back(control, std::move(action));
}

void Editor::valueChanged(CControl* control)
{
    if (!frame || isLoading_) return;
    // A button calls twice: when it goes down and when it comes up.
    if (dynamic_cast<CTextButton*>(control) && control->getValue() != control->getMax()) return;
    const auto found = std::ranges::find(actions_, control, &std::pair<CControl*, Action>::first);
    if (found == actions_.end()) return;
    const auto action = found->second;
    action();
}

CMessageResult Editor::notify(CBaseObject* sender, const char* message)
{
    const auto result = VSTGUIEditor::notify(sender, message);
    if (message != CVSTGUITimer::kMsgTimer || !frame) return result;
    if (isAboutLeaving_) hideAbout();
    refresh();
    return result;
}

/// Shows the settings of the controller.
void Editor::load()
{
    isLoading_ = true;
    const auto& settings = controller_.settings();
    for (const auto& [edit, member] : textFields_) edit->setText((settings.*member).c_str());
    port_->setText(settings.port < 0 ? "" : std::to_string(settings.port).c_str());
    protocol_->setCurrent(static_cast<int32_t>(settings.protocol));
    reconnect_->setValue(settings.reconnect ? reconnect_->getMax() : reconnect_->getMin());
    reconnect_->invalid();
    format_->setCurrent(static_cast<int32_t>(settings.format));
    sampleRate_->setCurrent(indexOf(acceptedSampleRates(), settings.sampleRate));
    title_->setText(nowPlaying_.c_str());
    loads_ = controller_.loads();
    isLoading_ = false;
    fillBitrates();
}

/// Offers only the bitrates that work with the format and the sample rate.
void Editor::fillBitrates()
{
    const auto format = static_cast<AudioFormat>(format_->getCurrentIndex());
    const auto rate = acceptedSampleRates()[static_cast<std::size_t>(std::max(sampleRate_->getCurrentIndex(), 0))];
    const auto accepted = bitratesFor(format, rate);
    bitrates_.assign(accepted.begin(), accepted.end());

    isLoading_ = true;
    bitrate_->removeAllEntry();
    for (const auto bitrate : bitrates_) bitrate_->addEntry(std::to_string(bitrate).c_str());
    bitrate_->setCurrent(indexOf(bitrates_, closestBitrate(format, rate, controller_.settings().bitrate)));
    bitrate_->invalid();
    isLoading_ = false;
    store();
}

/// Passes what is on the window to the controller.
void Editor::store()
{
    auto settings = controller_.settings();
    for (const auto& [edit, member] : textFields_) settings.*member = singleLine(edit->getText().getString());
    settings.port = parseNumber(port_->getText().getString());
    settings.protocol = static_cast<Protocol>(std::max(protocol_->getCurrentIndex(), 0));
    settings.reconnect = reconnect_->getValue() == reconnect_->getMax();
    settings.format = static_cast<AudioFormat>(std::max(format_->getCurrentIndex(), 0));
    settings.sampleRate = acceptedSampleRates()[static_cast<std::size_t>(std::max(sampleRate_->getCurrentIndex(), 0))];
    const auto chosen = static_cast<std::size_t>(std::max(bitrate_->getCurrentIndex(), 0));
    if (chosen < bitrates_.size()) settings.bitrate = bitrates_[chosen];
    controller_.change(std::move(settings));
}

void Editor::refresh()
{
    if (loads_ != controller_.loads()) load();
    controller_.refreshStatus();
    showStatus(controller_.status());
}

void Editor::showStatus(const StreamStatus& status)
{
    const auto line = describe(status, language_);
    if (line != statusLine_->getText().getString()) statusLine_->setText(line.c_str());
    const auto isError = status.state == StreamState::Stopped && status.error != StreamError::None;
    statusLine_->setFontColor(isError ? errorColour : status.state == StreamState::Live ? liveColour : textColour);

    if (shownState_ == status.state) return;
    shownState_ = status.state;
    const auto isStopped = status.state == StreamState::Stopped;
    for (auto* control : settingControls_) allow(*control, isStopped);
    allow(*connect_, isStopped);
    allow(*disconnect_, !isStopped && status.state != StreamState::Stopping);
    allow(*sendTitle_, status.state == StreamState::Live);
}

void Editor::showAbout()
{
    if (about_) return;
    auto* page = new CViewContainer(box(0, 0, windowWidth, windowHeight));
    page->setBackgroundColor(windowColour);
    page->addView(makeLabel(box(150, 130, 400, 40), "CrkwShout", 28, textColour, kBoldFace));
    page->addView(makeLabel(box(150, 176, 400, 24), std::string(text(TextId::Version, language_)) + " " CRKWSHOUT_VERSION " · CroketWorld", 13, textColour));
    auto* credits = makeParagraph(box(150, 206, 400, 44), quietColour);
    credits->setText(text(TextId::Credits, language_));
    page->addView(credits);
    addButton(*page, box(150, 270, 190, 34), TextId::SourceCode, plainColour, [this] { controller_.openPage(sourceCodeUrl); });
    addButton(*page, box(352, 270, 190, 34), TextId::ReportProblem, plainColour, [this] { controller_.openPage(reportProblemUrl); });
    // The page cannot go while one of its buttons is still working: the timer takes it away.
    addButton(*page, box(150, 320, 120, 34), TextId::Close, startColour, [this] { isAboutLeaving_ = true; });
    auto* notice = makeParagraph(box(150, 372, 400, 44), quietColour);
    notice->setText(trademark);
    page->addView(notice);
    about_ = frame->beginModalViewSession(page);
}

void Editor::hideAbout()
{
    isAboutLeaving_ = false;
    if (!about_) return;
    actions_.resize(actions_.size() - 3);
    frame->endModalViewSession(*about_);
    about_.reset();
}

} // namespace crkwshout::plugin