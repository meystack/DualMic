// DualMic. Desktop control panel. GPL-3.0-or-later.
#pragma once
#include "MicShell.h"
namespace dual {
using namespace juce;
inline Font face(float size,bool heavy=false) {
    #if JUCE_MAC
    return Font("PingFang SC",size,heavy?Font::bold:Font::plain);
#else
    return Font("Microsoft YaHei UI",size,heavy?Font::bold:Font::plain);
#endif
}
struct Look : public LookAndFeel_V4 {
    Look() {
        setDefaultSansSerifTypefaceName(face(15).getTypefaceName());
        setColour(PopupMenu::backgroundColourId,Colours::white);
        setColour(PopupMenu::textColourId,Colour(0xff162944));
        setColour(PopupMenu::highlightedBackgroundColourId,Colour(0xffe1f7f3));
        setColour(PopupMenu::highlightedTextColourId,Colour(0xff116d61));
    }
    Font getPopupMenuFont() override {return face(15);}
    Font getComboBoxFont(ComboBox&) override {return face(15.5f);}
    void positionComboBoxText(ComboBox& c, Label& l, Drawable*) override {
        l.setBounds(9,0,c.getWidth()-37,c.getHeight());
        l.setFont(getComboBoxFont(c));
    }
    void drawComboBoxTextWhenNothingSelected(Graphics& g, ComboBox& box, Label& label) override {
        g.setColour(Colour(0xff52667a));g.setFont(face(15));
        g.drawText(box.getTextWhenNothingSelected(),label.getBounds().reduced(4,0),Justification::centredLeft);
    }
    void drawComboBox(Graphics& g,int w,int h,bool, int,int,int,int,ComboBox& c) override {
        g.setColour(Colour(0xfff7f9fc));g.fillRoundedRectangle(0,0,(float)w,(float)h,8.f);
        g.setColour(Colour(c.hasKeyboardFocus(true)?0xff088a73:0xffdce3ec));
        g.drawRoundedRectangle(.5f,.5f,w-1.f,h-1.f,8.f,1.f);
        g.setColour(Colour(0xff445676)); Path p;
        p.startNewSubPath(w-25.f,h*.5f-2);p.lineTo(w-20.f,h*.5f+3);p.lineTo(w-15.f,h*.5f-2);
        g.strokePath(p,PathStrokeType(1.6f));
    }
    void drawButtonBackground(Graphics& g,Button& b,const Colour& colour,bool over,bool down) override {
        auto bg=colour;
        bool toggle=b.getComponentID()=="switch";
        auto r=b.getLocalBounds().toFloat().reduced(1);
        if(toggle) {
            g.setColour(b.getToggleState()?Colour(0xff087e6f):Colour(0xffa2aec1));
            g.fillRoundedRectangle(1,6,34,20,10);
            g.setColour(Colours::white);g.fillEllipse(b.getToggleState()?17.f:4.f,9.f,14,14);
        } else {
            g.setColour(down?bg.darker(.16f):over?bg.darker(.07f):bg);g.fillRoundedRectangle(r,9);
        }
        if(b.hasKeyboardFocus(true)) {
            g.setColour(Colour(0xff3a91ea));g.drawRoundedRectangle(r,9,1.8f);
        }
    }
    void drawButtonText(Graphics& g, TextButton& b,bool,bool) override {
        const bool toggle=b.getComponentID()=="switch";
        g.setColour(b.findColour(TextButton::textColourOffId).withMultipliedAlpha(b.isEnabled()?1.f:.45f));
        g.setFont(face(toggle?15.f:15.7f,!toggle));
        auto r=b.getLocalBounds();
        if(toggle) r.removeFromLeft(44);
        g.drawText(b.getButtonText(),r,toggle?Justification::centredLeft:Justification::centred);
    }
};


class Panel final : public Component {
    Look look;
    std::vector<std::pair<TextButton*,const char*>> labels;
    TextButton language,tx,rx,pause,retry,devices,options,done,folder,forget,trust,back;
    ComboBox audio,nearby;
    float level=-90;
    std::vector<Peer> choices;
    String fingerprint;
    void text(Graphics& g,String s,int x,int y,int w,int h,float size,uint32 colour=0xff1b3249,bool bold=false,
              Justification align=Justification::centredLeft) {
        g.setColour(Colour(colour));g.setFont(face(size,bold));g.drawText(s,x,y,w,h,align);
    }
    void button(TextButton& b,const char* label,int actionId,int x,int y,int w,int h,bool main=false) {
        labels.emplace_back(&b,label);b.setButtonText(cn(label));b.setBounds(x,y,w,h);
        b.setColour(TextButton::buttonColourId,Colour(main?0xff087d6e:0xffeaf0f5));
        b.setColour(TextButton::textColourOffId,Colour(main?0xffffffff:0xff203952));
        b.onClick=[this,actionId]{if(action)action(actionId);};
        b.setMouseCursor(MouseCursor::PointingHandCursor);addChildComponent(b);
    }
    void field(TextEditor& e,int x,int y,int w,int n,const char* allowed) {
        e.setColour(TextEditor::backgroundColourId,Colours::white);
        e.setColour(TextEditor::textColourId,Colour(0xff18354b));
        e.setColour(TextEditor::outlineColourId,Colour(0xffd1dce5));
        e.setColour(TextEditor::focusedOutlineColourId,Colour(0xff0f947d));
        e.setFont(face(16)); e.setIndents(9,10);e.setInputRestrictions(n,allowed);
        e.setBounds(x,y,w,40);addChildComponent(e);
    }
public:
    enum Page {home,settings,peers};
    Page page=home;
    std::function<void(int)> action;
    std::function<void(String)> choose;
    std::function<void()> context;
    TextEditor ip,port,local;
    TextButton login,discover,reconnect;
   #if JUCE_WINDOWS
    TextButton closeToTray;
   #endif
    bool receiving=false;
    State state=State::invalid;
    String peerName,where,hz,rate,rtt,tip,localIp,message;
    Panel() {
        setLookAndFeel(&look);setOpaque(true);
        button(tx,"发送",Transmit,27,79,194,38);
        button(rx,"接收",Receive,223,79,194,38);
        button(language,"EN",SwitchLanguage,284,20,61,36);
        button(options,"设置",Settings,351,20,69,36);
        button(devices,"切换设备  ›",Peers,300,231,105,32);
        devices.setColour(TextButton::buttonColourId,Colour(0xff112940));
        devices.setColour(TextButton::textColourOffId,Colour(0xff86e6ce));
        button(pause,"暂停共享",Pause,23,422,242,48,true);
        button(retry,"重新连接",Reconnect,274,422,147,48);
        button(back,"返回",Back,351,20,69,36);
        button(done,"保存设置",Apply,23,416,397,46,true);
       #if JUCE_WINDOWS
        constexpr int firstRow=170, gap=42;
        button(closeToTray,"关闭窗口时收至托盘",CloseMode,25,firstRow+3*gap,385,32);
        closeToTray.setComponentID("switch");closeToTray.setClickingTogglesState(true);
       #else
        constexpr int firstRow=180, gap=52;
       #endif
        button(login,"登录时自动启动",AutoStart,25,firstRow,385,32);
        button(discover,"局域网自动发现",Scan,25,firstRow+gap,385,32);
        button(reconnect,"断开后自动重连",Scan,25,firstRow+2*gap,385,32);
        for(auto* b:{&login,&discover,&reconnect}){b->setComponentID("switch");b->setClickingTogglesState(b!=&login);}
        button(folder,"配置文件夹",Folder,24,348,187,39);
        button(forget,"忘记当前设备",Forget,222,348,198,39);
        button(trust,"信任并连接",Pair,23,359,398,47,true);
        field(local,311,119,109,5,"0123456789");
        field(ip,24,240,271,15,"0123456789.");
        field(port,307,240,113,5,"0123456789");
        for(auto* c:{&audio,&nearby}) {
            c->setColour(ComboBox::textColourId,Colour(0xff203753));
            c->setTextWhenNoChoicesAvailable(cn("暂无可选设备"));addChildComponent(c);
        }
        audio.setBounds(24,320,396,43);audio.setTextWhenNothingSelected(cn("请选择音频设备"));
        audio.onChange=[this]{if(choose && audio.getSelectedId()>0)choose(audio.getText());};
        nearby.setBounds(24,127,396,44);
        nearby.onChange=[this]{
            int i=nearby.getSelectedItemIndex();if(i>=0 && i<(int)choices.size()){
                ip.setText(choices[i].ip,false);port.setText(String(choices[i].port),false);
            }
        };
        port.onReturnKey=ip.onReturnKey=[this]{if(action)action(Pair);};
        setSize(444,516);retranslate();show(home);
    }
    ~Panel()override{setLookAndFeel(nullptr);}
    void retranslate(){
        for(auto& entry:labels)entry.first->setButtonText(cn(entry.second));
        language.setButtonText(english?String::fromUTF8("中文"):"EN");
        for(auto* c:{&audio,&nearby})c->setTextWhenNoChoicesAvailable(cn("暂无可选设备"));
        audio.setTextWhenNothingSelected(cn("请选择音频设备"));
        message.clear();fingerprint.clear();refresh();
    }
    void show(Page p){
        page=p;message.clear();
        for(auto* child:getChildren())child->setVisible(false);
        auto display=[](std::initializer_list<Component*> list){for(auto* c:list)c->setVisible(true);};
        language.setVisible(true);
        if(p==home)display({&options,&tx,&rx,&pause,&retry,&devices,&audio});
        if(p==settings)display({&back,&local,&login,&discover,&reconnect,&folder,&forget,&done});
       #if JUCE_WINDOWS
        closeToTray.setVisible(p==settings);
       #endif
        if(p==peers)display({&back,&nearby,&ip,&port,&trust});
        repaint();
    }
    void syncStartup(){login.setToggleState(Startup::enabled(),dontSendNotification);}
    void refresh(){
        tx.setColour(TextButton::buttonColourId,Colour(receiving?0xffeaf0f5:0xffffffff));
        rx.setColour(TextButton::buttonColourId,Colour(receiving?0xffffffff:0xffeaf0f5));
        devices.setButtonText(cn(receiving?"可信设备  ›":"切换设备  ›"));
        pause.setButtonText(cn(state==State::paused?(receiving?"恢复接收":"恢复共享"):(receiving?"暂停接收":"暂停共享")));
        trust.setButtonText(cn(receiving?"信任并监听":"信任并连接"));
        retry.setButtonText(cn(receiving?"重新监听":"重新连接"));retry.setEnabled(state!=State::paused);
        repaint();
    }
    void setInput(const StringArray& names,const String& actual) {
        if(audio.isPopupActive())return;
        bool same=names.size()==audio.getNumItems();
        if(same)for(int i=0;i<names.size();++i)if(names[i]!=audio.getItemText(i)){same=false;break;}
        if(!same){audio.clear(dontSendNotification);audio.addItemList(names,1);}
        audio.setSelectedId(names.indexOf(actual)+1,dontSendNotification);
    }
    void setNearby(const std::vector<Peer>& found,bool enabled) {
        if(nearby.isPopupActive())return;
        String key=String(int(enabled));for(auto& p:found)key+=p.display()+p.name;
        if(key==fingerprint)return;
        fingerprint=key;choices=found;
        nearby.clear(dontSendNotification);
        for(auto& p:found)nearby.addItem(p.name+"     "+p.display(),nearby.getNumItems()+1);
        nearby.setTextWhenNothingSelected(cn(!found.empty()?"选择一台设备":enabled?"正在查找，可直接填写 IP":"自动发现已关闭"));
    }
    Peer selected(){
        auto address=ip.getText().trim();int n=port.getText().getIntValue();
        for(auto& p:choices)if(p.ip==address && n==p.port)return p;
        return {{},address,{},{},n};
    }
    void meter(float db){level=(state==State::paused || (receiving&&state!=State::live))?-90.f:std::max(db,level-2.f);if(page==home)repaint(22,370,400,46);}
    void paint(Graphics& g)override{
        g.fillAll(Colour(0xfffcfdff));
        g.setColour(Colour(0xff113049));g.fillRoundedRectangle(24,20,36,36,10);
        g.setColour(Colour(0xff54ebc4));
        for(int i=0;i<5;++i){float h=23.f-8.f*std::abs(i-2);g.fillRoundedRectangle(30.5f+5*i,38-h*.5f,3,h,1.5f);}
        text(g,"DualMic",70,19,111,36,24,0xff143049,true);
        text(g,cn(page==home?"双机麦克风":page==settings?"设置":"连接设备"),180,22,102,33,14,0xff5f7589);
        const uint32 muted=0xff647587;
        if(page==settings){
            text(g,cn("本机地址"),24,73,117,30,16);
            text(g,localIp,139,73,279,30,15,muted,false,Justification::centredRight);
            text(g,cn("监听端口  ·  UDP"),24,123,236,30,16);
           #if JUCE_WINDOWS
            auto help=cn(closeToTray.getToggleState()?"关闭后只留托盘图标，双击可打开窗口":"关闭窗口后最小化到任务栏，音频继续运行");
           #else
            auto help=cn("关闭窗口后继续在后台运行");
           #endif
            text(g,message.isEmpty()?help:message,14,473,416,25,14,muted,false,Justification::centred);return;
        }
        if(page==peers){
            text(g,cn(receiving?"附近的发送端":"附近的接收端"),24,85,386,32,18,0xff18374d,true);
            text(g,cn("手动填写 IP"),24,197,265,30,16);
            text(g,cn("对端端口"),307,197,113,30,16);
            text(g,cn("信任后会记住该设备的网卡地址，直至你更换或忘记它。"),24,291,400,29,14,muted);
            text(g,cn("音频未加密，请只在可信局域网内使用。"),24,316,400,26,14,muted);
            text(g,message,22,417,400,40,14,0xffb15026);return;
        }
        g.setColour(Colour(0xffeaf0f5));g.fillRoundedRectangle(24,75,396,46,12);
        g.setGradientFill(ColourGradient(Colour(0xff173852),38,156,Colour(0xff0d223a),390,277,false));
        g.fillRoundedRectangle(24,138,396,136,16);
        g.setColour(Colour(0x16ffffff));g.fillRoundedRectangle(42,158,45,45,10);
        g.setColour(Colour(0xffcde6f7));g.drawRoundedRectangle(53,170,23,16,2,1.8f);
        g.fillRect(63,186,3,5);g.fillRect(58,190,13,2);

        text(g,where,99,184,219,22,14,0xffc5d7e7);
        auto active=colourFor(state);
        if(state==State::invalid || state==State::listening || state==State::stopped) active=Colour(0xffb1c9dd);
        auto caption=statusName(state);int width=std::max(75,face(15,true).getStringWidth(caption)+34);
        text(g,peerName,99,154,293-width,29,20,0xffffffff,true);
        g.setColour(active.withAlpha(.12f));g.fillRoundedRectangle(402.f-width,164,(float)width,31,15);
        g.setColour(active);g.fillEllipse(413.f-width,176,7,7);
        text(g,caption,427-width,164,width-26,31,15,active.getARGB(),true);
        g.setColour(Colour(0x29c2d5ee));g.fillRect(42,219,360,1);
        text(g,cn("速率  ")+rate,43,230,136,32,15,0xffdeedfb,true);
        text(g,cn("往返  ")+rtt,177,230,122,32,15,0xffdeedfb,true);
        text(g,cn(receiving?"音频输出":"麦克风输入"),24,284,155,33,16,0xff19344d,true);
        text(g,hz,185,284,235,33,14,muted,false,Justification::centredRight);
        const bool silent=state==State::paused||level< -78;
        for(int i=0;i<50;++i) {
            g.setColour(Colour(!silent && i<(level+78)*50/78?(i>43?0xffefb246:0xff18b594):0xffe1e9ef));
            g.fillRoundedRectangle(24+i*8.f,375,5,10,2);
        }
        text(g,cn(receiving?"接收电平":"输入电平"),24,389,153,23,14,muted);
        text(g,silent?cn("—"):String((int)level)+" dB",220,389,200,23,14,muted,false,Justification::centredRight);
        text(g,tip,9,475,426,27,14,muted,false,Justification::centred);
    }
};
class MicWindow final:public DocumentWindow {
public:
    Panel panel;
    std::function<void()> hide;
    MicWindow():DocumentWindow(cn("DualMic · 双机麦克风"),Colour(0xfffcfdff),minimiseButton|closeButton,true){
        setUsingNativeTitleBar(true);setResizable(false,false);
        setContentNonOwned(&panel,true);centreWithSize(getWidth(),getHeight());
    }
    void closeButtonPressed()override{if(hide)hide();}
    ~MicWindow()override{clearContentComponent();}
    void showPanel(){
        panel.syncStartup();
       #if JUCE_MAC
        prepareMacPanel(getPeer());
       #endif
        setMinimised(false);setVisible(true);toFront(true);
    }
};
}

