#include <Geode/Geode.hpp>
#include <Geode/modify/GManager.hpp>
#include <Geode/modify/AccountLayer.hpp>
#include <Geode/modify/AccountHelpLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <array>
#include <functional>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/Scrollbar.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/ui/Label.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/utils/general.hpp>
#include <Geode/loader/Dirs.hpp>
#include "slots.hpp"
#include "preview.hpp"
#include "trash.hpp"
#include <future>
#include <chrono>
#include <Geode/loader/ModEvent.hpp>
#include <Geode/binding/SimplePlayer.hpp>
#include <Geode/binding/GJAccountManager.hpp>
#include <Geode/binding/GameStatsManager.hpp>
#include "geode-profile.hpp"
#if defined(GEODE_IS_WINDOWS64)
#include <Geode/modify/CCFileUtilsWin32.hpp>

// SDK 6.1.0 exposes this virtual as public, while its matching import
// library exports the protected spelling. Only the access code differs.
#pragma comment(linker, "/alternatename:?getPathForFilename@CCFileUtilsWin32@cocos2d@@UEAA?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AEBV34@00@Z=?getPathForFilename@CCFileUtilsWin32@cocos2d@@MEAA?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AEBV34@00@Z")
#elif !defined(GEODE_IS_ARM_MAC) && !defined(GEODE_IS_ANDROID) && !defined(GEODE_IS_IOS)
#error Requires MacArm, Win64, Android or iOS with GD 2.2091
#endif
#include <KoreanText/API.hpp>
using namespace geode::prelude;
namespace {
auto const& rootPath() {
    static const std::filesystem::path dir(dirs::getSaveDir().native());
    return dir;
}
// Frozen before the first game save is read. Never switch a live manager.
int active = 0;
bool unavailable = false;
bool pathMismatch = false;
bool modDataFailed = false;
bool modDataPartial = false;
#ifdef GEODE_IS_ARM_MAC
std::string profileDirectory() {
    return (rootPath() / slots::prefix(active)).string();
}
#endif
}
$execute {
#ifdef GEODE_IS_ARM_MAC
    Hook* gameFolderHook = nullptr;
#endif
    int requested = slots::read(rootPath());
    if (requested) {
        unavailable = true;
#ifdef GEODE_IS_ARM_MAC
        // GD 2.2091 MacArm save directory helper used by the platformer journal.
        auto address = reinterpret_cast<void*>(geode::base::get()+0x420f80);
        const uint32_t signature[] = {0xd10183ff,0xa9025ff8,0xa90357f6,0xa9044ff4};
        if (slots::ready(rootPath(),requested) && !memcmp(address,signature,sizeof signature)) {
            active = requested;
            auto result = Mod::get()->hook(address,&profileDirectory,"Multi Profile save directory");
            if (result.isErr()) active = 0;
            else { gameFolderHook = result.unwrap(); unavailable = false; }
        }
#else
        if (slots::ready(rootPath(),requested)) {
            active = requested;
            unavailable = false;
        }
#endif
    }
    if (active) {
        bool committed=false;
        try {
            auto count = profile::activate(rootPath(),active,committed);
            log::info("Using slot {} settings and resources for {} mods", active,count);
        } catch (std::exception const& error) {
            log::error("Cannot activate mod profile: {}",error.what());
            if (committed) {
                // After publishing paths a fallback would mix game and mod profiles.
                modDataPartial=true;
            } else {
#ifdef GEODE_IS_ARM_MAC
                if (gameFolderHook) (void)Mod::get()->disownHook(gameFolderHook);
#endif
                active=0;
                modDataFailed=unavailable=true;
            }
        }
    }
    log::info("Selected profile {}", slots::label(active));
}
#ifdef GEODE_IS_WINDOWS64
// Keep the original path encoding. Both entry points can be called by the
// game. Don't prefix m_fileName on Windows or the directory would repeat.
class $modify(ProfileFiles, cocos2d::CCFileUtilsWin32) {
    std::string getWritablePath() {
        return slots::writable(active, CCFileUtilsWin32::getWritablePath());
    }
    std::string getWritablePath2() {
        return slots::writable(active, CCFileUtilsWin32::getWritablePath2());
    }
};
#else
class $modify(ProfileManager, GManager) {
    void setup() {
#if defined(GEODE_IS_ANDROID) || defined(GEODE_IS_IOS)
        if (active) m_fileName = slots::mobileRoute(active,m_fileName,rootPath());
#else
        if (active) m_fileName = slots::route(active,m_fileName);
#endif
        GManager::setup();
    }
};
#endif
namespace {
bool previewReady=false;
int rgb(ccColor3B color) {
    return (int(color.r)<<16) | (int(color.g)<<8) | color.b;
}
ccColor3B unpackRGB(int color) {
    return ccc3((color>>16)&255,(color>>8)&255,color&255);
}
std::optional<preview::Info> refreshPreview() {
    if (!previewReady || pathMismatch) return {};
    auto game=GameManager::get();
    auto account=GJAccountManager::get();
    auto stats=GameStatsManager::get();
    if (!game || !account || !stats) return {};
    // getStatFromKey is not bound on iOS. Use its equivalent getStat there
    // and on the other targets, with keys from the current GD bindings.
    auto count=[stats](StatKey key) {
        return std::max(0,stats->getStat(std::to_string(static_cast<int>(key)).c_str()));
    };
    auto color=[game](int index) { return rgb(game->colorForIdx(index)); };
    auto cube=game->getPlayerFrame();
    auto glow=game->getPlayerGlowColor();
    preview::Info info{
        account->m_accountID>0 ? std::string(account->m_username) : std::string(),
        cube>0 && cube<=game->countForType(IconType::Cube) ? cube : 1,
        color(game->getPlayerColor()),color(game->getPlayerColor2()),
        game->getPlayerGlow() ? color(glow>=0 ? glow : game->getPlayerColor2()) : -1,
        count(StatKey::Stars),count(StatKey::Moons),count(StatKey::Diamonds),count(StatKey::Demons)
    };
    if (account->m_accountID>0 && (info.account.empty() || !preview::valid(info)))
        info.account="Signed in";
    if (!preview::save(rootPath(),active,info))
        log::warn("Could not save the preview for profile {}",active);
    return info;
}
}
$on_mod(DataSaved) {
    refreshPreview();
}

