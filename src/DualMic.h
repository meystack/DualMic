// SPDX-License-Identifier: GPL-3.0-or-later
// UI and policy are shared. The OS adapters own tray/login and on-link neighbour lookup.
#pragma once
#include "Discovery.h"
#include "MicPanel.h"
#include "BinaryData.h"
#if JUCE_MAC
#include "../drivers/macos/Route.h"
#endif

namespace dual {
using namespace juce;
#if JUCE_MAC
constexpr bool mac=true;
#else
constexpr bool mac=false;
#endif
class DualMicApp final : public JUCEApplication, private Timer {
    Neighbour neighbour;
    Discovery discovery;
    std::unique_ptr<PropertiesFile> prefs,audio;
    std::unique_ptr<StandalonePluginHolder> holder;
    std::unique_ptr<MicWindow> window;
    std::unique_ptr<MicTray> tray;
    SonobusAudioProcessor* engine=nullptr;
    Peer target,probe;
    String node,addresses;
    bool rx=false,paused=false,discover=true,repeat=true,pairing=false,migrating=false;
    int local=12000,attempts=0;
    uint32 attempt=0,measure=0,logged=0,lastDevices=0,lastTick=0,pairAt=0;
    int64_t bytes=0;
    float speed=0,rtt=0;
    File status;
    Panel& ui(){return window->panel;}
    AudioDeviceManager& devices(){return holder->deviceManager;}
    String key()const{return rx?"Receiver.":"Sender.";}
    void alert(String message){
        AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon,"DualMic",message,cn("好"));
    }
    void writePrefs(){
        prefs->setValue("Language",String(english?"en":"zh"));
        prefs->setValue("Receiver",rx);prefs->setValue("LocalPort",local);
        prefs->setValue("Discovery",discover);prefs->setValue("AutoReconnect",repeat);
        prefs->setValue("Node",node);prefs->setValue("Paused",paused);
        auto k=key();prefs->setValue(k+"IP",target.ip);prefs->setValue(k+"Port",target.port);
        prefs->setValue(k+"Name",target.name);prefs->setValue(k+"ID",target.id);
        prefs->setValue(k+"MAC",target.mac);
        if(!prefs->saveIfNeeded())alert(cn("无法保存配置，请检查文件夹权限。"));
    }
    void readTarget(){
        auto k=key();target={prefs->getValue(k+"Name"),prefs->getValue(k+"IP"),
            prefs->getValue(k+"ID"),prefs->getValue(k+"MAC"),prefs->getIntValue(k+"Port",12000)};
        // One-way import of the owner's existing Direct build. No address shipped in the app.
        if(!rx && !prefs->containsKey(k+"IP")){
            for(auto line:StringArray::fromLines(config().getChildFile("MacMini.ini").loadFileAsString())){
                auto value=line.fromFirstOccurrenceOf("=",false,false).trim();
                if(line.startsWith("IP="))target.ip=value;
                if(line.startsWith("MAC="))target.mac=value.removeCharacters(":-").toUpperCase();
            }
            target.name="Mac mini";
        }
        if(!target.key()||target.mac.length()!=12||!target.mac.containsOnly("0123456789ABCDEF"))target={};
        probe=target;neighbour.check(probe);
    }
    void disconnect(){
        DeskPeer::allowed.store(0);
        if(engine)for(int i=engine->getNumberRemotePeers()-1;i>=0;--i)engine->removeRemotePeer(i,false);
        DeskPeer::lastReply=0;DeskPeer::lastAudio=0;DeskPeer::lastReceived=0;
        attempt=measure=logged=0;bytes=0;speed=rtt=0;
    }
    void closeEngine(){
        disconnect();
        engine=nullptr;holder.reset();audio.reset();
    }
    void openEngine(){
        DeskPeer::receiver.store(rx);DeskPeer::pending=0;
        PropertiesFile::Options opts;opts.applicationName="DualMic";opts.filenameSuffix="settings";
        auto path=config().getChildFile(rx?"Receive.settings":"Send.settings");
        if(!path.existsAsFile())path.replaceWithData(BinaryData::Default_settings,BinaryData::Default_settingsSize);
        audio=std::make_unique<PropertiesFile>(path,opts);
        // Only audio device choices persist. Routing and mute states always come from the role.
        auto def=parseXML(String::fromUTF8(BinaryData::Default_settings,BinaryData::Default_settingsSize));
        auto* xml=def->getChildByName("VALUE")->getChildByName("SonoBusAoO");
        for(auto* param:xml->getChildIterator()){
            auto id=param->getStringAttribute("id");
            if(id=="mastsendmute"||id=="mastinmute"||id=="wet")param->setAttribute("value",rx?1.:0.);
            if(param->hasTagName("ExtraState"))param->setAttribute("UseUdpPort",local);
        }
        audio->setValue("filterStateXML",xml);
        AudioDeviceManager::AudioDeviceSetup setup;setup.sampleRate=48000;setup.bufferSize=rx&&mac?128:256;
        holder=std::make_unique<StandalonePluginHolder>(audio.get(),false,String(),&setup);
        engine=dynamic_cast<SonobusAudioProcessor*>(holder->processor.get());
        jassert(engine);
        engine->setUseSpecificUdpPort(local);
        if(rx){
            // Do not fall back to a microphone even if the OS restored a duplex device.
            auto current=devices().getAudioDeviceSetup();
            current.useDefaultInputChannels=false;current.inputChannels.clear();current.inputDeviceName.clear();
           #if JUCE_MAC
            if(auto* type=devices().getCurrentDeviceTypeObject()){
                type->scanForDevices();
                auto names=type->getDeviceNames(false);
                const auto saved=prefs->getValue("Receiver.Output");
                const auto route=macroute::choose(saved.toStdString(),prefs->getBoolValue("IntegratedRoute"),
                                                  names.contains(macroute::mic),names.contains(macroute::legacy));
                switch(route) {
                    case macroute::Choice::integrated:
                        current.outputDeviceName=macroute::mic;
                        current.sampleRate=48000;
                        current.useDefaultOutputChannels=true;
                        break;
                    case macroute::Choice::blackHole: current.outputDeviceName=macroute::legacy;break;
                    case macroute::Choice::saved: current.outputDeviceName=saved;break;
                    case macroute::Choice::missing: break; // tick() keeps the network closed
                }
                const auto error=devices().setAudioDeviceSetup(current,true);
                if(route==macroute::Choice::integrated && error.isEmpty()
                   && devices().getAudioDeviceSetup().outputDeviceName==macroute::mic){
                    prefs->setValue("Receiver.Output",String(macroute::mic));
                    prefs->setValue("IntegratedRoute",true);
                    holder->saveAudioDeviceState();audio->saveIfNeeded();writePrefs();
                }
            }
           #else
            devices().setAudioDeviceSetup(current,true);
           #endif
        }
        lastDevices=0;
    }
    void initDiscovery(){
        discovery.configure(discover,rx,local,node);
        lastDevices=0;
    }
    void selectAudio(String name){
        auto prev=devices().getAudioDeviceSetup(),next=prev;
        if(name.isEmpty()||name==(rx?prev.outputDeviceName:prev.inputDeviceName))return;
        if(rx){next.outputDeviceName=name;next.useDefaultOutputChannels=true;}
        else {next.inputDeviceName=name;next.useDefaultInputChannels=true;}
       #if JUCE_MAC
        if(rx && name==macroute::mic)next.sampleRate=48000;
       #endif
        disconnect();
        if(devices().setAudioDeviceSetup(next,true).isNotEmpty()){
            devices().setAudioDeviceSetup(prev,true);alert(cn("无法打开所选音频设备。请检查连接和权限。"));
        } else {
           #if JUCE_MAC
            if(rx)prefs->setValue("IntegratedRoute",true);
           #endif
            prefs->setValue(key()+(rx?"Output":"Input"),name);
            holder->saveAudioDeviceState();audio->saveIfNeeded();writePrefs();
        }
        lastDevices=0;tick();
    }
    void peers(){
        auto& p=ui();p.show(Panel::peers);
        p.ip.setText(target.ip,false);p.port.setText(String(target.port),false);
        auto incoming=DeskPeer::pending.load();
        if(rx && !target.key() && incoming){
            p.ip.setText(IPAddress((uint32)(incoming>>16)).toString(),false);
            p.port.setText(String(int(incoming&65535)),false);
        }
        lastDevices=0;
    }
    void settings(){
        auto& p=ui();window->showPanel();
        p.local.setText(String(local),false);p.syncStartup();
        p.discover.setToggleState(discover,dontSendNotification);
        p.reconnect.setToggleState(repeat,dontSendNotification);p.show(Panel::settings);
    }
    void action(int id) {
        auto& p=ui();
        switch(id) {
        case SwitchLanguage:
            english=!english;p.retranslate();window->setName(cn("DualMic · 双机麦克风"));writePrefs();break;
        case Show:window->showPanel();break;
        case Pause:
            paused=!paused;disconnect();writePrefs();break;
        case Reconnect:
            if(!paused){
                disconnect();
                if(engine->getUdpLocalPort()!=local)engine->setUseSpecificUdpPort(local);
                auto* d=devices().getCurrentAudioDevice();
                if(!d || !d->isOpen())devices().restartLastAudioDevice();
                neighbour.notify();
            }break;
        case AutoStart:
            if(!Startup::change(!Startup::enabled()))alert(cn(mac?"请在系统设置的登录项中允许 DualMic。":"无法更改启动项，请检查启动文件夹。"));
            p.syncStartup();break;
       #if JUCE_WINDOWS
        case CloseMode:
            prefs->setValue("CloseToTray",p.closeToTray.getToggleState());
            writePrefs();p.repaint();break;
       #endif
        case Folder:config().startAsProcess();break;
        case Settings:settings();break;
        case Peers:peers();break;
        case Transmit:case Receive:
            if(rx!=(id==Receive)){
                closeEngine();rx=id==Receive;pairing=migrating=false;attempts=0;
                readTarget();openEngine();writePrefs();initDiscovery();p.show(Panel::home);
            }break;
        case Apply: {
            int n=p.local.getText().getIntValue();
            if(!policy::validPort(n)){p.message=cn("请输入 1024 到 65535 之间的端口，避开 5353。");p.repaint();return;}
            discover=p.discover.getToggleState();repeat=p.reconnect.getToggleState();
            if(n!=local){disconnect();local=n;engine->setUseSpecificUdpPort(local);}
            writePrefs();initDiscovery();p.show(Panel::home);break;
        }
        case Scan: return;
        case Pair: {
            auto choice=p.selected();
            if(!choice.key() || localAddresses().contains(choice.ip)){
                p.message=cn("请输入另一台电脑的局域网 IPv4 和有效端口。");p.repaint();return;
            }
            if(choice.ip==target.ip && choice.id.isEmpty()){choice.id=target.id;choice.name=target.name;}
            disconnect();pairing=true;migrating=false;probe=choice;pairAt=Time::getMillisecondCounter();
            neighbour.check(probe);p.message=cn("正在核对局域网设备…");p.repaint();break;
        }
        case Forget:
            disconnect();target={};probe={};pairing=migrating=false;neighbour.check({});
            DeskPeer::pending=0;writePrefs();peers();break;
        case Back:
            if(pairing){pairing=false;probe=target;neighbour.check(target);}
            p.show(Panel::home);break;
        case ExitApp:quit();return;
        default:return;
        }
        logged=0;tick();
    }
    void updatePeers(uint32 now) {
        auto peersFound=discovery.list();
        if(!pairing && !migrating && target.id.isNotEmpty() && neighbour.result().mac.isEmpty()){
            for(const auto& p:peersFound)if(p.id==target.id && p.ip!=target.ip){
                migrating=true;probe=p;pairAt=now;neighbour.check(probe);break;
            }
        }
        ui().setNearby(peersFound,discover);
        if(!pairing && !migrating)return;
        auto match=neighbour.result();
        if(match.key()==probe.key() && match.mac.isNotEmpty()){
            if((migrating||probe.ip==target.ip) && target.mac.isNotEmpty() && target.mac!=match.mac) {
                ui().message=cn("网卡地址已变化，请核实后先忘记旧设备。");
            }else{
                disconnect();target=match;
                if(pairing){paused=false;ui().show(Panel::home);}
                writePrefs();DeskPeer::pending=0;
            }
        } else if(uint32(now-pairAt)<6500)return;
        else ui().message=cn("设备未响应。请核对 IP 和局域网连接。");
        if(probe.key()!=target.key())neighbour.check(target);
        pairing=migrating=false;probe=target;ui().repaint();
    }
    State route(uint32 now,bool audioReady) {
        auto match=neighbour.result();
        auto keyNow=target.key();
        bool trusted=keyNow && keyNow==match.key() && match.mac.isNotEmpty() && match.mac==target.mac;
        bool permission=trusted && !paused && !pairing && !migrating && audioReady && engine->getUdpLocalPort()==local;
        if(!permission && DeskPeer::allowed.load())disconnect();
        if(paused)return State::paused;
        if(engine->getUdpLocalPort()!=local)return State::port;
        if(!audioReady)return State::microphone;
        if(!keyNow)return rx?State::listening:State::invalid;
        if(!permission)return match.mac.isNotEmpty() && match.mac!=target.mac?State::mismatch:State::waiting;
        if(!repeat && attempt && !DeskPeer::allowed.load())return State::stopped;
        DeskPeer::allowed.store(keyNow);
        auto reply=DeskPeer::lastReply.load();
        bool peer=engine->getNumberRemotePeers()>0;
        if(rx){
            if(peer && policy::live(now,DeskPeer::lastReceived.load()) && engine->getRemotePeerRecvActive(0))return State::live;
            return State::listening;
        }
        if(peer && reply && std::int32_t(now-reply)<9500 && engine->getRemotePeerConnected(0)) {
            if(policy::live(now,DeskPeer::lastAudio.load()) && engine->getRemotePeerSendActive(0))return State::live;
            if(attempt && uint32(now-attempt)<4200)return State::linking;
            if(attempt && uint32(now-attempt)<13500)return State::remote;
        }
        if(!attempt || uint32(now-attempt)>=13500){
            if(attempt && !repeat){DeskPeer::allowed.store(0);return State::stopped;}
            disconnect();DeskPeer::allowed.store(keyNow);
            attempt=now;++attempts;
            engine->connectRemotePeer(target.ip,target.port,"","",true);
        }
        return State::linking;
    }

