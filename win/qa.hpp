#pragma once
void regression(HINSTANCE h){
    std::ofstream log("qa.log");auto check=[](bool t,string_view s){if(!t)throw runtime_error(string(s));};
    App a;
    a.window(h,768,1024);
    a.init(fs::current_path()/"profile");
    a.renderer.reset();a.renderer=std::make_unique<Display>(a.wnd,a.resources,true);a.layout();auto& r=*a.renderer;
    auto& host=*a.host;
    const bool allowUnlock=host.stageUnlockEnabled(),allowShop=host.creditShopEnabled();
    log<<"Options: unlock="<<allowUnlock<<" shop="<<allowShop<<std::endl;
    log<<"Device WARP="<<r.software<<" audio="<<host.sound.enabled<<" at "<<r.width<<" x "<<r.height<<std::endl;
    host.sound.mute(true);
    // Decode every file in the embedded catalog, even if the first mission never uses it.
    int images=0,waves=0,music=0;
    for(auto& [n,data]:a.resources.files){
        if(n.ends_with(".jpg")||n.ends_with(".png")){
            int w=0,h=0,m=0;auto pixels=stbi_load_from_memory(data.data(),int(data.size()),&w,&h,&m,4);
            check(pixels!=nullptr,"Bad pixels: "+n);stbi_image_free(pixels);
            auto size=a.resources.imageSize(n.starts_with("Images/")?n.substr(7):n);
            check(size.x==w&&size.y==h,"Bad metrics "+n);
            images++;
        }else if(n.ends_with(".wav")){
            auto s=Sound::wav(data);check(!s.bytes.empty(),"Bad wav: "+n);waves++;
        }else if(n.ends_with(".mp3")){
            drmp3_config cfg{};drmp3_uint64 len=0;
            auto buf=drmp3_open_memory_and_read_pcm_frames_s16(data.data(),data.size(),&cfg,&len,nullptr);
            check(buf&&len>1000&&cfg.channels>0,"Bad MP3: "+n);drmp3_free(buf,nullptr);music++;
        }
    }
    log<<"All media decoded. Images="<<images<<" SFX="<<waves<<" music="<<music<<std::endl;
    if(host.sound.output){host.sound.muted=false;host.sound.output->SetVolume(0);}
    auto snap=[&](const string& name){
        auto f=a.compose();r.draw(f);r.capture(name);
        log<<name<<": sprites "<<f.sprites.size()<<", meshes "<<f.meshes.size()<<", save "<<host.saves.writes<<", music "<<host.sound.track<<std::endl;
    };
    auto tick=[&](int n){for(int i=0;i<n;++i)a.clockTick();};
    auto tap=[&](float x,float y){
        int px=r.left+int(std::lround(x*r.width/a.game->frame().logicalWidth)),py=r.top+int(std::lround(y*r.height/a.game->frame().logicalHeight));
        a.mouse(WM_LBUTTONDOWN,px,py);a.mouse(WM_LBUTTONUP,px,py);tick(1);
    };
    const auto systemLang=GetUserDefaultUILanguage();
    check(local::zh==(PRIMARYLANGID(systemLang)==LANG_CHINESE),"Unexpected Windows startup language");
    const auto pref=host.saves.dir/L"language.ini";
    check(!fs::exists(pref),"Default selection must not create an override");
    for(LANGID id:{0x0804,0x0404,0x0c04,0x1004,0x1404,0x7c04}){a.loadLanguage(id);check(local::zh,"Chinese Windows UI");}
    for(LANGID id:{0x0409,0x0809,0x0407,0x0411,0x0412}){a.loadLanguage(id);check(!local::zh,"Non-Chinese Windows UI");}
    std::ofstream(pref)<<"unknown";
    a.loadLanguage(0x0409);check(!local::zh,"Bad preference EN fallback");
    a.loadLanguage(0x0804);check(local::zh,"Bad preference ZH fallback");
    fs::remove(pref);
    a.game->refreshText();a.title();
    log<<"Windows UI LANGID "<<systemLang<<" and simulated Chinese, English, German, Japanese and Korean defaults passed"<<std::endl;
    tick(47);snap("01_title");check(a.visible("iPad_Title_Main.png"),"Wrong title");
    check(a.game->frame().logicalHeight==512,"incorrect height");
    tap(190,240);tick(200);snap("02_slots");check(a.visible("iPad_SelSlot_BG.jpg"),"No slots");
    tap(272,482);tick(35);snap("03_profile");check(SaveData::decode(*host.readSave()).active(0),"No save");
    check(SaveData::decode(*host.readSave()).name(0)=="钢铁之翼07"&&a.visible("@\x01钢铁之翼07"),"Mixed name not saved or drawn");
    tap(192,156);tick(200);snap("04_missions");check(a.visible("iPad_SelStage_Fore.png"),"No stage selection");
    auto rows=[&](){
        unsigned count=0;for(const auto& s:a.game->frame().sprites)
            if(s.image=="SelStage_Btn_Stage.png"&&s.sourcePx&&s.sourcePx->y==0)++count;
        return count;
    };
    check(!host.allStagesOpen()&&rows()==1,"Initial progression");
    if(!allowUnlock){
        check(!a.visible("@解锁全部关卡")&&!host.openAllStages(),"Unlock control active by default");
        tap(192,78);tick(5);
        check(rows()==1&&!host.allStagesOpen(),"Hidden unlock hit target");
    }else{
        const auto beforeUnlock=host.readSave();
        auto unlockedRows=[&](){
            unsigned count=0;for(const auto& s:a.game->frame().sprites)
                if(s.image=="SelStage_Btn_Stage.png"&&s.sourcePx&&s.sourcePx->y==0)++count;
            return count;
        };
        check(unlockedRows()==1&&a.visible("@解锁全部关卡"),"Initial access");
        tap(192,78);tick(7);snap("unlocked");
        check(unlockedRows()==80&&host.allStagesOpen()&&host.readSave()==beforeUnlock,"Unlock must not mark cleared");
        check(!fs::exists(host.saves.dir/L"stages.ini"),"Unexpected saved access preference");
        auto wheel=[&](int delta){a.message(WM_MOUSEWHEEL,MAKEWPARAM(0,delta*WHEEL_DELTA),0);tick(58);};
        wheel(-30);tap(191,424);tick(5);snap("stage80");
        auto isSelected=[&](float y){for(const auto& s:a.game->frame().sprites)if(s.image=="SelStage_Btn_Stage.png"&&s.sourcePx&&s.sourcePx->y==192&&std::abs(s.destination.y+16-y)<1)return true;return false;};
        check(isSelected(424),"Stage 80 selection");
        a.key(VK_F2);tick(5);snap("stage80_phone");a.key(VK_F2);tick(4);
        wheel(30);tap(191,136);tick(5);check(isSelected(136),"Return to first stage");
        log<<"Unlocked 80 stages, first/last selection, intact progress passed"<<std::endl;
    }
    tap(192,482);tick(7);snap("support");check(a.visible("@hornball")&&a.visible("@rainbowptor@gmail.com")&&a.visible("@Windows 移植与中文适配由 CODEX 制作"),"Missing Support credits");
    check(a.visible("@MachDefense v1.0.3 - (com.wemadeent.HeavyMachDefence).ipa"),"Missing source");
    tap(192,445);tick(10);check(!a.visible("@hornball"),"Unable to close Support");
    tap(272,482);tick(260);snap("05_tutorial");
    check(a.visible("iPad_HelpScrMain_us.jpg"),"Missing iPad guide");
    for(int i=1;i<=7;i++){tap(192,169+26*(i-1));snap("help"+std::to_string(i));tap(192,147);}
    tap(192,484);tick(3);snap("06_battle");
    check(a.visible("RaderMark.png")&&a.visible("iPad_GameUI_BG.png"),"No iPad radar");
    check(a.renderer->embeddedFontLoaded(),"Private typeface failed to load");
    auto before=SaveData::decode(*host.readSave());
    auto bal=before.credits(0);check(bal==0,"nonzero initial account");
    a.key('B');a.key(VK_F3);a.key('B');check(local::zh&&host.saves.writes<5,"Legacy controls still work");
    auto checkShop=[&](float x,float y,unsigned slot,bool grant,bool testFailure){
        const auto original=host.readSave();const int writes=host.saves.writes;
        const float dx=local::tablet?32.f:0.f,dy=local::tablet?16.f:0.f;
        const auto initial=SaveData::decode(*original);
        auto open=[&](){return a.visible(local::zh?"@免费领取":"@CLAIM FREE");};
        tap(x,y);tick(5);check(open(),"No shop");
        snap(!local::tablet?"shop_phone":!local::zh?"shop_en":slot==0?"shop":"shop80");
        tap(65+dx,287+dy);tick(3);
        check(!open()&&host.readSave()==original&&host.saves.writes==writes,"Shop Cancel changed progress");
        if(!grant)return;
        tap(x,y);check(open(),"Could not reopen shop");
        if(testFailure){
            const auto path=host.saves.writing;host.saves.writing=host.saves.dir/"missing"/"fail.tmp";
            tap(215+dx,287+dy);
            check(host.warn&&open()&&host.readSave()==original&&host.saves.writes==writes,"Failed write changed balance");
            host.saves.writing=path;host.warn=false;
        }
        tap(215+dx,287+dy);tick(5);
        check(a.visible(local::zh?"@^信用点已到账":"@CREDITS RECEIVED")&&!open(),"Credit confirmation");
        const auto after=SaveData::decode(*host.readSave());
        check(after.credits(slot)==initial.credits(slot)+300000&&host.saves.writes==writes+1,"Single grant");
        check(initial.stage(slot)==after.stage(slot)&&after.builds(slot).size()==initial.builds(slot).size(),"Unexpected reward");
        if(slot==0)snap("receipt");
        tap(215+dx,287+dy);check(host.saves.writes==writes+1,"Click through receipt");
        tap(160+dx,287+dy);tick(3);
        check(!a.visible("@^信用点已到账")&&!a.visible("@CREDITS RECEIVED"),"Receipt close");
    };
    auto checkDisabled=[&](float x,float y){
        const auto original=host.readSave();const int writes=host.saves.writes;
        auto stillDim=[&](){
            for(const auto& s:a.game->frame().sprites)
                if(s.image=="MachButton.png"&&s.sourcePx&&s.sourcePx->y==192)
                    return s.sourcePx->x==0&&s.color.r<.7f&&s.color.a<1;
            return false;
        };
        check(stillDim(),"Purchase not dimmed");
        a.touch(TouchPhase::began,{x,y});check(stillDim(),"Pressed purchase glow");
        a.touch(TouchPhase::moved,{x-53,y-109});a.touch(TouchPhase::moved,{x,y});
        a.touch(TouchPhase::ended,{x,y});
        for(int i=0;i<5;i++)tap(x,y);
        check(stillDim()&&!a.visible("MessageBox.png")&&!host.warn,"Purchase UI active");
        check(host.saves.writes==writes&&host.readSave()==original,"Purchase modified progress");
    };
    // Exercise the real Win32 pump against a hidden test window. Read the
    // in-game energy digits so this verifies simulation, not just host ticks.
    auto energy=[&](){
        int value=0,digits=0;
        for(const auto& s:a.game->frame().sprites)
            if(s.image=="NumSet_Stage.png"&&s.sourcePx&&s.destination.y<30){
                value=10*value+int(std::lround(s.sourcePx->x/s.sourcePx->width));++digits;
            }
        check(digits!=0,"No energy digits");return value;
    };
    auto runFor=[&](int ms){
        const auto until=App::Clock::now()+std::chrono::milliseconds(ms);
        while(App::Clock::now()<until){a.pump();check(!a.close,"Unexpected close in pump");}
    };
    auto focus=[&](bool active){SendMessageW(a.wnd,WM_ACTIVATEAPP,active,0);};
    auto space=[&](){SendMessageW(a.wnd,WM_KEYDOWN,VK_SPACE,0);};
    const auto normalStyle=GetWindowLongPtrW(a.wnd,GWL_STYLE);
    auto minimized=[&](bool value){
        SetWindowLongPtrW(a.wnd,GWL_STYLE,value?normalStyle|WS_MINIMIZE:normalStyle);
        SendMessageW(a.wnd,WM_SIZE,value?SIZE_MINIMIZED:SIZE_RESTORED,value?0:MAKELPARAM(768,1024));
        check((IsIconic(a.wnd)!=FALSE)==value,"Window minimization flag");
    };
    const int startEnergy=energy();
    focus(false);runFor(520);const int backgroundEnergy=energy();
    check(backgroundEnergy>startEnergy&&!a.visible("SysMenu_Top.png"),"Focus loss paused the battle");
    minimized(true);runFor(1020);const int trayEnergy=energy();
    check(trayEnergy>backgroundEnergy&&!a.visible("SysMenu_Top.png"),"Minimizing stopped battle");
    minimized(false);focus(true);runFor(280);
    check(energy()>trayEnergy&&!a.quietPause&&!a.visible("SysMenu_Top.png"),"Restore paused battle");
    space();const int held=energy();
    check(a.quietPause&&host.sound.track=="GamePlay.mp3"||a.quietPause&&!host.sound.enabled,"Manual pause");
    SendMessageW(a.wnd,WM_KEYDOWN,VK_SPACE,1L<<30); // held key must not repeat
    focus(false);minimized(true);runFor(610);minimized(false);focus(true);runFor(310);
    check(a.quietPause&&held==energy()&&!a.visible("SysMenu_Top.png"),"Manual pause lost across restore");
    snap("space_hold");space();runFor(530);
    check(!a.quietPause&&energy()>held,"Space did not resume");
    log<<"Energy: start="<<startEnergy<<" background="<<backgroundEnergy<<" minimized="<<trayEnergy
       <<" manual pause="<<held<<" resumed="<<energy()<<std::endl;
    if(allowShop){
        checkShop(240,475,0,true,true);
        log<<"Optional credit claim, cancel and save error rollback passed"<<std::endl;
    }else{
        checkDisabled(240,475);tick(5);snap("iap_disabled");
        log<<"Disabled credit button: no action, no balance change"<<std::endl;
    }
    tap(336,458);tick(14);snap("08_pause");check(a.visible("SysMenu_Top.png"),"No menu");
    const int inMenu=energy();
    focus(false);minimized(true);runFor(350);minimized(false);focus(true);runFor(180);
    check(a.visible("SysMenu_Top.png")&&energy()==inMenu,"In-game menu did not remain paused");
    log<<"Explicit menu pause and Space pause survived focus changes and minimization"<<std::endl;
    tap(170,211);tick(4);check(!local::zh,"Language control");snap("menu_en");a.loadLanguage(0x0804);check(!local::zh,"Preference EN");
    tap(166,112);tick(8);snap("battle_en");if(allowShop)checkShop(240,475,0,false,false);else checkDisabled(240,475);
    tap(335,459);tick(5);tap(162,160);tick(10);snap("guide_en");tap(192,488);tick(5);
    tap(336,458);tick(10);tap(174,211);tick(4);a.loadLanguage(0x0409);check(local::zh,"Preference Chinese");tap(166,112);tick(8);
    tap(349,402);tick(10);tap(65,86);tick(10);snap("equip");tap(224,370);tick(11);
    tap(193,475);tick(8);tap(349,402);tick(10);tap(92,87);tick(10);snap("attack");tap(252,370);tick(10);tap(147,475);tick(5);
    a.key(VK_F2);tick(3);snap("07_phone");if(allowShop)checkShop(208.5f,443,0,false,false);else checkDisabled(208.5f,443);
    const int phoneStart=energy();focus(false);minimized(true);runFor(420);minimized(false);focus(true);
    check(energy()>phoneStart&&!a.quietPause&&!a.visible("SysMenu_Top.png"),"Phone minimized battle");
    tap(284,446);tick(5);snap("phone_menu");tap(130,96);tick(5);
    a.key(VK_F2);tick(7);
    tap(336,491);tick(55);snap("09_upgrades");
    check(a.visible("Btn_BaseUpgrade_BaseCannon.png"),"Missing base drawer");
    auto button=[&](string_view name){
       for(const auto& s:a.game->frame().sprites)if(s.image==name){
            auto b=s.destination;tap(b.x+b.width/2,b.y+b.height/2);return true;
       }
       return false;
    };
    check(button("Btn_UpgradeBase_Close.png"),"Missing close");tick(60);
    bool win=false;
    for(int i=0;i<34000;i++){
        if(i==1000)tap(16,83);if(i==2402)tap(16,50);if(i==5200)tap(16,22);if(i%80==0)tap(356,103);
        if(i%320==100)a.key('1');
        a.clockTick();
        if(i==190||i==500||i==1200||i==2400||i==3800||i==10000)snap("field"+std::to_string(i));
        if(i%200==0)r.draw(a.compose());if(i==1500||i==2300||i==2900||i==4200||i==6200||i==8100||i==10600||i==12000||i==13700||i==14000||i==14700)snap("fight"+std::to_string(i));
        if(i%20==0&&(a.visible("SummaryBtn_NextStage.png")||a.visible("SummaryBtn_Retry.png"))){
            win=a.visible("SummaryBtn_NextStage.png");log<<"Summary on tick "<<i<<", won "<<win<<std::endl;break;
        }
    }
    tick(240);snap("10_result");
    log<<"Sound calls="<<host.sound.played<<", music starts="<<host.sound.decoded<<std::endl;
    auto saved=SaveData::decode(host.readSave().value());log<<"Progress stage index="<<saved.stage(0)<<" cr="<<saved.credits(0)<<std::endl;
    check(saved.credits(0)/300000==int(allowShop),"Unexpected credit grant");
    if(win){check(saved.stage(0)==1&&saved.clearCount(0,0)>0,"Missing stage 1 clear");button("SummaryBtn_NextStage.png");tick(250);snap("11_next");}
    a.game.reset();a.load();tick(80);tap(192,240);tick(190);snap("reload");
    check(a.visible("@\x01钢铁之翼07")&&saved.name(0)=="钢铁之翼07","Mixed name was lost");
    tap(192,156);tick(210);snap("second");
    check(a.visible("iPad_SelStage_Fore.png"),"Loading failed");
    check(SaveData::decode(*host.readSave()).credits(0)==saved.credits(0),"Balance persistence");
    check(fs::exists(host.saves.backup),"No backup");check(win,"Lost stage 1");
    tap(112,482);tick(202);tap(272,482);tick(20);snap("two_slots");
    const auto prior=SaveData::decode(*host.readSave());check(prior.active(1)&&!prior.credits(1),"Second pilot");
    check(prior.name(1)=="重装机甲先锋小队队长"&&a.visible("@\x01重装机甲先锋小队队长"),"Ten-character name did not round-trip");
    a.key(VK_F2);tick(6);snap("slots_phone");a.key(VK_F2);tick(6);
    tap(192,237);tick(220);tap(272,482);tick(255);tap(192,490);tick(6);if(allowShop)checkShop(240,475,1,true,false);else checkDisabled(240,475);tick(10);
    auto second=SaveData::decode(*host.readSave());
    check(second.credits(1)==(allowShop?300000:0)&&second.credits(0)==prior.credits(0),"Wrong account");
    tap(336,458);tick(5);tap(168,211);tick(6);tap(162,136);tick(250);snap("title_en");tap(192,250);tick(200);snap("slots_en");
    check(a.visible("@\x01重装机甲先锋小队队长")&&a.visible("@\x01钢铁之翼07"),"English menu lost names");
    log<<"Chinese and mixed names survived saves, reload and language changes"<<std::endl;
    check(a.visible("iPad_SelSlot_BG.jpg"),"Title return");
    tap(192,237);tick(220);tap(192,482);tick(10);snap("support_en");
    check(a.visible("@Windows port and Chinese localization by CODEX"),"Missing English credits");
    a.key(VK_F2);tick(10);snap("support_phone");tap(160,429);tick(10);check(!a.visible("@hornball"),"Phone Support close");
    check(!fs::exists(host.saves.dir/L"stages.ini"),"Optional feature persisted");
    log<<"Chinese/English support and provenance passed"<<std::endl;
    log<<"Isolated accounts and English slots passed"<<std::endl;
    log<<"Relaunch, save persistence, backup and clear passed"<<std::endl;
}
