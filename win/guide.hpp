#pragma once
namespace ui {
inline void guide(Frame& f,string_view name,bool shopEnabled){
    const float w=f.logicalWidth,h=f.logicalHeight,c=w/2,off=(h-480)/2;
    const bool pad=w>360;
    const int page=name.find("Main")!=name.npos?0:std::clamp(int(name[13]-'0'),1,7);
    constexpr string_view titles[]={"操作指南","能量与信用点","战斗操作","战场左侧","战场右侧","机甲升级与装备","特殊攻击","基地升级"};
    const auto line=rgb(0x78fbf4,.85f);
    auto hint=[&](float x,float y,float width,string_view caption){
        Rect r{x,y,width,17};fill(f,r,rgb(0x020b0e,.91f));frameLine(f,r,line,.55f);label(f,caption,r,9.2f,white);
    };
    auto focus=[&](float x,float y,float width,float height){
        frameLine(f,{x-1,y-1,width+2,height+2},rgb(0x9cff8f,.55f),2.2f);
        frameLine(f,{x,y,width,height},line,1.2f);
    };
    auto path=[&](float x,float y,float dx,float dy){
        fill(f,{std::min(x,x+dx),y,std::abs(dx),1},line);fill(f,{x+dx,std::min(y,y+dy),1,std::abs(dy)},line);
    };
    auto arrow=[&](float x,float y,int dir){
        for(int k=-1;k<=1;k+=2){
            Sprite s;s.color=white;s.destination={x+(dir==0?12*k:-9.f)-15,y-1+(dir?10.f*k:0),30,2.4f};
            s.rotationDegrees=dir==0?-38.f*k:-45.f*k;f.sprites.push_back(s);
        }
    };
    if(page==0){
        pic(f,pad?"iPad_SelSlot_BG.jpg":"iPon_SelSlot_BG@2x.jpg",{0,0,w,h});
        auto panel=f.sprites.back();
        sample(f,panel,c-84,20,171,45,c-86,20,1);
        fill(f,{0,0,w,h},rgb(0x010709,.61f));
        tech(f,"操作指南",c,40,14,white,.75f);arrow(c,h-20,0);
        glass(f,{c-126,off+49,252,365});
        tech(f,"战斗手册",c,off+94,21,white,1.25f);
        for(int i=1;i<=7;i++){
            float y=off+153+(i-1)*26;
            label(f,titles[i],{c-109,y-12,218,24},13,cyan);
        }
        label(f,"点击章节查看说明",{c-110,off+346,220,20},10,white);
        label(f,"点击下方箭头返回战场",{c-110,off+366,220,20},10,white);
        label(f,"关闭指南",{c-60,h-53,120,20},10,white);return;
    }
    fill(f,{0,0,w,h},rgb(0x020608,.49f));
    if(page<3){
        float cx=page==1?c:c-12;
        float tw=std::min(244.f,w-86);
        glass(f,{cx-tw/2,42,tw,126});
        tech(f,titles[page],cx,71,17.5f,white,.9f);
        static constexpr string_view copy[][4]={
            {"战斗中有两种主要资源。","生产机甲和建造炮塔需要能量。","能量会自动恢复。摧毁敌人可获得信用点，","用于升级、购买弹药和强化基地。"},
            {"点下方机甲或导弹图标切换出战栏。","点击战车即可生产，炮塔需要指定位置。","选好特殊攻击后，点击战场选择目标。","右侧工具按钮可以升级或更换装备。"}};
        for(int i=0;i<4;i++)label(f,copy[page-1][i],{cx-tw/2+10,87+15.f*i,tw-20,16},10,white);
        if(page==1){
            focus(w-68,1,67,15);focus(1,h-26,pad?96:73,23);
            hint(w-172,190,68,"当前能量");path(w-104,198,53,-181);
            hint(w-172,226,68,"能量上限");path(w-104,234,85,-217);
            hint(69,h-145,61,"信用点");path(69,h-137,-27,111);
        }else{
            focus(w-46,32,44,346);hint(w-130,215,67,"出战栏");path(w-63,223,16,0);
            const float a=pad?147:115.5f,y=h-37;
            for(int i=0;i<3;i++){
                float x=a+i*46.5f;float x1=x+(i-1)*32.f;
                focus(x-17,y-17,34,34);hint(x1-36,y-104,72,i==0?"机甲":i==1?"特殊攻击":shopEnabled?"信用点商店":"内购已关闭");
                path(x1,y-87,x-x1,69);
            }
        }
    }else if(page==3||page==4){
        bool left=page==3;float bx=left?w-129:0;
        fill(f,{bx,0,129,h-39},rgb(0x03080a,.79f));
        fill(f,{left?bx:bx+128,0,.8f,h-39},line);
        constexpr string_view info[][15]={
            {"战场雷达","圆点代表敌我双方单位。","点击可跳转到该位置。","生产队列","建造中的机甲会显示","生产进度。","关卡","左下角为当前关卡。","","信用点","击毁敌方单位获得，","用于购买和升级。","基地耐久","蓝色表示己方耐久，","橙色表示敌方耐久。"},
            {"当前能量","升级能量研究，","可加快恢复速度。","能量上限","升级能量仓库","可提升储量。","出战栏","显示已装备的单位","或特殊攻击。","升级与装备","可升级和更换装备。","","菜单与基地","菜单可暂停和调整设置。","下方可升级基地。"}};
        for(int i=0;i<5;i++){
            float y=21+i*(h-67)/5;
            for(int k=0;k<3;k++)label(f,info[left?0:1][i*3+k],{bx+8,y+18*k,113,18},k?9.4f:12,k?white:cyan,-1);
        }
        if(left){
            focus(1,16,34,131);focus(1,h-56,pad?95:73,51);focus(2,1,235,12);
            hint(58,88,63,"战场雷达");path(58,96,-23,0);
            hint(54,44,65,"基地耐久");path(86,44,0,-30);
            hint(66,h-144,73,"关卡与信用点");path(66,h-136,-29,79);
        }else{
            focus(w-69,1,68,27);focus(w-48,31,46,349);focus(w-(pad?91:69),h-(pad?69:44),pad?89:68,pad?63:42);
            hint(w-140,56,59,"能量");path(w-111,56,67,-28);
            hint(w-143,234,64,"出战栏");path(w-79,242,31,0);
            hint(w-176,h-117,72,"战斗菜单");path(w-104,h-109,63,pad?39:64);
        }
    }else if(page==5||page==6){
        const bool unit=page==5;float cx=c-(unit?28:4);
        glass(f,{cx-123,off+42,246,129});
        tech(f,titles[page],cx,off+72,16,white,1);
        static constexpr string_view text[][4]={
            {"首次通关有机会获得新机甲。","在上方选中机甲，查看属性和升级效果。","花费信用点提升等级。最多装备七种单位。","出战栏满时，先卸下再装备。"},
            {"通关可以获得特殊攻击。","选择武器后，可用信用点购买弹药或升级。","装备后，点击战斗底部的导弹图标，","再选择武器和攻击位置。"}};
        for(int i=0;i<4;i++)label(f,text[unit?0:1][i],{cx-110,off+89+16.f*i,220,16},10,white);
        float ax=c+(unit?38:66);
        focus(ax-165,off+233,134,87);hint(ax-104,off+192,69,"属性与预览");path(ax-71,off+209,0,24);
        focus(ax-24,off+(unit?281:250),48,unit?55:86);
        hint(ax-34,off+207,68,unit?"升级与装备":"购买与升级");path(ax,off+224,0,unit?56:25);
    }else{
        fill(f,{0,0,w,193},rgb(0x030a0d,.77f));
        tech(f,"基地升级",c,37,20,white,1.3f);
        constexpr string_view types[]={"基地主炮","基地防御","建造速度","信用点研究","能量研究","能量仓库"};
        constexpr string_view desc[]={"提升基地火力","增强基地防御","缩短生产时间","提高击毁奖励","加速能量恢复","提升储量上限"};
        for(int i=0;i<6;i++){
            auto r=Rect{c-146+151.f*(i%2),64+38.f*(i/2),141,35};
            label(f,types[i],{r.x,r.y,r.width,17},12,cyan);
            label(f,desc[i],{r.x,r.y+17,r.width,15},10,white);
        }
    }
    Rect nav{0,h-32,w,32};fill(f,nav,rgb(0x010809,.91f));
    label(f,page==1?"":"<  上一页",{1,h-31,77,30},10.5f,cyan);
    label(f,std::to_string(page)+" / 7     关闭指南",{c-73,h-31,146,30},11.5f,white);
    label(f,page==7?"":"下一页  >",{w-79,h-31,77,30},10.5f,cyan);
    label(f,"点击中部返回目录",{c-73,h-53,146,18},9.4f,white);
}
}

