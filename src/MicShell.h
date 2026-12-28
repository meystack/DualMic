// DualMic. GPL-3.0-or-later. Local desktop integration.
#pragma once
#if JUCE_WINDOWS
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#endif

#include "Language.h"
namespace dual {
using namespace juce;
inline File exe() { return File::getSpecialLocation(File::currentExecutableFile); }
inline File config() { return DeskPeer::storage().getChildFile("Config"); }

#if JUCE_WINDOWS
// The startup link is the only optional installation step. Never change another app's link.
struct Startup {
    static File path() {
        wchar_t buf[MAX_PATH]{};
        if (FAILED(SHGetFolderPathW(nullptr, CSIDL_STARTUP, nullptr, SHGFP_TYPE_CURRENT, buf))) return {};
        return File(String(buf)).getChildFile(cn("DualMic.lnk"));
    }
    static File target() {
        auto f=path();
        return f.existsAsFile() ? f.getLinkedTarget() : File{};
    }
    static bool enabled() { return target() == exe(); }
    static bool change(bool on) {
        File file=path();
        if(file==File{}) return false;
        if(file.existsAsFile() && !enabled()) {
            if(!on || target().getFileName()!=exe().getFileName()) return false;
            if(MessageBoxW(nullptr,cn("登录项指向另一份双机麦克风。要改为从当前位置启动吗？").toWideCharPointer(),
                           cn("双机麦克风").toWideCharPointer(),MB_YESNO|MB_ICONQUESTION)!=IDYES) return false;
        }
        if(!on) return !file.existsAsFile() || file.deleteFile();
        IShellLinkW* link=nullptr;
        if(FAILED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&link)))) return false;
        IPersistFile* store=nullptr;
        bool ok=SUCCEEDED(link->SetPath(exe().getFullPathName().toWideCharPointer()))
             && SUCCEEDED(link->SetWorkingDirectory(exe().getParentDirectory().getFullPathName().toWideCharPointer()))
             && SUCCEEDED(link->SetArguments(L"--login"))
             && SUCCEEDED(link->SetDescription(cn("DualMic · 双机麦克风").toWideCharPointer()))
             && SUCCEEDED(link->QueryInterface(IID_PPV_ARGS(&store)))
             && SUCCEEDED(store->Save(file.getFullPathName().toWideCharPointer(),TRUE));
        if(store) store->Release();
        link->Release();
        return ok && enabled();
    }
};

#else
void prepareMacPanel(ComponentPeer* peer);
void describeMacTray(void* handle, const String& text);
struct Startup {
    static bool enabled();
    static bool change(bool on);
};
#endif
enum Action { Show=11, Pause, Reconnect, AutoStart, Folder, ExitApp, Settings, Peers, Transmit, Receive, Apply, Pair, Forget, Back, Scan, SwitchLanguage, CloseMode };
enum class State { waiting, linking, live, paused, invalid, microphone, port, remote, listening, mismatch, offline, stopped };
inline Colour colourFor(State s) {
    if(s==State::live) return Colour(0xff32d6a2);
    if(s==State::paused) return Colour(0xffa9b5c4);
    if(s==State::linking || s==State::waiting) return Colour(0xffffbf55);
    return Colour(0xffff7977);
}
inline String statusName(State s) {
    switch(s) {
        case State::waiting: return cn("等待设备");
        case State::listening: return cn("正在监听");
        case State::mismatch: return cn("设备不符");
        case State::offline: return cn("等待网络");
        case State::stopped: return cn("未连接");
        case State::linking: return cn("正在连接");
        case State::live: return DeskPeer::receiver.load()?cn("接收中"):cn("发送中");
        case State::paused: return cn("已暂停共享");
        case State::invalid: return cn("未配对");
        case State::microphone: return cn("检查音频设备");
        case State::port: return cn("端口被占用");
        case State::remote: return cn("对端未接收");
    }
    return {};
}