namespace {
CCLabelBMFont* caption(CCNode* parent, std::string const& text, CCPoint pos,
                       float scale, float width, bool left=false) {
    auto label=CCLabelBMFont::create(text.c_str(),"bigFont.fnt");
    label->setAnchorPoint({left ? 0.f : .5f,.5f});
    label->setPosition(pos);
    label->setScale(std::min(scale,width/std::max(1.f,label->getContentWidth())));
    parent->addChild(label);
    return label;
}
void metric(CCNode* row,float x,char const* frame,char const* fallback,int value) {
    auto cache=CCSpriteFrameCache::sharedSpriteFrameCache();
    if (auto image=cache->spriteFrameByName(frame)) {
        auto sprite=CCSprite::createWithSpriteFrame(image);
        sprite->setPosition({x,16});
        auto size=sprite->getContentSize();
        sprite->setScale(13.f/std::max(1.f,std::max(size.width,size.height)));
        row->addChild(sprite);
    } else {
        caption(row,fallback,{x,16},.33f,13);
    }
    caption(row,value<0 ? "-" : std::to_string(value),{x+9,16},.39f,39,true);
}
void addPreview(CCNode* row,std::optional<preview::Info> const& info,bool showIcon) {
    SimplePlayer* player=nullptr;
    if (showIcon && info && info->cube<=GameManager::get()->countForType(IconType::Cube))
        player=SimplePlayer::create(info->cube);
    if (player) {
        player->setColors(unpackRGB(info->primary),unpackRGB(info->secondary));
        if (info->glow>=0) player->setGlowOutline(unpackRGB(info->glow));
        else player->disableGlowOutline();
        player->setPosition({28,36});
        player->setScale(.97f);
        row->addChild(player);
    } else if (showIcon) {
        caption(row,"?",{28,36},.85f,33)->setColor(ccc3(210,190,165));
    }
    std::string account=info ? (info->account.empty() ? "Guest" : info->account) : "No preview yet";
    auto name=caption(row,account,{55,35},.43f,220,true);
    name->setColor(info && !info->account.empty() ? ccc3(125,219,255) : ccc3(212,195,172));
    metric(row,61,"GJ_starsIcon_001.png","S",info ? info->stars : -1);
    metric(row,119,"GJ_moonsIcon_001.png","M",info ? info->moons : -1);
    metric(row,177,"GJ_diamondsIcon_001.png","D",info ? info->diamonds : -1);
    metric(row,235,"GJ_demonIcon_001.png","X",info ? info->demons : -1);
}

CCMenuItemSpriteExtra* action(CCMenu* menu,CCObject* target,SEL_MenuHandler handler,
                              char const* text,CCPoint pos,int width,int id,bool secondary=false,float height=30.f) {
    auto sprite=ButtonSprite::create(text,width,true,"bigFont.fnt",
        secondary ? "GJ_button_02.png" : "GJ_button_01.png",height,.49f);
    auto item=CCMenuItemSpriteExtra::create(sprite,target,handler);
    item->setPosition(pos);
    item->setTag(id);
    menu->addChild(item);
    return item;
}

bool needsFallback(std::string const& name) {
    return std::any_of(name.begin(),name.end(),[](unsigned char c){return c>=128;});
}
void nameLabel(CCNode* parent,int id,std::string const& name,CCPoint position,float scale,float width,bool left) {
    if (!needsFallback(name)) {
        caption(parent,name,position,scale,width,left);
        return;
    }
    auto label=geode::Label::create("bigFont.fnt");
    auto api=korean_text::get();
    if (!api || !api->addFonts(label)) {
        caption(parent,slots::label(id),position,scale,width,left);
        return;
    }
    label->setRichTextEnabled(false);
    label->setText(name);
    label->setLimitLabelWidth(width,scale,.08f);
    label->setAnchorPoint({left ? 0.f : .5f,.5f});
    label->setPosition(position);
    parent->addChild(label);
}

// The stock alert text uses GD bitmap fonts and cannot show a CJK name.
class NameConfirmation final : public Popup {
    std::function<void(FLAlertLayer*,bool)> callback;
    void accept(CCObject*) {
        auto confirm=std::move(callback);
        if (confirm) confirm(this,true);
        onClose(nullptr);
    }
public:
    static void open(std::string const& name,int id,bool permanent,
                     std::function<void(FLAlertLayer*,bool)> callback) {
        auto p=new NameConfirmation;
        if (!p->init(346,200)) { delete p; return; }
        p->autorelease();
        p->callback=std::move(callback);
        p->setTitle(permanent ? "Delete Forever?" : "Delete Profile?");
        nameLabel(p->m_mainLayer,id,name,{173,145},.67f,300,false);
        caption(p->m_mainLayer,"#"+std::to_string(id),{173,122},.4f,220);
        caption(p->m_mainLayer,permanent ? "Erase local saves, levels and mod data?" :
            "Move local saves, levels and mod data",{173,98},.40f,310);
        caption(p->m_mainLayer,permanent ? "This cannot be undone." : "to Trash?",{173,78},.4f,300)
            ->setColor(permanent ? ccc3(255,120,100) : ccc3(255,225,150));
        action(p->m_buttonMenu,p,menu_selector(NameConfirmation::onClose),"Cancel",{107,37},100,0);
        auto red=ButtonSprite::create(permanent ? "Erase" : "Delete",100,true,"bigFont.fnt","GJ_button_06.png",30,.49f);
        auto button=CCMenuItemSpriteExtra::create(red,p,menu_selector(NameConfirmation::accept));
        button->setPosition({239,37});
        p->m_buttonMenu->addChild(button);
        p->show();
    }
};

class ProfileEditor final : public Popup {
    int profileID=-1;
    TextInput* field=nullptr;
    std::function<void()> saved;
    korean_text::APIv1 const* api=nullptr;
    void openIME(CCObject*) {
        if (!api) return;
        field->unfocus();
        bool opened=api->openEditor("Multi Profiles","Profile name (1-20 characters)",
            field->getString(),[editor=Ref<ProfileEditor>(this)](std::string value) {
            geode::queueInMainThread([editor,value=std::move(value)] {
                if (!editor->getParent()) return;
                auto clean=slots::cleanName(value);
                if (clean.empty() && !value.empty()) {
                    FLAlertLayer::create("Invalid name","Use 1-20 supported characters.","OK")->show();
                    return;
                }
                editor->field->setString(clean);
            });
        });
        if (!opened) FLAlertLayer::create("IME","Could not open the system editor. You can paste a name into the field.","OK")->show();
    }
    CCLabelBMFont* inputHelp=nullptr;
    geode::Label* composing=nullptr;
    void showComposition(float) {
        auto text=field->isFocused() ? api->preedit() : std::string{};
        inputHelp->setVisible(text.empty());
        composing->setText(text);
    }
    void submit(CCObject*) {
        if (composing && !api->preedit().empty()) {
            field->focus();
            FLAlertLayer::create("IME","Finish composing with Enter, then save the name.","OK")->show();
            return;
        }
        field->unfocus();
        if (!api && needsFallback(field->getString())) {
            FLAlertLayer::create("Korean Text API","Enable Korean Text API to use this name.","OK")->show();
            return;
        }
        auto result=slots::saveName(rootPath(),active,profileID,field->getString());
        if (result!=slots::SaveResult::ok) {
            char const* reason=result==slots::SaveResult::invalid ? "Use 1-20 characters. Korean, kana, supported Han characters, A-Z, digits, spaces and - _ . are allowed." :
                result==slots::SaveResult::duplicate ? "This name is already in use or reserved. Choose another name." :
                "Check profile folders, permissions and free space.";
            FLAlertLayer::create("Could not save",reason,"OK")->show();
            return;
        }
        geode::queueInMainThread(std::move(saved));
        onClose(nullptr);
    }
public:
    static void open(int id,std::function<void()> callback) {
        auto p=new ProfileEditor;
        if (!p->init(282,158)) { delete p; return; }
        p->autorelease();
        p->profileID=id;
        p->saved=std::move(callback);
        p->setTitle(id<0 ? "Add Profile" : "Rename Profile");
        auto input=p->field=TextInput::create(232.f,"Profile name");
        auto api=korean_text::get();
        if (api && api->prepareInput(input)) p->api=api;
        else {
            if (id>=0 && needsFallback(slots::displayName(rootPath(),id))) {
                FLAlertLayer::create("Korean Text API","Enable Korean Text API to edit this name. Your saved name is unchanged.","OK")->show();
                return;
            }
            input->setFilter(slots::allowed);
        }
        input->setMaxCharCount(slots::nameLimit);
        if (id>=0) input->setString(slots::displayName(rootPath(),id));
        input->setPosition({141,96});
        p->m_mainLayer->addChild(input);
        auto help=caption(p->m_mainLayer,p->api ? "1-20 characters" :
            "For Korean, enable Korean Text API",{141,62},.37f,241);
        float saveX=141;
        if (p->api && api->hasNativeEditor()) {
            action(p->m_buttonMenu,p,menu_selector(ProfileEditor::openIME),"IME",{87,32},78,0,true);
            saveX=193;
        }
        if (p->api && api->hasPreedit()) {
            auto label=geode::Label::create("bigFont.fnt");
            if (api->addFonts(label)) {
                p->composing=label;
                p->inputHelp=help;
                label->setRichTextEnabled(false);
                label->setColor(ccc3(127,230,255));
                label->setPosition({141,62});
                label->setLimitLabelWidth(225,.42f,.12f);
                p->m_mainLayer->addChild(label);
                p->schedule(schedule_selector(ProfileEditor::showComposition),.05f);
            }
        }
        action(p->m_buttonMenu,p,menu_selector(ProfileEditor::submit),id<0 ? "Create" : "Save",{saveX,32},95,0);
        p->show();
    }
};

class ProfilePicker final : public Popup {
    static constexpr float width=366.f, rowHeight=72.f, viewHeight=rowHeight*2.5f;
    ScrollLayer* scroll=nullptr;
    Scrollbar* bar=nullptr;
    struct Row { int id; CCLabelBMFont* state; };
    std::vector<Row> rows;
    CCMenuItemSpriteExtra* restartButton=nullptr;
    std::string tip;
    int pending=-1;
    bool restarting=false;
    bool managing=false;
    CCMenuItemSpriteExtra* manageButton=nullptr;
    bool inTrash=false;
    float listOffset=0;
    std::vector<slots::Profile> deleted;
    std::future<bool> erasing;
    CCMenuItemSpriteExtra *trashButton=nullptr,*addButton=nullptr,*backButton=nullptr;
    CCLabelBMFont* emptyTrash=nullptr;
    void showTip(CCObject*) {
        FLAlertLayer::create(inTrash ? "Trash" : managing ? "Manage Profiles" : "Multi Profiles",
            tip,"OK")->show();
    }
    void makeInfoButton() {
        // Give the small icon a larger hit area, clear of the close button.
        auto target=CCNode::create();
        target->setContentSize({32,32});
        target->setAnchorPoint({.5f,.5f});
        if (auto frame=CCSpriteFrameCache::sharedSpriteFrameCache()->spriteFrameByName("GJ_infoIcon_001.png")) {
            auto icon=CCSprite::createWithSpriteFrame(frame);
            auto size=icon->getContentSize();
            icon->setScale(22.f/std::max(1.f,std::max(size.width,size.height)));
            icon->setPosition({16,16});
            target->addChild(icon);
        } else {
            auto label=CCLabelBMFont::create("i","chatFont.fnt");
            label->setColor(ccc3(65,180,255));
            label->setPosition({16,16});
            target->addChild(label);
        }
        auto button=CCMenuItemSpriteExtra::create(target,this,menu_selector(ProfilePicker::showTip));
        button->setID("profile-info-button"_spr);
        button->setPosition({396,272});
        m_buttonMenu->addChild(button);
    }
    void makeTrashButton() {
        auto frame=CCSpriteFrameCache::sharedSpriteFrameCache()->spriteFrameByName("GJ_trashBtn_001.png");
        if (frame) {
            auto icon=CCSprite::createWithSpriteFrame(frame);
            auto size=icon->getContentSize();
            icon->setScale(30.f/std::max(1.f,std::max(size.width,size.height)));
            trashButton=CCMenuItemSpriteExtra::create(icon,this,menu_selector(ProfilePicker::openTrash));
            m_buttonMenu->addChild(trashButton);
        } else {
            trashButton=action(m_buttonMenu,this,menu_selector(ProfilePicker::openTrash),
                "Trash",{0,0},36,0,true,25);
        }
        trashButton->setPosition(trashButton->getScaledContentSize() / 2.f);
        trashButton->setID("trash-button"_spr);
    }
    void openTrash(CCObject*) {
        if (restarting || inTrash) return;
        listOffset=scroll->getScrollFromTop();
        inTrash=true;
        reload(false,-1,0.f);
    }
    void leaveTrash(int restored=-1) {
        if (!inTrash || erasing.valid()) return;
        inTrash=false;
        reload(false,restored,listOffset);
    }
    void backToProfiles(CCObject*) { leaveTrash(); }
    slots::Profile const* deletedItem(CCObject* sender) const {
        if (!inTrash || erasing.valid()) return nullptr;
        auto id=static_cast<CCNode*>(sender)->getTag();
        for (auto const& item:deleted) if (item.id==id) return &item;
        return nullptr;
    }
    void restoreProfile(CCObject* sender) {
        auto item=deletedItem(sender);
        if (!item) return;
        auto result=profileTrash::restore(rootPath(),active,*item);
        geode::queueInMainThread([picker=Ref<ProfilePicker>(this),result,id=item->id] {
            if (!picker->getParent() || !picker->inTrash) return;
            using Result=profileTrash::Restore;
            if (result==Result::ok || result==Result::renamed) {
                picker->leaveTrash(id);
                if (result==Result::renamed) {
                    FLAlertLayer::create("Profile restored","That name was taken. A number was added to the restored profile name.","OK")->show();
                }
            } else {
                picker->reload(false);
                FLAlertLayer::create("Cannot restore",result==Result::occupied ?
                    "A folder with this profile number exists. Nothing was overwritten." :
                    "Check the profile and folder permissions, then try again.","OK")->show();
            }
        });
    }
    void checkErase(float) {
        if (erasing.wait_for(std::chrono::seconds(0))!=std::future_status::ready) return;
        unschedule(schedule_selector(ProfilePicker::checkErase));
        bool ok=false;
        try { ok=erasing.get(); } catch (...) {}
        backButton->setEnabled(true);
        reload(false);
        if (!ok) FLAlertLayer::create("Delete incomplete",
            "Some files may remain. Check Trash and folder permissions before trying again.","OK")->show();
    }
    void confirmErase(CCObject* sender) {
        auto item=deletedItem(sender);
        if (!item) return;
        NameConfirmation::open(item->name,item->id,true,
            [picker=Ref<ProfilePicker>(this),entry=*item](FLAlertLayer*,bool confirmed) {
                if (!confirmed || !picker->getParent() || !picker->inTrash || picker->erasing.valid()) return;
                // Only filesystem work runs off the game thread.
                try {
                    picker->erasing=std::async(std::launch::async,profileTrash::erase,rootPath(),active,entry);
                } catch (...) {
                    FLAlertLayer::create("Cannot delete","Could not start deletion. Please try again.","OK")->show();
                    return;
                }
                picker->backButton->setEnabled(false);
                picker->setTitle("Deleting files...");
                picker->tip="Keep the game open until deletion finishes.";
                picker->schedule(schedule_selector(ProfilePicker::checkErase),.1f);
            });
    }
    void addTrashActions(CCMenu* menu,int id) {
        action(menu,this,menu_selector(ProfilePicker::restoreProfile),"Restore",{325,51},67,id,false,25.f);
        auto red=ButtonSprite::create("Erase",67,true,"bigFont.fnt","GJ_button_06.png",25,.48f);
        auto button=CCMenuItemSpriteExtra::create(red,this,menu_selector(ProfilePicker::confirmErase));
        button->setPosition({325,21});
        button->setTag(id);
        menu->addChild(button);
    }
    void restartFallback(float) {
        // Some mobile launchers cannot relaunch the game. Keep the
        // selection on disk and let the user close the popup or retry.
        restarting=false;
        setTitle("Multi Profiles");
        m_title->setLimitLabelWidth(204.f,.7f,.1f);
        showSelection();
        if (pending>=0) tip="If still here, close the game and reopen it manually.";
    }
    void restartGame(CCObject*) {
        if (restarting || pending<0) return;
        if (slots::restartTarget(rootPath(),active)!=pending) {
            showSelection();
            FLAlertLayer::create("Profile changed","Check the selection and try again.","OK")->show();
            return;
        }
        auto game=GameManager::get();
        if (!game || game->m_playLayer || game->m_levelEditorLayer) {
            FLAlertLayer::create("Restart","Return to the main menu before restarting.","OK")->show();
            return;
        }
        restarting=true;
        restartButton->setEnabled(false);
        setTitle("Restarting...");
        tip="Saving the current profile and restarting the game.";
        scheduleOnce(schedule_selector(ProfilePicker::restartFallback),4.f);
        // Geode saves the still-active profile before relaunch. The next
        // process reads the new ID before its first game save is loaded.
        geode::utils::game::restart(true);
    }
    void onClose(CCObject* sender) override {
        if (inTrash) { leaveTrash(); return; }
        if (!restarting) Popup::onClose(sender);
    }
    void showSelection() { showSelection(slots::restartTarget(rootPath(),active)); }
    void showSelection(int next) {
        if (inTrash) {
            restartButton->setVisible(false);
            restartButton->setEnabled(false);
            tip="Use <cg>Restore</c> to return a profile to the list. <cr>Erase</c> permanently deletes the local files after confirmation.";
            for (auto [id,state]:rows) {
                auto text="#"+std::to_string(id);
                state->setString(text.c_str());
                state->setColor(ccc3(230,205,180));
            }
            return;
        }
        pending=next;
        restartButton->setVisible(pending>=0);
        restartButton->setEnabled(pending>=0 && !restarting);
        if (pathMismatch) tip="Save paths differ. Restart in Main.";
        else if (managing) tip="Use the arrows to reorder profiles. The red Delete button moves a profile to Trash. Main, Playing and Next launch are protected.";
        else if (pending>0 && !slots::directory(rootPath()/slots::prefix(pending)/"geode"))
            tip="Choose <cy>Restart</c> to switch. The first launch copies Main's mod settings and resources once.";
        else if (pending>=0) tip="Restart to switch, or select Playing to cancel.";
        else if (unavailable) tip="Profile unavailable. Main is active.";
        else tip="Choose <cg>Select</c> and then <cy>Restart</c> to switch profiles. Use the trash can to restore deleted profiles.";
        for (auto [id,state]:rows) {
            auto text=id==0 ? std::string("Main") : "#"+std::to_string(id);
            if (id==active) text+=pathMismatch ? "   Check!" : "   Playing";
            if (id==pending) text+="   Next launch";
            state->setString(text.c_str());
            state->setColor(id==active ? ccc3(140,255,125) :
                id==pending ? ccc3(255,215,80) : ccc3(230,205,180));
            state->setScale(std::min(.35f,100.f/std::max(1.f,state->getContentWidth())));
        }
    }
    void toggleManage(CCObject*) {
        if (restarting) return;
        managing=!managing;
        auto sprite=static_cast<ButtonSprite*>(manageButton->getNormalImage());
        sprite->setString(managing ? "Done" : "Manage Profiles");
        manageButton->updateSprite();
        reload(false);
    }
    void moveRow(CCObject* sender,int direction) {
        if (!managing || restarting) return;
        int id=static_cast<CCNode*>(sender)->getTag();
        std::vector<slots::Profile> committed;
        if (!slots::reorder(rootPath(),active,id,direction,&committed)) {
            FLAlertLayer::create("Cannot move","Check folder permissions and try again.","OK")->show();
            return;
        }
        // Retain the current menu until its touch callback finishes.
        geode::queueInMainThread([picker=Ref<ProfilePicker>(this),id,profiles=std::move(committed)]() mutable {
            if (picker->getParent() && picker->managing && !picker->inTrash)
                picker->reload(false,id,-1.f,std::move(profiles));
        });
    }
    void moveUp(CCObject* sender) { moveRow(sender,-1); }
    void moveDown(CCObject* sender) { moveRow(sender,1); }
    void confirmDelete(CCObject* sender) {
        int id=static_cast<CCNode*>(sender)->getTag();
        if (restarting || !managing || !slots::canDelete(id,active,slots::read(rootPath()))) return;
        auto name=slots::displayName(rootPath(),id);
        NameConfirmation::open(name,id,false,
            [picker=Ref<ProfilePicker>(this),id,name](FLAlertLayer*,bool confirmed) {
                if (!confirmed || !picker->getParent() || picker->restarting || !picker->managing) return;
                bool removed=slots::moveToTrash(rootPath(),active,id,name);
                geode::queueInMainThread([picker,removed] {
                    if (!picker->getParent()) return;
                    picker->reload(false);
                    if (!removed) FLAlertLayer::create("Cannot delete",
                        "Check the profile, selection and Trash folder. No data was removed.","OK")->show();
                });
            });
    }
    void addArrow(CCMenu* menu,int id,bool up,bool enabled) {
        auto image=CCSpriteFrameCache::sharedSpriteFrameCache()->spriteFrameByName(
            up ? "edit_upBtn_001.png" : "edit_downBtn_001.png");
        auto handler=up ? menu_selector(ProfilePicker::moveUp) : menu_selector(ProfilePicker::moveDown);
        CCPoint point={28.f,up ? 51.f : 21.f};
        CCMenuItemSpriteExtra* item;
        if (image) {
            auto icon=CCSprite::createWithSpriteFrame(image);
            auto size=icon->getContentSize();
            icon->setScale(26.f/std::max(1.f,std::max(size.width,size.height)));
            if (!enabled) icon->setOpacity(72);
            item=CCMenuItemSpriteExtra::create(icon,this,handler);
            item->setTag(id);
            item->setPosition(point);
            menu->addChild(item);
        } else {
            item=action(menu,this,handler,up ? "Up" : "Down",point,38,id,false,23.f);
            item->setVisible(enabled);
        }
        item->setEnabled(enabled);
    }
    void addManagement(CCMenu* menu,int id,size_t index,size_t total,int next) {
        addArrow(menu,id,true,index>0);
        addArrow(menu,id,false,index+1<total);
        if (!slots::canDelete(id,active,next)) {
            caption(menu->getParent(),"Locked",{325,36},.36f,60)->setColor(ccc3(213,193,170));
            return;
        }
        auto red=ButtonSprite::create("Delete",62,true,"bigFont.fnt","GJ_button_06.png",26,.49f);
        auto remove=CCMenuItemSpriteExtra::create(red,this,menu_selector(ProfilePicker::confirmDelete));
        remove->setID("delete-profile-button"_spr);
        remove->setPosition({325,36});
        remove->setTag(id);
        menu->addChild(remove);
    }
    void reload(bool added,int focus=-1,float start=-1.f,std::vector<slots::Profile> profiles={}) {
        auto offset=start<0 ? scroll->getScrollFromTop() : start;
        std::error_code ec;
        // Use one selection snapshot for display. Actions revalidate on disk.
        int next=inTrash ? -1 : slots::restartTarget(rootPath(),active);
        if (inTrash) profiles=profileTrash::list(rootPath(),ec);
        else if (profiles.empty()) profiles=slots::list(rootPath(),active,ec,next);
        if (inTrash) deleted=profiles;
        else deleted.clear();
        setTitle(inTrash ? "Trash" : "Multi Profiles");
        m_title->setLimitLabelWidth(204.f,.7f,.1f);
        trashButton->setVisible(!inTrash);
        addButton->setVisible(!inTrash);
        manageButton->setVisible(!inTrash);
        backButton->setVisible(inTrash);
        emptyTrash->setVisible(inTrash && profiles.empty() && !ec);
        auto live=inTrash ? std::optional<preview::Info>{} : refreshPreview();
        auto content=scroll->m_contentLayer;
        rows.clear();
        content->removeAllChildrenWithCleanup(true);
        auto height=std::max(viewHeight,rowHeight*profiles.size());
        content->setContentSize({width,height});
        for (auto const& profile:profiles) {
            int id=profile.id;
            if (id==focus) {
                float top=rowHeight*rows.size();
                offset=std::clamp(offset,top+rowHeight-viewHeight,top);
            }
            auto row=CCNode::create();
            row->setContentSize({width,rowHeight});
            row->setAnchorPoint({0,0});
            row->setPosition({0,height-rowHeight*(rows.size()+1)});
            content->addChild(row);
            auto panel=NineSlice::create("square02_001.png");
            panel->setContentSize({width,rowHeight-4});
            panel->setPosition({width/2,rowHeight/2});
            panel->setColor(ccc3(0,0,0));
            panel->setOpacity(id==active ? 124 : 78);
            row->addChild(panel);
            nameLabel(row,id,profile.name,{55,53},.54f,125,true);
            if (inTrash) {
                addPreview(row,preview::loadFile(profileTrash::folder(rootPath(),id)/"preview-v1.txt"),true);
            } else {
                addPreview(row,id==active ? live : preview::load(rootPath(),id),!managing);
            }
            auto state=caption(row," ",{282,53},.35f,100);
            state->setAnchorPoint({1.f,.5f});
            rows.push_back({id,state});
            auto menu=CCMenu::create();
            menu->setContentSize({width,rowHeight});
            menu->ignoreAnchorPointForPosition(false);
            menu->setAnchorPoint({0,0});
            menu->setPosition({0,0});
            row->addChild(menu);
            if (inTrash) {
                addTrashActions(menu,id);
                continue;
            }
            if (managing) {
                addManagement(menu,id,rows.size()-1,profiles.size(),next);
                continue;
            }
            action(menu,this,menu_selector(ProfilePicker::edit),"Rename",{325,51},62,id,true,25.f);
            action(menu,this,menu_selector(ProfilePicker::choose),"Select",{325,21},62,id,false,25.f);
        }
        showSelection(next);
        bar->setVisible(height>viewHeight);
        scroll->scrollToFromTop(added ? height-viewHeight : offset);
        if (ec) geode::queueInMainThread([] {
            FLAlertLayer::create("Profile folders","Could not read all profiles. Check folder permissions.","OK")->show();
        });
    }
    void edit(CCObject* sender) {
        if (restarting) return;
        int id=static_cast<CCNode*>(sender)->getTag();
        ProfileEditor::open(id,[picker=Ref<ProfilePicker>(this),id] {
            if (picker->getParent()) picker->reload(id<0);
        });
    }
    void choose(CCObject* sender) {
        if (restarting) return;
        int n=static_cast<CCNode*>(sender)->getTag();
        if (!slots::select(rootPath(),n)) {
            FLAlertLayer::create("Could not switch","Check folder permissions and free space.","OK")->show();
            return;
        }
        showSelection();
    }
public:
    static void openPicker() {
        auto p=new ProfilePicker;
        if (!p->init(414,290)) { delete p; return; }
        p->autorelease();
        p->restartButton=action(p->m_buttonMenu,p,menu_selector(ProfilePicker::restartGame),
            "Restart",{207,16},76,0,true,24.f);
        p->restartButton->setID("restart-button"_spr);
        p->makeInfoButton();
        p->scroll=ScrollLayer::create(CCSize{width,viewHeight});
        p->scroll->setPosition({201,160});
        p->scroll->setStealingTouches(true);
        p->m_mainLayer->addChild(p->scroll);
        p->bar=Scrollbar::create(p->scroll);
        p->bar->setPosition({393,160});
        p->m_mainLayer->addChild(p->bar);
        p->makeTrashButton();
        p->emptyTrash=caption(p->m_mainLayer,"Trash is empty",{207,160},.55f,285);
        p->backButton=action(p->m_buttonMenu,p,menu_selector(ProfilePicker::backToProfiles),
            "Back to Profiles",{207,47},155,0);
        p->addButton=action(p->m_buttonMenu,p,menu_selector(ProfilePicker::edit),"Add Profile",{116,47},130,-1);
        p->manageButton=action(p->m_buttonMenu,p,menu_selector(ProfilePicker::toggleManage),
            "Manage Profiles",{289,47},148,0,true);
        p->manageButton->setID("manage-profiles-button"_spr);
        p->reload(false,-1,0.f);
        p->show();
    }
};
}

