#include "host.hpp"
#include "display.hpp"
#include "interface.hpp"
constexpr wchar_t ClassName[]=L"MachDefenseOffline_103_Win";
constexpr wchar_t Caption[]=L"Heavy MACH: Defense    ·    F1 帮助    F11 全屏";
constexpr DWORD style=WS_OVERLAPPEDWINDOW;
struct App{
    HWND wnd{};
    Package resources;
    Frame compose(){return ui::compose(*game,quietPause,host->creditShopEnabled());}
    std::unique_ptr<Host> host;
    std::unique_ptr<GameSession> game;
    std::unique_ptr<Display> renderer;
    using Clock=std::chrono::steady_clock;
    Clock::time_point nextTick{};
    bool fullscreen=false,drag=false,close=false,pad=true,quietPause=false;
    WINDOWPLACEMENT old{sizeof old};
    Vec2 pos{};
    string error;
    void init(const fs::path& dir){
        host=std::make_unique<Host>(wnd,resources,dir);
        renderer=std::make_unique<Display>(wnd,resources);
        loadLanguage();load();title();
    }
    // Use the current user's Windows display language, independently of
    // regional formats and the active input method. Persist only manual choices.
    void loadLanguage(LANGID windowsUI=GetUserDefaultUILanguage()){
        string code;std::ifstream(host->saves.dir/L"language.ini")>>code;
        if(code=="zh-CN")local::zh=true;
        else if(code=="en")local::zh=false;
        else local::zh=PRIMARYLANGID(windowsUI)==LANG_CHINESE;
    }
    void toggleLanguage(){
        cancel();local::zh=!local::zh;
        std::ofstream out(host->saves.dir/L"language.ini");
        out<<(local::zh?"zh-CN":"en");out.close();
        game->refreshText();title();
        if(!out)notice(local::zh?L"本次已切换语言，下次启动时会重新读取语言设置。":L"Could not save language preference.",L"Mach Defense");
    }
    void load(){
        game=std::make_unique<GameSession>(resources,*host,false);
        layout();
    }
    void layout(){
        local::tablet=pad;game->resize(pad?768.f:640.f,pad?1024.f:960.f);renderer->fit(compose());
    }
    bool visible(string_view name)const{
        for(const auto& s:game->frame().sprites)if(s.image==name)return true;return false;
    }
    void clockTick(){
        host->sound.retire();if(!quietPause)game->tick();
    }
    void touch(TouchPhase ph,Vec2 pt){
        if(!quietPause)game->touch({1,ph,pt});
    }
    void tap(float x,float y){
        touch(TouchPhase::began,{x,y});touch(TouchPhase::ended,{x,y});
    }
    void mouse(UINT msg,int x,int y){
        if(!game||!renderer||host->modal)return;
        auto& r=*renderer;
        Vec2 client{(x-r.left)*game->frame().logicalWidth/r.width,(y-r.top)*game->frame().logicalHeight/r.height};
        if(msg==WM_LBUTTONDOWN){
            if(x<r.left||y<r.top||x>=r.left+r.width||y>=r.top+r.height)return;
            if(quietPause)return;
            if(visible("SysMenu_Top.png")&&!visible("MessageBox.png")&&ui::hit(ui::languageBox(game->frame()),client)){
                toggleLanguage();return;
            }
            SetCapture(wnd);drag=true;pos=client;touch(TouchPhase::began,pos);
        }else if(drag){
            pos=client;
            if(msg==WM_MOUSEMOVE)touch(TouchPhase::moved,pos);
            else{drag=false;ReleaseCapture();touch(TouchPhase::ended,pos);}
        }
    }
    void cancel(){if(drag){drag=false;ReleaseCapture();touch(TouchPhase::cancelled,pos);}}
    void toggleFull(){
        if(!fullscreen){
            GetWindowPlacement(wnd,&old);MONITORINFO mi{sizeof mi};
            GetMonitorInfoW(MonitorFromWindow(wnd,MONITOR_DEFAULTTONEAREST),&mi);
            auto a=mi.rcMonitor;fullscreen=true;
            SetWindowLongPtrW(wnd,GWL_STYLE,WS_POPUP|WS_VISIBLE);
            SetWindowPos(wnd,HWND_TOP,a.left,a.top,a.right-a.left,a.bottom-a.top,SWP_FRAMECHANGED|SWP_SHOWWINDOW);
        }else{
            fullscreen=false;SetWindowLongPtrW(wnd,GWL_STYLE,style|WS_VISIBLE);
            SetWindowPlacement(wnd,&old);
            SetWindowPos(wnd,nullptr,0,0,0,0,SWP_FRAMECHANGED|SWP_NOZORDER|SWP_NOMOVE|SWP_NOSIZE);
        }
    }
    void title(){
        if(!local::zh){
            wstring t=quietPause?L"[Paused]  ":L"";
            if(host->sound.muted)t+=L"[Muted]  ";
            SetWindowTextW(wnd,(t+L"Heavy MACH: Defense    ·    F1 Help    F11 Fullscreen").c_str());return;
        }
        wstring s=quietPause?L"【已暂停 · 空格继续】  ":L"";
        if(host->sound.muted)s+=L"【静音】  ";
        SetWindowTextW(wnd,(s+Caption).c_str());
    }
    void notice(const wstring& message,const wchar_t* label){
        cancel();host->modal=true;host->sound.active(false);
        MessageBoxW(wnd,message.c_str(),label,MB_OK|MB_ICONINFORMATION);
        host->modal=false;host->sound.active(!quietPause);
    }
    void help(){
        if(local::zh){
            notice(L"点击标题，选择“新建”，输入指挥官名称（1 至 10 个字符，支持中文）。点击选中的存档，选择关卡后按“确定”。\n\n"
                   L"左键出兵，拖动战场或点击雷达移动视角。点下方的导弹图标切换到特殊攻击。右下角的工具按钮可以更换装备。\n\n"
                   L"击毁敌方单位和通关可获得信用点。游戏不含付费服务。首次启动跟随 Windows 显示语言，可在右下角菜单中切换。\n\n"
                   L"切换窗口或最小化时战斗仍会继续。离开前可按空格暂停。\n\n"
                   L"1–7    右侧出战栏，按从上到下的顺序选择\n"
                   L"空格    暂停或继续      F9    静音      F11    全屏\n"
                   L"F2    切换平板与手机画幅      F8    软件许可\n\n"
                   L"本机存档位置\n"+host->saves.dir.wstring()+
                   L"\n\n仅供粉丝交流体验，请在下载后 24 小时内自行删除本发行包。\n非官方 Windows 离线移植    ·    核心 gelb2/MachDefense v0.3\n原作 Hae-jun Byun    ·    美术 Jae-cheol Park",L"重装机甲 · 防御战    /    操作说明");
        }else{
            notice(L"Click the title, choose NEW and enter a name (1–10 characters, Chinese supported). Click the selected profile, pick a stage and press OK.\n\n"
                   L"Click a unit to deploy. Drag the field or click the radar to scroll. The missile tab opens special attacks. Use the tools button to change equipment.\n\n"
                   L"Earn credits in battle. There are no real-money purchases. The initial language follows Windows. Change it in Menu above the volume sliders.\n\n"
                   L"Battles continue in the background, even when minimized. Press Space to pause before switching away.\n\n"
                   L"1–7    Unit slots\n"
                   L"Space    Pause / resume      F9    Mute      F11    Fullscreen\n"
                   L"F2    Tablet / phone      F8    Licenses\n\n"
                   L"Local saves\n"+host->saves.dir.wstring()+
                   L"\n\nUnofficial Windows port    ·    gelb2/MachDefense v0.3\nOriginal by Hae-jun Byun    ·    Art by Jae-cheol Park",L"Heavy MACH: Defense    /    Help");
        }
    }
    void key(WPARAM k){
        if(!game||host->modal)return;
        if(k==VK_F11||(k==VK_ESCAPE&&fullscreen)){toggleFull();return;}
        if(k==VK_F2){cancel();pad=!pad;layout();return;}
        if(k==VK_F9){host->sound.mute(!host->sound.muted);title();return;}
        if(k==VK_F1){help();return;}
        if(k==VK_F8){
            auto bytes=resource(202);string noticeText((const char*)bytes.data(),bytes.size());
            auto first=noticeText.substr(0,noticeText.find("Credits and scope"));
            notice(widen(first)+L"\nstb_image © Sean Barrett   ·   dr_mp3 © David Reid\n"+(local::zh?L"美术、音乐及关卡的权利归原权利人所有。":L"Artwork, audio and stages belong to their respective rights holders."),L"MachDefense  /  Licenses");return;
        }
        if(k==VK_SPACE||k==VK_ESCAPE){
            cancel();quietPause=!quietPause;host->sound.active(!quietPause);
            nextTick=Clock::now();title();return;
        }
        if(k>='1'&&k<='7'&&visible("RaderMark.png")&&!quietPause&&!drag)
            tap(game->frame().logicalWidth-28,52.f+51.f*float(k-'1'));
    }
    LRESULT message(UINT msg,WPARAM w,LPARAM l){
        switch(msg){
        // Losing focus ends the current pointer gesture only. The mobile
        // core's setActive(false) would also open the in-game pause menu.
        case WM_ACTIVATEAPP:if(!w)cancel();return 0;
        case WM_SIZE:if(w==SIZE_MINIMIZED)cancel();break;
        case WM_CANCELMODE:cancel();break;
        case WM_ERASEBKGND:return 1;
        case WM_GETMINMAXINFO: ((MINMAXINFO*)l)->ptMinTrackSize={330,480};return 0;
        case WM_CAPTURECHANGED:cancel();return 0;
        case WM_MOUSEWHEEL:
            if(game&&!host->modal&&!drag&&!quietPause)game->scrollStages(-3.f*GET_WHEEL_DELTA_WPARAM(w)/WHEEL_DELTA);
            return 0;
        case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_MOUSEMOVE:mouse(msg,GET_X_LPARAM(l),GET_Y_LPARAM(l));return 0;
        case WM_SYSKEYDOWN:if(w==VK_RETURN&&(l&(1<<29))){if(!(l&(1<<30)))toggleFull();return 0;}break;
        case WM_KEYDOWN:if(!(l&(1<<30)))key(w);return 0;
        case WM_DPICHANGED:if(!fullscreen){auto r=(RECT*)l;SetWindowPos(wnd,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);}return 0;
        case WM_CLOSE:close=true;return 0;
        case WM_DESTROY:close=true;PostQuitMessage(0);return 0;
        }
        return DefWindowProcW(wnd,msg,w,l);
    }
    static LRESULT CALLBACK wndproc(HWND h,UINT msg,WPARAM w,LPARAM l){
        auto a=(App*)GetWindowLongPtrW(h,GWLP_USERDATA);
        if(msg==WM_NCCREATE){a=(App*)((CREATESTRUCTW*)l)->lpCreateParams;a->wnd=h;SetWindowLongPtrW(h,GWLP_USERDATA,(LONG_PTR)a);}
        if(!a)return DefWindowProcW(h,msg,w,l);
        try{return a->message(msg,w,l);}
        catch(const std::exception& e){a->error=e.what();a->close=true;return 0;}
    }
    void window(HINSTANCE h,int w=0,int height=0){
        WNDCLASSEXW wc{};wc.cbSize=sizeof wc;wc.style=CS_HREDRAW|CS_VREDRAW;wc.lpfnWndProc=wndproc;
        wc.hInstance=h;wc.hIcon=LoadIconW(h,MAKEINTRESOURCEW(101));wc.hIconSm=wc.hIcon;
        wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.lpszClassName=ClassName;
        if(!RegisterClassExW(&wc))throw runtime_error("Window class");
        RECT a{};SystemParametersInfoW(SPI_GETWORKAREA,0,&a,0);
        if(!height){height=std::min({int(a.bottom-a.top-80),int((a.right-a.left)*1.2),1176});w=height*3/4;}
        RECT r{0,0,w,height};AdjustWindowRectEx(&r,style,FALSE,0);
        w=r.right-r.left;height=r.bottom-r.top;
        if(!CreateWindowExW(0,ClassName,Caption,style,(a.left+a.right-w)/2,(a.top+a.bottom-height)/2,w,height,nullptr,nullptr,h,this))throw runtime_error("CreateWindow");
    }
    void pump(){
        MSG msg{};
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
            if(msg.message==WM_QUIT){close=true;return;}
            TranslateMessage(&msg);DispatchMessageW(&msg);if(close)return;
        }
        const bool minimized=IsIconic(wnd)!=FALSE;
        if(host->warn&&!minimized){
            host->warn=false;
            notice(local::zh?L"存档写入失败，请检查当前用户的可用空间和目录权限。":L"Save failed. Check available space and folder permissions.",L"Mach Defense");
        }
        const auto now=Clock::now();
        if(now<nextTick){
            const auto wait=std::chrono::ceil<std::chrono::milliseconds>(nextTick-now);
            MsgWaitForMultipleObjectsEx(0,nullptr,DWORD(wait.count()),QS_ALLINPUT,MWMO_INPUTAVAILABLE);
            return;
        }
        // Drive the simulation from the monotonic clock, independently of
        // visibility and Present. Allow for short timer delays but never
        // fast-forward a battle after system sleep or a blocking dialog.
        const auto step=std::chrono::nanoseconds(1000000000/(quietPause?8:game->preferredFramesPerSecond()));
        if(nextTick+3*step<now)nextTick=now;
        do{
            if(!quietPause)clockTick();
            nextTick+=step;
        }while(nextTick<=now);
        if(minimized)return;
        renderer->draw(compose());
        if(!renderer->present())renderer=std::make_unique<Display>(wnd,resources,true);
    }
    void loop(){
        ShowWindow(wnd,SW_SHOW);UpdateWindow(wnd);
        if(host->saves.backed)notice(local::zh?L"主存档不完整，已使用最近的可用备份。":L"The main save is damaged. The latest valid backup was loaded.",L"Mach Defense");
        nextTick=Clock::now();
        while(!close)pump();
        if(!error.empty())throw runtime_error(error);
    }
    ~App(){
        game.reset();renderer.reset();host.reset();
        if(wnd&&IsWindow(wnd)){SetWindowLongPtrW(wnd,GWLP_USERDATA,0);DestroyWindow(wnd);}
    }
};
#ifdef MD_REGRESSION
#include "qa.hpp"
#endif
int WINAPI wWinMain(HINSTANCE h,HINSTANCE,PWSTR,int){
    SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
    HRESULT com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    timeBeginPeriod(1);int result=0;
    try{
#ifdef MD_REGRESSION
        regression(h);
#else
        auto mutex=CreateMutexW(nullptr,FALSE,L"Local\\MachDefenseWin_Standalone103");
        if(mutex&&GetLastError()==ERROR_ALREADY_EXISTS){
            if(auto w=FindWindowW(ClassName,nullptr)){ShowWindow(w,SW_RESTORE);SetForegroundWindow(w);}CloseHandle(mutex);return 0;
        }
        {App a;a.window(h);a.init(saveLocation());a.loop();}
        if(mutex)CloseHandle(mutex);
#endif
    }catch(const std::exception& e){
#ifdef MD_REGRESSION
        std::ofstream("qa-error.txt")<<e.what();
#else
        MessageBoxW(nullptr,widen(e.what()).c_str(),L"Mach Defense  /  运行错误",MB_OK|MB_ICONERROR);
#endif
        result=2;
    }
    timeEndPeriod(1);if(SUCCEEDED(com))CoUninitialize();return result;
}

