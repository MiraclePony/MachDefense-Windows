#pragma once
#include "runtime.hpp"
#include "Core/Presentation/Local.hpp"
#include "Core/Presentation/ProfileName.hpp"

inline wstring widen(string_view s){
    int len=MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),nullptr,0);
    wstring w(len,L'\0');if(len)MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),w.data(),len);return w;
}
inline fs::path saveLocation(){
    wchar_t buf[32768];
    auto len=GetEnvironmentVariableW(L"LOCALAPPDATA",buf,32768);
    if(!len||len>=32768)throw runtime_error("LocalAppData unavailable");
    return fs::path(buf)/L"MachDefenseWin";
}
struct Saves{
    fs::path dir,slot,backup,writing;
    int writes=0;
    bool backed=false;
    explicit Saves(const fs::path& path):dir(path),slot(dir/L"MachDefense.sav"),backup(dir/L"MachDefense.bak"),writing(dir/L"MachDefense.tmp"){
        fs::create_directories(dir);
    }
    static std::optional<Bytes> load(const fs::path& f){
        if(!fs::exists(f)||fs::file_size(f)!=SaveData::byteCount)return {};
        std::ifstream in(f,std::ios::binary);
        Bytes b(SaveData::byteCount);
        if(!in.read((char*)b.data(),b.size()))return {};
        try{(void)SaveData::decode(b);return b;}catch(...){return {};}
    }
    std::optional<Bytes> read(){
        if(auto a=load(slot))return a;
        if(auto b=load(backup)){backed=true;return b;}
        if(fs::exists(slot)||fs::exists(backup))throw runtime_error(local::zh?"无法读取存档，请先备份 MachDefenseWin 目录再恢复存档。":"Unreadable saves. Please back up the MachDefenseWin folder before restoring a good copy.");
        return {};
    }
    bool commit(View bytes){
        if(bytes.size()!=SaveData::byteCount)return false;
        HANDLE file=CreateFileW(writing.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file==INVALID_HANDLE_VALUE)return false;
        DWORD n=0;bool ok=WriteFile(file,bytes.data(),DWORD(bytes.size()),&n,nullptr)&&n==bytes.size()&&FlushFileBuffers(file);CloseHandle(file);
        if(!ok)return false;
        auto v=load(writing);
        if(!v||!std::equal(v->begin(),v->end(),bytes.begin()))return false;
        if(load(slot)){
            if(!ReplaceFileW(slot.c_str(),writing.c_str(),backup.c_str(),0,nullptr,nullptr))return false;
        }else{
            if(fs::exists(slot)){
                auto bad=dir/(L"damaged-"+std::to_wstring(GetTickCount64())+L".sav");
                if(!MoveFileW(slot.c_str(),bad.c_str()))return false;
            }
            if(!MoveFileExW(writing.c_str(),slot.c_str(),MOVEFILE_WRITE_THROUGH))return false;
        }
        writes++;return true;
    }
};
struct NameForm{
    string initial;
    unsigned limit;
    std::optional<string> result;
    static INT_PTR CALLBACK dialog(HWND dlg,UINT msg,WPARAM wp,LPARAM lp){
        if(msg==WM_INITDIALOG){
            auto& f=*(NameForm*)lp;SetWindowLongPtrW(dlg,DWLP_USER,lp);
            if(!local::zh){
                SetWindowTextW(dlg,L"Mach Defense  /  New profile");
                SetDlgItemTextW(dlg,11,L"Commander name (1-10 characters, Chinese supported)");
                SetDlgItemTextW(dlg,1,L"OK");SetDlgItemTextW(dlg,2,L"Cancel");
            }
            POINT p{};RECT a{},b{};GetWindowRect(GetParent(dlg),&a);GetWindowRect(dlg,&b);
            p.x=(a.left+a.right-b.right+b.left)/2;p.y=(a.top+a.bottom-b.bottom+b.top)/2;
            SetWindowPos(dlg,HWND_TOP,p.x,p.y,0,0,SWP_NOSIZE);
            // Let an overlong paste reach validation instead of silently saving its prefix.
            SendDlgItemMessageW(dlg,10,EM_SETLIMITTEXT,64,0);
            SetDlgItemTextW(dlg,10,widen(f.initial).c_str());
            SendDlgItemMessageW(dlg,10,EM_SETSEL,0,-1);SetFocus(GetDlgItem(dlg,10));return FALSE;
        }
        if(msg==WM_COMMAND){
            if(LOWORD(wp)==IDCANCEL){EndDialog(dlg,IDCANCEL);return TRUE;}
            if(LOWORD(wp)==IDOK){
                auto& f=*(NameForm*)GetWindowLongPtrW(dlg,DWLP_USER);
                wchar_t typed[65]{};
                const auto count=GetDlgItemTextW(dlg,10,typed,65);
                char utf8[32]{};
                const int bytes=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,typed,int(count),utf8,31,nullptr,nullptr);
                if(count>f.limit||!bytes||!profile::validName(string_view(utf8,bytes))){
                    SetDlgItemTextW(dlg,11,local::zh?L"请用汉字、字母或数字输入 1 至 10 个字符":L"Use 1-10 Chinese characters, letters or digits.");
                    SetFocus(GetDlgItem(dlg,10));return TRUE;
                }
                f.result=string(utf8,bytes);EndDialog(dlg,IDOK);return TRUE;
            }
        }
        return FALSE;
    }
};
// No configuration files, remote flags, registry switches, or saved defaults.
struct LocalOptions {
    bool allowUnlock=false,allowShop=false;
    static LocalOptions read(){
        LocalOptions result;
        int count=0;
        auto args=CommandLineToArgvW(GetCommandLineW(),&count);
        if(args){
            for(int i=1;i<count;++i){
                const std::wstring_view arg=args[i];
                if(arg==L"--stage-unlock")result.allowUnlock=true;
                if(arg==L"--credit-shop")result.allowShop=true;
            }
            LocalFree(args);
        }
        return result;
    }
};
struct Host final: HostServices{
    const LocalOptions options=LocalOptions::read();
    bool unlocked=false;
    bool stageUnlockEnabled()const override{return options.allowUnlock;}
    bool creditShopEnabled()const override{return options.allowShop;}
    bool allStagesOpen()const override{return options.allowUnlock&&unlocked;}
    bool openAllStages()override{
        if(!options.allowUnlock)return false;
        unlocked=true;return true;
    }
    HWND window;
    Saves saves;
    Sound sound;
    bool modal=false;
    bool warn=false;
    Host(HWND w,Package& p,const fs::path& dir):window(w),saves(dir),sound(p){}
    std::optional<Bytes> readSave()override{return saves.read();}
    bool writeSave(View s)override{
        try{if(saves.commit(s))return true;}catch(...){}
        warn=true;return false;
    }
    void playSound(string_view n,float g,float pan)override{sound.effect(n,g,pan);}
    void playSoundAt(string_view n,Vec2 point,float g)override{sound.effect(n,g,clamp(point.x*.0045f,-.82f,.82f));}
    void playMusic(string_view n,float g)override{sound.music(n,g);}
    void stopMusic()override{sound.stop();}
    void requestName(string initial,size_t length,std::function<void(std::optional<string>)> cb)override{
#ifdef MD_REGRESSION
        const auto current=readSave();
        cb(current&&SaveData::decode(*current).active(0)?"重装机甲先锋小队队长":"钢铁之翼07");return;
#else
        modal=true;
        NameForm form{std::move(initial),unsigned(length)};
        auto r=DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(301),window,NameForm::dialog,(LPARAM)&form);
        modal=false;
        if(r==-1)throw runtime_error("Name dialog unavailable");
        cb(form.result);
#endif
    }
};