class $modify(ProfilePathCheck, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        static bool warned=false;
        if ((modDataFailed || modDataPartial) && !warned) {
            warned=true;
            geode::queueInMainThread([] {
                FLAlertLayer::create("Multi Profile", modDataPartial ? "Not all mod settings loaded. Check Geode logs and restart." : "Could not load the mod profile. Main is active. Check free space and Geode logs before trying again.", "OK")->show();
            });
        }
#if defined(GEODE_IS_ANDROID) || defined(GEODE_IS_IOS)
        // Read back both live managers. Never claim the slot is in use when
        // another mod or an early initialization bypassed the file routing.
        if (active && !pathMismatch) {
            auto game = GameManager::get();
            auto levels = LocalLevelManager::get();
            pathMismatch = !game || !levels ||
                !slots::matchesSlot(active,game->m_fileName,"CCGameManager.dat") ||
                !slots::matchesSlot(active,levels->m_fileName,"CCLocalLevels.dat");
            if (pathMismatch) {
                log::error("Profile save paths could not be verified");
                geode::queueInMainThread([] {
                    FLAlertLayer::create("Check save paths",
                        "Could not confirm both save paths. Avoid login and cloud sync. Choose Main and restart.", "OK")->show();
                });
            }
        }
#endif
        previewReady=true;
        refreshPreview();
        return true;
    }
};