    String hint(State s) {
        switch(s){
            case State::waiting:return cn("正在核对已保存设备的网卡地址");
            case State::linking:return cn("等待接收端响应，请确认对方已启动并允许连接");
            case State::live:
               #if JUCE_WINDOWS
                return cn(ui().closeToTray.getToggleState()?"关闭窗口后继续在系统托盘运行":"关闭窗口后最小化到任务栏，音频继续运行");
               #else
                return cn("关闭窗口后继续在菜单栏运行");
               #endif
            case State::paused:return cn("已暂停，重新打开仍将保持暂停");
            case State::invalid:return cn("选择一台接收设备，或手动填写 IP");
            case State::microphone:return cn("请检查音频设备、权限和系统音频设置");
            case State::port:return cn("UDP 端口被占用，请更改设置或释放端口后重连");
            case State::remote:return cn("网络可达，等待对端允许接收音频");
            case State::mismatch:return cn("已阻止连接，目标网卡与可信设备不符");
            case State::listening:
                if(DeskPeer::pending.load()&&!target.key())return cn("收到请求，点击「可信设备」核对并允许");
                return target.key()?cn("已就绪，等待发送端连接"):cn("点击「可信设备」选择允许接收的来源");
            default:return cn("自动重连已关闭，请手动连接");
        }
    }
    void tick(){
        auto& p=ui();auto now=Time::getMillisecondCounter();lastTick=now;
        auto* d=devices().getCurrentAudioDevice();
        auto setup=devices().getAudioDeviceSetup();
        auto deviceName=rx?setup.outputDeviceName:setup.inputDeviceName;
        bool audioReady=d && d->isPlaying() && d->isOpen() && (rx?!d->getActiveOutputChannels().isZero():!d->getActiveInputChannels().isZero());
        if(rx && d && !d->getActiveInputChannels().isZero())audioReady=false;
        auto requested=prefs->getValue(key()+(rx?"Output":"Input"));
        if(requested.isNotEmpty() && deviceName!=requested)audioReady=false;
       #if JUCE_MAC
        if(rx && requested.isEmpty() && deviceName!=macroute::legacy && deviceName!=macroute::mic)audioReady=false;
        if(rx && deviceName==macroute::mic && (!d || d->getCurrentSampleRate()!=48000))audioReady=false;
       #endif
        if(!lastDevices||uint32(now-lastDevices)>1800){
            if(auto* type=devices().getCurrentDeviceTypeObject())
                p.setInput(type->getDeviceNames(!rx),deviceName);
            auto localList=localAddresses();
            addresses=localList.joinIntoString(" / ");p.localIp=addresses;
            if(!p.isShowing() || p.page==Panel::settings)p.repaint();
            lastDevices=now;
        }
        updatePeers(now);
        now=Time::getMillisecondCounter();
        State next=route(now,audioReady);
        int count=engine->getNumberRemotePeers();
        auto total=count?(rx?engine->getRemotePeerBytesReceived(0):engine->getRemotePeerBytesSent(0)):0;
        if(next!=State::live){measure=0;bytes=0;speed=rtt=0;}
        else {
            auto elapsed=uint32(now-measure);
            if(!measure||elapsed>=950){
                if(measure&&total>=bytes)speed=float(8.*(total-bytes)/elapsed);
                measure=now;bytes=total;
            }
            SonobusAudioProcessor::LatencyInfo li{};
            if(engine->getRemotePeerLatencyInfo(0,li))rtt=li.pingMs;
        }
        auto title=target.key()?(target.name.isEmpty()?cn(rx?"发送电脑":"接收电脑"):target.name):cn(rx?"等待发送端":"选择接收端");
        String addr=target.key()?target.display():cn("本机 UDP ")+String(local);
        auto rate=speed>0?String(speed,1)+" kb/s":cn("—");
        auto ping=rtt>0?String(rtt,1)+" ms":cn("—");
        auto hz=audioReady?String(d->getCurrentSampleRate()/1000.,d->getCurrentSampleRate()==44100?1:0)+cn(rx?" kHz  ·  输出":" kHz  ·  单声道"):cn("设备不可用");
        auto tip=hint(next);
       #if JUCE_MAC
        if(rx && !audioReady)
            tip=english ? "Check the virtual driver or select an output" : cn("请检查虚拟驱动，或手动选择音频输出");
       #endif
        tray->detail=addr+"   "+rate;tray->update(next);
       #if JUCE_MAC
        if(!tray->ready()&&!window->isVisible())window->showPanel();
       #endif
        if(next!=p.state||!logged||uint32(now-logged)>=5000){
            String s;
            s<<Time::getCurrentTime().formatted("%Y-%m-%d %H:%M:%S")<<"  "<<statusName(next)<<"\n"
             <<"Role="<<(rx?"RX":"TX")<<"  Peer="<<addr<<"  LocalUDP="<<engine->getUdpLocalPort()
             <<"  VerifiedLAN="<<int(DeskPeer::allowed.load()!=0)<<"  Attempts="<<attempts<<"  PeerCount="<<count<<"\n"
             <<"SendActive="<<int(!rx&&next==State::live)<<"  ReceiveActive="<<int(rx&&next==State::live)
             <<"  AudioPackets="<<String((int64)(rx?DeskPeer::receivedPackets.load():DeskPeer::audioPackets.load()))
             <<"  Bytes="<<String((int64)total)<<"  Rate="<<rate<<"  RTT="<<ping<<"\n"
             <<"Device="<<deviceName<<"  InputChannels="<<(d?d->getActiveInputChannels().countNumberOfSetBits():0)
             <<"  Hz="<<(d?int(d->getCurrentSampleRate()):0)<<"  Tray="<<int(tray->ready())<<"  Window="<<int(window->isVisible())
             <<"  Nearby="<<int(discovery.list().size())<<"\n";
            status.replaceWithText(s);logged=now;
        }
        if(p.state!=next||p.receiving!=rx||p.where!=addr||p.peerName!=title||p.hz!=hz||p.rate!=rate||p.rtt!=ping||p.tip!=tip){
            p.state=next;p.receiving=rx;p.where=addr;p.peerName=title;p.hz=hz;p.rate=rate;p.rtt=ping;p.tip=tip;p.refresh();
        }
    }
    void timerCallback()override{
        if(!engine)return;
        if(uint32(Time::getMillisecondCounter()-lastTick)>=470)tick();
        if(window->isShowing()&&!window->isMinimised()){
            auto& source=rx?engine->getOutputMeterSource():engine->getInputMeterSource();
            float level=0;for(int i=0;i<source.getNumChannels();++i)level=std::max(level,source.getRMSLevel(i));
            ui().meter(Decibels::gainToDecibels(level,-90.f));
        }
    }
public:
    DualMicApp(){PluginHostType::jucePlugInClientCurrentWrapperType=AudioProcessor::wrapperType_Standalone;}
    const String getApplicationName() override{return "DualMic";}
    const String getApplicationVersion() override{return JucePlugin_VersionString;}
    bool moreThanOneInstanceAllowed()override{return false;}
    void initialise(const String&)override{
        status=DeskPeer::storage().getChildFile("Logs/status.txt");
        if(config().createDirectory().failed() || status.getParentDirectory().createDirectory().failed() || !status.replaceWithText(cn("启动中\n"))){
            NativeMessageBox::showMessageBoxAsync(MessageBoxIconType::WarningIcon,"DualMic",cn("请将整个程序文件夹放在可写位置后重新打开。"));
            Timer::callAfterDelay(3000,[]{JUCEApplication::quit();});return;
        }
        PropertiesFile::Options opts;opts.applicationName="DualMic";opts.filenameSuffix="settings";
        auto path=config().getChildFile("DualMic.settings");
        bool first=!path.existsAsFile();
        prefs=std::make_unique<PropertiesFile>(path,opts);
        english=prefs->getValue("Language",SystemStats::getUserLanguage().startsWithIgnoreCase("zh")?"zh":"en")=="en";
        node=prefs->getValue("Node",Uuid().toString().substring(0,12));
        rx=prefs->getBoolValue("Receiver",mac);
        local=prefs->getIntValue("LocalPort",12000);
        if(!policy::validPort(local))local=12000;
        paused=prefs->getBoolValue("Paused",false);
        if(first && config().getChildFile("Audio.settings").existsAsFile()){
            PropertiesFile old(config().getChildFile("Audio.settings"),opts);paused=old.getBoolValue("Paused",false);
        }
        discover=prefs->getBoolValue("Discovery",true);repeat=prefs->getBoolValue("AutoReconnect",true);
        readTarget();writePrefs();openEngine();neighbour.startThread();initDiscovery();
        window=std::make_unique<MicWindow>();tray=std::make_unique<MicTray>();
        tray->action=ui().action=[this](int x){action(x);};
        ui().choose=[this](String name){selectAudio(name);};
       #if JUCE_WINDOWS
        ui().closeToTray.setToggleState(prefs->getBoolValue("CloseToTray",true),dontSendNotification);
        window->hide=[this]{
            // A transient Explorer failure must not turn Close into Minimize or
            // bring a background window back. update() retries registration.
            if(ui().closeToTray.getToggleState()){
                window->setVisible(false);
                tray->syncIcon();
            }else window->setMinimised(true);
            logged=0;
        };
       #else
        window->hide=[this]{if(tray->ready())window->setVisible(false);else window->setMinimised(true);logged=0;};
       #endif
        tray->init();
        if(!getCommandLineParameterArray().contains("--login") && !(mac&&!first&&Startup::enabled()))window->showPanel();
        tick();startTimerHz(20);
    }
    void anotherInstanceStarted(const String& args)override{
        if(window&&!args.contains("--login")){window->showPanel();logged=0;}
    }
    void systemRequestedQuit()override{quit();}
    void shutdown()override{
        stopTimer();neighbour.signalThreadShouldExit();neighbour.notify();discovery.signalThreadShouldExit();discovery.notify();
        closeEngine();tray.reset();window.reset();prefs.reset();
        neighbour.stopThread(8000);discovery.stopThread(4000);
        if(status.existsAsFile())status.replaceWithText(cn("已退出\n"));
    }
};
}
using dual::DualMicApp;
START_JUCE_APPLICATION (DualMicApp)

