#pragma once
#include "host.hpp"
namespace ui {
using namespace md::local;
inline Color rgb(unsigned c,float a=1){return {((c>>16)&255)/255.f,((c>>8)&255)/255.f,(c&255)/255.f,a};}
const Color white=rgb(0xf0ffff),cyan=rgb(0x8bf3fa),soft=rgb(0xbceef2),black=rgb(0x040b0d,.85f);
inline bool hit(Rect b,Vec2 p){return p.x>=b.x&&p.x<=b.x+b.width&&p.y>=b.y&&p.y<=b.y+b.height;}
inline void pic(Frame& f,string_view img,Rect box,std::optional<Rect> src={},Color color={}){
    Sprite s;s.image=img;s.destination=box;s.sourcePx=src;s.color=color;f.sprites.push_back(std::move(s));
}
inline void tech(Frame& f,string_view msg,float x,float y,float size,Color color=white,float shadow=0,float width=280){
    float len=0;for(unsigned char c:msg)len+=c>=192?1.f:c<128?.54f:0.f;
    const float w=std::min(width,len*size*.91f);
    Sprite s;s.image="@^"+string(msg);s.destination={x-w/2,y-size*.625f,w,size*1.25f};
    if(shadow>0){
        auto u=s;u.color=rgb(0x00090d,.85f);
        for(auto [dx,dy]:{Vec2{0,shadow*1.4f},Vec2{shadow*.68f,shadow*.68f},Vec2{-shadow*.68f,shadow*.68f},Vec2{0,-shadow*.56f}}){
            u.destination.x=s.destination.x+dx;u.destination.y=s.destination.y+dy;f.sprites.push_back(u);
        }
    }
    s.color=color;f.sprites.push_back(std::move(s));
}
inline void lettering(Frame& f,string_view text,Rect box,float size,Color col=white,float shadow=.55f){
    if(size>=11.f)tech(f,text,box.x+box.width*.5f,box.y+box.height*.5f,size,col,shadow,box.width);
    else{
        if(shadow)label(f,text,{box.x,box.y+shadow,box.width,box.height},size,black);
        label(f,text,box,size,col);
    }
}
// Draw original scaled UI elements with their neutral unlettered strip behind localized text.
// All measurements are in the source tile's logical (half-size) coordinates.
inline void sample(Frame& f,const Sprite& s,float left,float top,float w,float h,float u,float v,float sw=.8f,float sh=-1){
    Rect z=s.sourcePx.value_or(Rect{0,0,2*s.destination.width,2*s.destination.height});
    const auto& b=s.destination;
    Sprite part=s;
    part.destination={b.x+left*2*b.width/z.width,b.y+top*2*b.height/z.height,w*2*b.width/z.width,h*2*b.height/z.height};
    part.sourcePx=Rect{z.x+u*2,z.y+v*2,sw*2,(sh<0?h:sh)*2};
    f.sprites.push_back(std::move(part));
}
inline void strip(Frame& f,const Sprite& s,float left,float right,float u){
    Rect z=s.sourcePx.value_or(Rect{0,0,2*s.destination.width,2*s.destination.height});
    auto w=z.width/2,h=z.height/2;
    sample(f,s,0,0,left,h,0,0,left);
    sample(f,s,left,0,right-left,h,u,0);
    sample(f,s,right,0,w-right,h,right,0,w-right);
}
inline void glass(Frame& f,Rect r){
    pic(f,"CommonUI_Top.png",{r.x,r.y,r.width,32});
    if(r.height>64)pic(f,"CommonUI_Mid.png",{r.x,r.y+32,r.width,r.height-64});
    pic(f,"CommonUI_Btm.png",{r.x,r.y+r.height-32,r.width,32});
}
inline void frameLine(Frame& f,Rect b,Color c,float thick=.8f){
    fill(f,{b.x,b.y,b.width,thick},c);fill(f,{b.x,b.y+b.height-thick,b.width,thick},c);
    fill(f,{b.x,b.y,thick,b.height},c);fill(f,{b.x+b.width-thick,b.y,thick,b.height},c);
}
inline void guide(Frame&,string_view,bool);
inline Rect languageBox(const Frame& f){return {(f.logicalWidth-320)*.5f+20,(f.logicalHeight-480)*.5f+181,220,28};}
inline void languageControl(Frame& f){
    auto r=languageBox(f);
    pic(f,"SysMenu_Btn.png",r,Rect{0,0,512,64});
    if(zh){
        lettering(f,"语言",{r.x+28,r.y,30,r.height},11.2f,soft,.4f);
        label(f,"简体中文    /    EN",{r.x+73,r.y,114,r.height},10.7f,cyan);
    }else{
        label(f,"Language    /    ",{r.x+36,r.y,88,r.height},10.8f,cyan);
        label(f,"切换中文",{r.x+122,r.y,54,r.height},10.8f,white);
    }
}
inline void translated(Frame& f,const Sprite& s,bool shopEnabled){
    const auto& a=s.image;auto b=s.destination;float x=b.x,y=b.y,w=b.width,h=b.height,c=x+w*.5f,d=y+h*.5f;
    Rect src=s.sourcePx.value_or(Rect{});
    int j=src.height?int(src.y/src.height+.1f):0;
    auto add=[&](){f.sprites.push_back(s);};
    if(a.empty()||a.front()=='@'){add();return;}
    if(a.find("_HelpScr")!=string::npos){guide(f,a,shopEnabled);return;}
    if(a=="Main_TapToStart.png"){
        tech(f,"点击开始游戏",c,d,14,rgb(0xceff32),1.4f);return;
    }
    if(a=="iPad_SelSlot_BG.jpg"||a=="iPad_SelStage_Fore.png"||a=="iPon_SelSlot_BG@2x.jpg"||a=="iPon_SelStage_Fore@2x.png"){
        if(src.width<630||src.y!=0||h<=88){add();return;}
        const bool pad=a.starts_with("iPad");
        // Keep the native brushed header and its surrounding cabinet.
        float l=pad?109:86,r=pad?283:242;
        sample(f,s,0,0,w,23,0,0,w);sample(f,s,0,23,l,41,0,23,l);
        sample(f,s,l,23,r-l,41,l-4,23,2);sample(f,s,r,23,w-r,41,r,23,w-r);
        sample(f,s,0,64,w,h-64,0,64,w);
        tech(f,a.ends_with("jpg")?"选择存档":"选择关卡",c,pad?43:41,26.4f,white,1.6f);return;
    }
    if(a=="iPad_SelSlot_Sel.png"||a=="iPon_SelSlot_Sel@2x.png"){
        bool ip=a.starts_with("iPad");
        float start=ip?27.f:50.f,end=ip?49.f:89.f;
        sample(f,s,0,0,256,start,0,0,256);
        sample(f,s,0,start,22,end-start,0,start,22);
        sample(f,s,22,start,55,end-start,85,start);
        sample(f,s,77,start,89,end-start,77,start,89);
        sample(f,s,166,start,36,end-start,206,start);
        sample(f,s,202,start,17,end-start,202,start,17);
        sample(f,s,219,start,15,end-start,211,start);
        sample(f,s,234,start,22,end-start,234,start,22);
        sample(f,s,0,end,256,h-end,0,end,256);
        if(ip){
            label(f,"创建时间",{c-104,d-4.5f,43,9},7.7f,white,-1);
            label(f,"上次游玩",{c-104,d+5.7f,43,9},7.7f,white,-1);
            label(f,"关卡",{c+39,d-7,23,11},8.2f,white,-1);
            label(f,"信用点",{c+39,d+7,26,11},8.2f,white,-1);return;
        }
        label(f,"创建时间",{c-104,d-12,58,10},8,white,-1);
        label(f,"上次游玩",{c-104,d+6,58,10},8,white,-1);
        label(f,"关卡",{c+34,d-6,26,13},9,white,-1);label(f,"信用点",{c+34,d+14,30,13},8.4f,white,-1);return;
    }
    if(a.starts_with("Common_Btn_")||a.starts_with("SummaryBtn_")||a=="Support.png"){
        static const std::unordered_map<string_view,string_view> m{
            {"Common_Btn_OK.png","确定"},{"Common_Btn_NEW.png","新建"},{"Common_Btn_DEL.png","删除"},{"Common_Btn_BACK.png","返回"},
            {"Common_Btn_CLOSE.png","关闭"},{"Common_Btn_YES.png","是"},{"Common_Btn_NO.png","否"},{"Support.png","支持"},
            {"SummaryBtn_NextStage.png","下一关"},{"SummaryBtn_Retry.png","重试"},{"SummaryBtn_SelectStage.png","关卡选择"},{"SummaryBtn_LeaderBoard.png","排行榜"}
        };
        if(auto i=m.find(a);i!=m.end()){
            bool summary=a.starts_with("Summary");
            strip(f,s,7,57,5.3f);lettering(f,i->second,b,summary?9.6f:12.5f,j==2?rgb(0x9faaaa):white,.5f);return;
        }
    }
    if(a=="GameUI_HpGauge.png"){
        add();auto left=src.x?89.f:6.f;
        sample(f,s,left,.8f,28,10.5f,src.x?117.f:4.9f,.8f);
        fill(f,{x+left,y+1,27.5f,10.5f},rgb(0xd8dcdf));
        label(f,src.x?"敌方":"我方",{x+left,y+.5f,28,11},8.8f,rgb(0x30373e));return;
    }
    if(a=="GameUI_MachSlot.png"&&h>400){
        add();sample(f,s,60.6f,46,31.6f,9,93,46);label(f,"升级",{x+60,y+46,31,9},7.6f,rgb(0xa2b2b7));return;
    }
    if(a=="CellUpgrade.png"){label(f,"升级",{c-16,d-5,32,10},8.1f,cyan);return;}
    if(a=="Btn_BuildMachUpgrade.png"||a=="Btn_BuildMachUpgradeOn.png"){
        if(a.ends_with("On.png")){label(f,"升级",{c-15,d-5,30,10},8,rgb(0xffe3a1));return;}
        sample(f,s,0,0,36,3,0,0,36);sample(f,s,0,3,4,9,0,3,4);
        sample(f,s,4,3,29,9,3.5f,3);sample(f,s,33,3,3,9,33,3,3);
        sample(f,s,0,12,36,20,0,12,36);label(f,"升级",{c-15,d-13,30,10},8,white);return;
    }
    if((a=="iPad_GameUI_BG.png"||a=="iPon_GameUI_BG@2x.png")&&src.x==0){
        add();bool pad=a.starts_with("iPad");
        float ty=pad?73.f:84.f,by=pad?102.f:105.f;
        sample(f,s,1,ty,35,13,38,ty);sample(f,s,16,by,16,12,32,by);
        lettering(f,"关卡",{x+1,y+ty,35,13},10.1f,white);
        label(f,"点",{x+16,y+by,17,12},9,white);return;
    }
    if(a=="iPon_QuickBtn@2x.png"||a=="iPad_QuickBtn.png"){
        strip(f,s,32,96,28);
        lettering(f,src.y?"基地升级":"菜单",{x+31,y,w-62,h},a.starts_with("iPad")?12.f:10.f,white,.62f);return;
    }
    if(a=="SysMenu_Top.png"||a=="CommonUI_StageClear.png"||a=="CommonUI_Upgrade.png"){
        bool sys=a=="SysMenu_Top.png";
        strip(f,s,44,212,37);
        tech(f,sys?"系统菜单":a=="CommonUI_Upgrade.png"?"升级与装备":"关卡胜利",c,d+(sys?6.f:5.6f),sys?14.2f:15.8f,white,.94f);return;
    }
    if(a=="VolOption.png"){
        sample(f,s,86,0,170,16,86,0,170);
        lettering(f,j?"音效音量":"音乐音量",{x+27,y,57,h},11.2f,white);return;
    }
    if(a.starts_with("Btn_BaseUpgrade_")){
        static const std::unordered_map<string_view,string_view> titles{
            {"BaseCannon.png","基地主炮"},{"BaseDefense.png","基地防御"},{"BuildTime.png","建造速度"},
            {"CrResearch.png","信用点研究"},{"CellResearch.png","能量研究"},{"CellStorage.png","能量仓库"}
        };
        auto i=titles.find(string_view(a).substr(16));
        if(i!=titles.end()){
            strip(f,s,34,108,105.6f);
            lettering(f,i->second,{x+34,y,73,h},11.5f,j==2?rgb(0xa7acad):white,.54f);return;
        }
    }
    if(a.starts_with("Btn_UpgradeBase_")){
        strip(f,s,27,101,20);
        lettering(f,a.ends_with("Close.png")?"关闭":"确认升级",b,12.8f,j==2?rgb(0xaaaeb1):white);return;
    }
    if(a=="UpgradeEquip_UpgradeOn.png"){
        strip(f,s,14,50,12);lettering(f,"可升级",b,8.2f,white,.46f);return;
    }
    if(a.starts_with("UpgradeBtn_")){
        bool buy=a.ends_with("Buy.png"),up=a.ends_with("Upgrade.png");
        Color fg=j<2?white:rgb(0xaaaeb1);
        if(buy||up){
            sample(f,s,0,0,64,7,0,0,64);
            sample(f,s,0,7,39,8,0,7,39);sample(f,s,39,7,13,8,34,7);sample(f,s,52,7,12,8,52,7,12);
            sample(f,s,0,15,64,3,0,15,64);
            sample(f,s,0,18,13,9,0,18,13);sample(f,s,13,18,38,9,12,18);sample(f,s,51,18,13,9,51,18,13);
            sample(f,s,0,27,64,5,0,27,64);
            label(f,"点",{c+10,y+3,10,12},7.4f,fg);
            lettering(f,up?"升级":"购买",{x+10,d,w-20,13},9.6f,fg,.43f);
        }else{strip(f,s,10,54,9.2f);lettering(f,a.ends_with("Uninstall.png")?"卸下":"装备",b,9.6f,fg,.43f);}
        return;
    }
    add();
}
inline Frame compose(GameSession& game,bool pause,bool shopEnabled){
    const Frame& src=game.frame();Frame f;
    f.logicalWidth=src.logicalWidth;f.logicalHeight=src.logicalHeight;
    if(!zh)f=src;
    else{
        f.sprites.reserve(src.sprites.size()+130);
        vector<size_t> offsets;offsets.reserve(src.sprites.size()+1);
        for(auto& s:src.sprites){
            offsets.push_back(f.sprites.size());translated(f,s,shopEnabled);
            if(s.image=="SysMenu_Btm.png")languageControl(f);
        }
        offsets.push_back(f.sprites.size());f.meshes=src.meshes;
        for(auto& m:f.meshes)m.beforeSpriteIndex=offsets[std::min(m.beforeSpriteIndex,src.sprites.size())];
    }
    if(!zh){
        auto it=std::find_if(f.sprites.begin(),f.sprites.end(),[](auto& s){return s.image=="SysMenu_Btm.png";});
        if(it!=f.sprites.end()){
            Frame control;control.logicalWidth=f.logicalWidth;control.logicalHeight=f.logicalHeight;
            languageControl(control);const auto index=it-f.sprites.begin()+1;
            for(auto& m:f.meshes)if(m.beforeSpriteIndex>=size_t(index))m.beforeSpriteIndex+=control.sprites.size();
            f.sprites.insert(it+1,control.sprites.begin(),control.sprites.end());
        }
    }
    if(pause){
        fill(f,{0,0,f.logicalWidth,f.logicalHeight},rgb(0x02060a,.64f));
        label(f,tr("已暂停，按空格继续","Paused     /     Space to resume"),{0,f.logicalHeight/2-15,f.logicalWidth,30},15,white);
    }
    return f;
}
}
#include "guide.hpp"