namespace {
// Keep the top row aligned with the original 220-unit account panel.
// A fourth row still leaves space above the lower edge and below the text.
void arrangeAccountRows(std::array<CCMenuItemSpriteExtra*,4> rows) {
    auto origin = rows[0]->getPosition();
    float height = 1.f;
    for (auto row : rows) height = std::max(height, row->getContentSize().height);
    float scale = std::min(1.f, 31.f / height);
    for (int i = 0; i < 4; ++i) {
        rows[i]->setPosition({origin.x, origin.y - 37.f*i});
        rows[i]->setScale(scale);
        rows[i]->m_baseScale = scale;
    }
}
}

// A fresh slot has no account. GD normally hides More and puts Register
// in its place. Keep the original More callback reachable without a login.
class $modify(ProfileAccount, AccountLayer) {
    struct Fields {
        CCPoint originalPosition;
        float originalScale = 1.f;
        bool adjusted = false;
    };
    void updateGuestAccess() {
        if (!m_moreButton || !m_registerButton || !m_loginButton || !m_helpButton) return;
        if (m_registerButton->isVisible()) {
            if (!m_fields->adjusted) {
                m_fields->originalPosition = m_moreButton->getPosition();
                m_fields->originalScale = m_moreButton->getScale();
                m_fields->adjusted = true;
            }
            arrangeAccountRows({m_loginButton, m_helpButton, m_registerButton, m_moreButton});
            m_moreButton->setVisible(true);
        } else if (m_fields->adjusted) {
            m_moreButton->setPosition(m_fields->originalPosition);
            m_moreButton->setScale(m_fields->originalScale);
            m_moreButton->m_baseScale = m_fields->originalScale;
            m_fields->adjusted = false;
        }
    }
    void customSetup() {
        AccountLayer::customSetup();
        updateGuestAccess();
    }
    void accountStatusChanged() {
        AccountLayer::accountStatusChanged();
        updateGuestAccess();
        refreshPreview();
    }
};