#if JUCE_WINDOWS
class MicTray {
    static constexpr UINT trayMsg=WM_APP+37;
    HWND hwnd=nullptr;
    NOTIFYICONDATAW data{};
    UINT taskbar=RegisterWindowMessageW(L"TaskbarCreated");
    const wchar_t* cls=L"DualMic.Tray.2";
    State last=State::invalid;
    bool registered=false,lastEnglish=false;
    HICON makeIcon(State s) {
        BITMAPINFO info{};
        info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth=32; info.bmiHeader.biHeight=-32;
        info.bmiHeader.biPlanes=1; info.bmiHeader.biBitCount=32;
        unsigned* px=nullptr;
        HBITMAP bitmap=CreateDIBSection(nullptr,&info,DIB_RGB_COLORS,(void**)&px,nullptr,0);
        if(!bitmap) return nullptr;
        auto colour=colourFor(s).getARGB();
        for(int y=0;y<32;++y) for(int x=0;x<32;++x) {
            float u=x-15.5f,v=y-15.5f;
            float t=std::max(0.f,std::abs(v+4.f)-3.6f);
            float r=u*u+v*v;
            bool glyph=u*u+t*t<13.f || (v>=-2.f && r>37 && r<78)
                        || (std::abs(u)<1.6f && v>7.f && v<11.6f)
                        || (std::abs(u)<5.f && v>9.f && v<11.6f);
            px[y*32+x]=r<242?(glyph?0xff102036:colour):0;
        }
        BYTE zeros[128]{};
        HBITMAP mask=CreateBitmap(32,32,1,1,zeros);
        ICONINFO ii{}; ii.fIcon=TRUE; ii.hbmMask=mask; ii.hbmColor=bitmap;
        auto result=CreateIconIndirect(&ii);
        DeleteObject(mask); DeleteObject(bitmap);
        return result;
    }
    static LRESULT CALLBACK dispatch(HWND window,UINT msg,WPARAM w,LPARAM l) {
        auto self=(MicTray*)GetWindowLongPtrW(window,GWLP_USERDATA);
        if(!self) return DefWindowProcW(window,msg,w,l);
        if(self->taskbar && msg==self->taskbar) {self->syncIcon();return 0;}
        if(msg==trayMsg && w==1) {
            if(l==WM_LBUTTONDBLCLK || l==NIN_SELECT || l==NIN_KEYSELECT) self->action(Show);
            if(l==WM_RBUTTONUP || l==WM_CONTEXTMENU) self->menu();
            return 0;
        }
        return DefWindowProcW(window,msg,w,l);
    }
public:
    // TaskbarCreated can be broadcast while the original icon still exists.
    // Reuse it before trying to register a new one with the same HWND and ID.
    void syncIcon() {
        registered=hwnd && data.hIcon &&
            (Shell_NotifyIconW(NIM_MODIFY,&data) || Shell_NotifyIconW(NIM_ADD,&data));
    }
    std::function<void(int)> action;
    String detail;
    bool ready() const { return registered; }
    void init() {
        WNDCLASSW wc{}; wc.hInstance=GetModuleHandleW(nullptr);wc.lpfnWndProc=dispatch;wc.lpszClassName=cls;
        RegisterClassW(&wc);
        hwnd=CreateWindowExW(WS_EX_TOOLWINDOW,cls,L"DualMicTray",WS_POPUP,0,0,0,0,nullptr,nullptr,wc.hInstance,nullptr);
        if(!hwnd) return;
        SetWindowLongPtrW(hwnd,GWLP_USERDATA,(LONG_PTR)this);
        data.cbSize=sizeof(data);data.hWnd=hwnd;data.uID=1;
        data.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;
        data.uCallbackMessage=trayMsg;
    }
    void update(State s) {
        if(s==last && data.hIcon && lastEnglish==english) {
            if(!registered)syncIcon();
            return;
        }
        auto icon=makeIcon(s);
        if(!icon)return; // Keep the previous handle until a new one is ready.
        lastEnglish=english;
        last=s;
        auto old=data.hIcon;
        data.hIcon=icon;
        auto tip=cn("双机麦克风 · ")+statusName(s)+cn("  |  双击打开，右键退出");
        wcsncpy_s(data.szTip,tip.toWideCharPointer(),_TRUNCATE);
        syncIcon();
        if(old) DestroyIcon(old);
    }
    void menu() {
        POINT at{};GetCursorPos(&at);
        auto m=CreatePopupMenu();
        auto caption=cn("DualMic   ·   ")+statusName(last);
        AppendMenuW(m,MF_STRING|MF_DISABLED,0,caption.toWideCharPointer());
        AppendMenuW(m,MF_STRING|MF_DISABLED,0,detail.toWideCharPointer());
        AppendMenuW(m,MF_SEPARATOR,0,nullptr);
        AppendMenuW(m,MF_STRING,Show,cn("打开主界面").toWideCharPointer());
        SetMenuDefaultItem(m,Show,FALSE);
        AppendMenuW(m,MF_STRING,Pause,last==State::paused?cn("恢复共享").toWideCharPointer():cn("暂停共享").toWideCharPointer());
        AppendMenuW(m,MF_STRING|(last==State::paused?MF_GRAYED:0),Reconnect,cn("立即重新连接").toWideCharPointer());
        AppendMenuW(m,MF_SEPARATOR,0,nullptr);
        AppendMenuW(m,MF_STRING|(Startup::enabled()?MF_CHECKED:0),AutoStart,cn("登录时自动启动").toWideCharPointer());
        AppendMenuW(m,MF_STRING,Settings,cn("设置").toWideCharPointer());
        AppendMenuW(m,MF_SEPARATOR,0,nullptr);
        AppendMenuW(m,MF_STRING,ExitApp,cn("退出 DualMic").toWideCharPointer());
        SetForegroundWindow(hwnd);
        int id=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON|TPM_NONOTIFY,at.x,at.y,0,hwnd,nullptr);
        PostMessageW(hwnd,WM_NULL,0,0);
        DestroyMenu(m);
        if(id) action(id);
    }
    ~MicTray() {
        if(hwnd) {
            Shell_NotifyIconW(NIM_DELETE,&data);
            if(data.hIcon) DestroyIcon(data.hIcon);
            DestroyWindow(hwnd);
            UnregisterClassW(cls,GetModuleHandleW(nullptr));
        }
    }
};
#else
class MicTray: public SystemTrayIconComponent, private MenuBarModel {
    State last=State::invalid;
    String tooltip;
    // JUCE 7 uses its main-menu handler to create and dispatch status menus,
    // even for an LSUIElement app with no top-level menus of its own.
    StringArray getMenuBarNames() override {return {};}
    PopupMenu getMenuForIndex(int,const String&) override {return {};}
    void menuItemSelected(int,int) override {}
public:
    String detail;
    std::function<void(int)> action;
    ~MicTray() override {
        if(MenuBarModel::getMacMainMenu()==this)MenuBarModel::setMacMainMenu(nullptr);
    }
    bool ready()const {return getNativeHandle()!=nullptr && MenuBarModel::getMacMainMenu()==this;}
    void init(){
        MenuBarModel::setMacMainMenu(this);
        Image icon(Image::ARGB,40,40,true);
        // JUCE displays this 2x alpha mask as a 20 pt macOS template image.
        Graphics g(icon);
        g.setColour(Colours::black);
        g.fillRoundedRectangle(13.0f,2.0f,14.0f,22.0f,7.0f);
        Path stand;
        stand.startNewSubPath(8.0f,16.0f);
        stand.lineTo(8.0f,17.5f);
        stand.cubicTo(8.0f,24.1f,13.4f,29.5f,20.0f,29.5f);
        stand.cubicTo(26.6f,29.5f,32.0f,24.1f,32.0f,17.5f);
        stand.lineTo(32.0f,16.0f);
        stand.startNewSubPath(20.0f,29.5f);
        stand.lineTo(20.0f,36.0f);
        stand.startNewSubPath(14.0f,36.0f);
        stand.lineTo(26.0f,36.0f);
        g.strokePath(stand,PathStrokeType(3.3f,PathStrokeType::curved,PathStrokeType::rounded));
        setIconImage(icon,icon);
    }
    void update(State s){
        last=s;
        auto text="DualMic - "+statusName(s)+" - "+cn("单击打开，右键显示菜单");
        if(text!=tooltip){tooltip=text;describeMacTray(getNativeHandle(),text);}
    }
    void mouseDown(const MouseEvent& e)override {
        if(e.mods.isPopupMenu() || e.mods.isCtrlDown())menu();
        else if(action)action(Show);
    }
    void menu(){
        PopupMenu m;
        m.addSectionHeader("DualMic   "+statusName(last));
        m.addSectionHeader(detail);
        m.addItem(cn("打开主界面"),[this]{action(Show);});
        m.addItem(last==State::paused?cn("恢复共享"):cn("暂停共享"),[this]{action(Pause);});
        m.addItem(cn("重新连接"),last!=State::paused,false,[this]{action(Reconnect);});
        m.addItem(cn("设置"),[this]{action(Settings);});
        m.addSeparator();
        m.addItem(cn("退出 DualMic"),[this]{action(ExitApp);});
        showDropdownMenu(m);
    }
};
#endif
} // dual
