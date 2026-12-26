#pragma once

#include "Controller.h"
#include "crkwshout/Language.h"
#include "crkwshout/Texts.h"

#include <pluginterfaces/gui/iplugviewcontentscalesupport.h>
#include <public.sdk/source/vst/vstguieditor.h>
#include <vstgui/lib/controls/cbuttons.h>
#include <vstgui/lib/controls/coptionmenu.h>
#include <vstgui/lib/controls/ctextedit.h>
#include <vstgui/lib/controls/ctextlabel.h>

#include <functional>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace crkwshout::plugin {

/// The window of the plug-in.
class Editor final : public Steinberg::Vst::VSTGUIEditor, public VSTGUI::IControlListener, public Steinberg::IPlugViewContentScaleSupport {
public:
    explicit Editor(Controller& controller, Language language = systemLanguage());

    bool PLUGIN_API open(void* parent, const VSTGUI::PlatformType& platformType) override;
    void PLUGIN_API close() override;
#ifdef __linux__
    Steinberg::tresult PLUGIN_API isPlatformTypeSupported(Steinberg::FIDString type) override;
#endif
    Steinberg::tresult PLUGIN_API setContentScaleFactor(ScaleFactor factor) override;
    void valueChanged(VSTGUI::CControl* control) override;
    VSTGUI::CMessageResult notify(VSTGUI::CBaseObject* sender, const char* message) override;

    OBJ_METHODS(Editor, VSTGUIEditor)
    DEFINE_INTERFACES
    DEF_INTERFACE(IPlugViewContentScaleSupport)
    END_DEFINE_INTERFACES(VSTGUIEditor)
    REFCOUNT_METHODS(VSTGUIEditor)

private:
    using Action = std::function<void()>;

    struct TextField {
        VSTGUI::CTextEdit* edit;
        std::string Settings::* member;
    };

    bool openFrame(void* parent, const VSTGUI::PlatformType& platformType);
    void buildConnection();
    void buildAudio();
    void buildDetails();
    void buildNowPlaying();
    void buildReconnect();
    void buildFooter();

    void addPanel(const VSTGUI::CRect& place, TextId title);
    VSTGUI::CTextEdit* addEdit(const VSTGUI::CRect& place, Action action);
    void addField(const VSTGUI::CRect& row, TextId label, std::string Settings::* member);
    VSTGUI::COptionMenu* addMenu(const VSTGUI::CRect& row, TextId label, std::span<const std::string> names, Action action);
    VSTGUI::CTextButton* addButton(VSTGUI::CViewContainer& parent, const VSTGUI::CRect& place, TextId label, VSTGUI::CColor colour, Action action);
    void onChange(VSTGUI::CControl* control, Action action);

    void load();
    void store();
    void fillBitrates();
    void refresh();
    void showStatus(const StreamStatus& status);
    void showAbout();
    void hideAbout();

    Controller& controller_;
    Language language_;
    double scale_ = 1;
    int loads_ = 0;
    bool isLoading_ = false;
    bool isAboutLeaving_ = false;
    std::string nowPlaying_;
    std::optional<StreamState> shownState_;
    VSTGUI::Optional<VSTGUI::ModalViewSessionID> about_;

    std::vector<std::pair<VSTGUI::CControl*, Action>> actions_;
    std::vector<VSTGUI::CControl*> settingControls_;
    std::vector<TextField> textFields_;
    std::vector<int> bitrates_;
    VSTGUI::CTextEdit* port_ = nullptr;
    VSTGUI::CTextEdit* title_ = nullptr;
    VSTGUI::COptionMenu* protocol_ = nullptr;
    VSTGUI::COptionMenu* format_ = nullptr;
    VSTGUI::COptionMenu* sampleRate_ = nullptr;
    VSTGUI::COptionMenu* bitrate_ = nullptr;
    VSTGUI::CCheckBox* reconnect_ = nullptr;
    VSTGUI::CTextButton* connect_ = nullptr;
    VSTGUI::CTextButton* disconnect_ = nullptr;
    VSTGUI::CTextButton* sendTitle_ = nullptr;
    VSTGUI::CMultiLineTextLabel* statusLine_ = nullptr;
};

} // namespace crkwshout::plugin