class $modify(ProfileAccountHelp, AccountHelpLayer) {
    void customSetup() {
        AccountHelpLayer::customSetup();
        auto menu = m_buttonMenu;
        if (!menu || menu->getChildByID("multi-profiles-button"_spr)) return;
        auto refresh = m_refreshLoginButton;
        auto unlink = m_unlinkAccountButton;
        // GD does not expose a member for Manage Account. Find the middle
        // button by geometry so translated captions work too.
        CCMenuItemSpriteExtra* manage = nullptr;
        if (refresh && unlink && refresh->getParent()==menu && unlink->getParent()==menu) {
            auto middle = (refresh->getPosition()+unlink->getPosition()) * .5f;
            for (auto node : CCArrayExt<CCNode*>(menu->getChildren())) {
                if (node == refresh || node == unlink) continue;
                if (node->getPosition().getDistance(middle) > 4.f) continue;
                manage = typeinfo_cast<CCMenuItemSpriteExtra*>(node);
                if (manage) break;
            }
        }
        auto sprite = ButtonSprite::create("Multi Profiles",160,0,1.f,true);
        auto item = CCMenuItemSpriteExtra::create(sprite,this,menu_selector(ProfileAccountHelp::pick));
        item->setID("multi-profiles-button"_spr);
        menu->addChild(item);
        if (manage) {
            arrangeAccountRows({refresh,manage,item,unlink});
        } else if (menu->getLayout()) {
            menu->updateLayout();
        } else {
            // Nonstandard layouts can leave the stock buttons in other menus.
            auto size = CCDirector::sharedDirector()->getWinSize();
            auto center = menu->convertToNodeSpace(m_mainLayer->convertToWorldSpace(size/2));
            item->setPosition({center.x,center.y-91.f});
            item->setScale(.65f);
            item->m_baseScale = .65f;
        }
    }
    void pick(CCObject*) { ProfilePicker::openPicker(); }
};
