#pragma once
#include "Core/Contracts/RenderTypes.hpp"
#include <algorithm>
#include <string_view>
#include <unordered_map>
namespace md::local {
using std::string; using std::string_view;
inline bool zh=false,tablet=false;
inline string tr(string_view cn,string_view en){return string(zh?cn:en);}
inline const std::unordered_map<string_view,string_view> labels{
    {"MachineGun","机枪战车"},{"HMG","重机枪战车"},{"Missile","导弹车"},{"HeavyMissile","重型导弹车"},{"ShotGun","霰弹战车"},
    {"PlasmaGun","等离子炮车"},{"IonRifle","离子步枪车"},{"RifleTurret","机枪塔"},{"MissileTurret","导弹塔"},{"Vulcan","火神机炮"},
    {"IonCannon","离子炮"},{"LaserTurret","激光塔"},{"PlasmaCannon","等离子炮"},{"Tanker","重型坦克"},
    {"AirStrike-Bomb","空袭轰炸"},{"AirStrike-Missile","空射导弹"},{"AirStrike-Nuclear","战术核打击"},{"AirStrike-EMP","电磁脉冲"},{"Crossfire-Missile","导弹齐射"},
    {"Delete this profile?","确定删除这个存档吗？"},{"Saved progress will be removed.","删除后将失去这个存档的所有进度。"},
    {"No empty profile slots.","存档位已满"},{"Delete a profile to create another.","请先删除一个存档，再新建。"},
    {"Could not save progress.","保存进度失败"},{"Please try again.","请重试。"},
    
    {"Incorrect name.","指挥官名称无效"},{"Use 1 to 10 characters. Chinese is supported.","请输入 1 至 10 个字符，可用中文。"},
    {"Replace all five profiles?","替换全部五个存档？"},{"Your previous save will be backed up.","现有存档会先备份。"},
    {"Could not read recovery code.","无法读取恢复码"},{"Check the complete code and retry.","请检查恢复码是否完整，再试一次。"},
    {"Recovery needs to finish.","恢复尚未完成"},{"Close and reopen the app.","请关闭并重新打开游戏。"},
    {"Progress restored.","进度已恢复"},{"Choose a profile to continue.","请选择一个存档继续。"},
    {"ENTER CODE","输入恢复码"},{"GET CODE","获取恢复码"},{"RECOVERY CODE","恢复码"},{"ENTER RECOVERY CODE","输入恢复码"},
    {"Keep this code to restore all five profiles.","保管好恢复码，可用它恢复全部五个存档。"},{"Paste the complete MD1 code below.","请在下方粘贴完整的 MD1 恢复码。"},
    {"CLOSE","关闭"},{"CANCEL","取消"},{"COPY","复制"},{"CHECK","检查"},
    {"Not enough Cr.","信用点不足"},{"Not enough Mach.","机甲不足"},{"Tap to attack.","点击战场选择攻击目标"},{"Tap to build.","点击战场选择建造位置"},
    {"Resume Game","继续战斗"},{"Save & Exit Game","保存并返回标题"},{"Help","操作指南"},{"Leader Board","排行榜"},
    {"Leader Board is unavailable.","离线版暂不支持排行榜。"},{"FULL","已满"},
    {"Stage Clear Bonus!","通关奖励"},{"You've got a new Mach.","获得新机甲！"},
};
inline string translate(string_view s){
    if(!zh||s.empty())return string(s);
    if(s.front()=='\x01')return string(s.substr(1));
    if(auto i=labels.find(s);i!=labels.end())return string(i->second);
    if(s.starts_with("Stage "))return "第 "+string(s.substr(6))+" 关";
    if(auto i=s.find("  Lv. ");i!=s.npos)return translate(s.substr(0,i))+"   "+string(s.substr(i+6))+" 级";
    if(s.starts_with("Play Time : ")) {
        auto time=string(s.substr(12)); auto min=time.find('\'');
        if(min!=time.npos)return "用时  "+time.substr(0,min)+" 分 "+time.substr(min+2,time.size()-min-3)+" 秒";
    }
    string t(s);
    static constexpr std::pair<string_view,string_view> fixed[]={
        {"Kill count : ","击毁  "},{"Dead count : ","损失  "},{"Lv. ","等级 "},{"Count : ","数量  "},
        {"ATK. : ","攻击 "},{"DEF. : ","防御 "},{"Range : ","射程 "},{"SPD. : ","速度 "},
        {"ATK ","攻击 "},{"DEF ","防御 "},{"Size ","容量 "},{" cell"," 能量"},{" cr"," 点"},{"cr"," 点"}
    };
    if(s[0]>='0'&&s[0]<='9'&&s.back()>='0'&&s.back()<='9')return t;
    for(auto [a,b]:fixed)if(auto i=t.find(a);i!=t.npos)t.replace(i,a.size(),b);
    return t;
}
inline float measure(string_view t,float size){
    float w=0;
    for(unsigned char c:t){
        if(c>=192)w+=.89f;
        else if(c<128)w+=c==' '?.30f:c=='i'||c=='l'||c=='.'||c==','||c==':'||c=='!'?.30f:c>='A'&&c<='Z'?.69f:c=='/'||c=='('||c==')'?.42f:.59f;
    }
    return size*w;
}
inline void label(Frame& f,string_view t,Rect box,float size,Color col={},int align=0,bool literal=false){
    if(t.empty()||box.width<=0||box.height<=0)return;
    float w=measure(t,size);
    float scale=std::min({1.f,box.width/std::max(w,.01f),box.height/(1.16f*size)});
    w*=scale;float h=size*scale*1.36f;
    Sprite s;s.image=(literal?"@\x01":"@")+string(t);s.color=col;
    if(!literal&&zh&&t.starts_with("第 ")&&t.ends_with(" 关")){s.image="@^"+string(t);h=size*1.23f;}
    s.destination={box.x+(box.width-w)*(align<0?0:align==0?.5f:1.f),box.y+(box.height-h)*.5f,w,h};
    f.sprites.push_back(std::move(s));
}
inline float typeSize(float n){return n<6?6.85f:n<8?n+.65f:n;}
inline void fill(Frame& f,Rect box,Color c){
    Sprite s;s.destination=box;s.color=c;f.sprites.push_back(s);
}
}

