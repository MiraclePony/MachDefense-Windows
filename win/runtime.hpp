#pragma once
#include "Core/Session/GameSession.hpp"
#include "Core/Simulation/World.hpp"
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <mmsystem.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <xaudio2.h>
#include <wrl/client.h>
#include <algorithm>
#include <iterator>
#include <cstdint>
#include <stdexcept>
#include <filesystem>
#include <fstream>
#include <chrono>
#include <sstream>
#include <unordered_map>
#include <map>
#include <array>
#include <cmath>
#include <memory>
#include <cstring>
#include <cstdio>
#include <utility>
#include <bit>
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#include "stb_image.h"
#define DR_MP3_NO_STDIO
#include "dr_mp3.h"

using namespace md;
using Microsoft::WRL::ComPtr;
namespace fs = std::filesystem;
using View = std::span<const std::uint8_t>;
using std::string;
using std::wstring;
using std::string_view;
using std::runtime_error;
using std::vector;
using std::max;
using std::min;
using std::clamp;
inline void ensure(HRESULT hr, const char* what) {
    if(FAILED(hr)){char s[140];snprintf(s,sizeof s,"%s (0x%08X)",what,unsigned(hr));throw runtime_error(s);}
}
inline uint32_t word32(const void* p){uint32_t x;memcpy(&x,p,4);return x;}
inline uint16_t word16(const void* p){uint16_t x;memcpy(&x,p,2);return x;}
inline View resource(WORD id){
    auto h=FindResourceW(nullptr,MAKEINTRESOURCEW(id),RT_RCDATA);
    if(!h)throw runtime_error("Resource missing");
    auto a=LoadResource(nullptr,h);
    if(!a)throw runtime_error("Resource read failed");
    return {(const unsigned char*)LockResource(a),SizeofResource(nullptr,h)};
}
struct Package : ResourceAccess {
    std::map<string,View,std::less<>> files;
    std::unordered_map<string,Vec2> dims;
    Package(){
        View v=resource(201);
        if(v.size()<8||memcmp(v.data(),"MDP1",4))throw runtime_error("Damaged package");
        auto count=word32(v.data()+4);v=v.subspan(8);
        for(unsigned i=0;i<count;i++){
            if(v.size()<8)throw runtime_error("Incomplete index");
            size_t n=word32(v.data()),z=word32(v.data()+4);
            if(n>512 || n+z>v.size()-8)throw runtime_error("Invalid file size");
            files.emplace(string((const char*)v.data()+8,n),v.subspan(8+n,z));
            v=v.subspan(8+n+z);
        }
        if(!v.empty()||files.size()!=count)throw runtime_error("Incomplete package");
        stbi_convert_iphone_png_to_rgb(1);
        stbi_set_unpremultiply_on_load(1);
    }
    static string path(string_view name){
        return name.starts_with("Generated/") ? string(name) : "Images/"+string(name);
    }
    View get(string_view key) const{
        auto it=files.find(key);
        if(it==files.end())throw runtime_error("Missing resource: "+string(key));
        return it->second;
    }
    Bytes read(string_view key) override{auto s=get(key);return Bytes(s.begin(),s.end());}
    Vec2 imageSize(string_view key) override{
        auto k=string(key);auto it=dims.find(k);if(it!=dims.end())return it->second;
        auto f=files.find(path(key));if(f==files.end())return {};
        auto data=f->second;
        int w=0,h=0,c=0;
        if(!stbi_info_from_memory(data.data(),int(data.size()),&w,&h,&c))throw runtime_error("Invalid image metadata: "+k);
        return dims.emplace(k,Vec2{float(w),float(h)}).first->second;
    }
};
struct Sound {
    Package &p;
    ComPtr<IXAudio2> device;
    IXAudio2MasteringVoice* output=nullptr;
    IXAudio2SourceVoice* song=nullptr;
    struct Sample{ WAVEFORMATEX format={};View bytes;};
    std::map<string,Sample,std::less<>> effects;
    struct Playing{ IXAudio2SourceVoice* voice; };
    vector<Playing> mix;
    vector<drmp3_int16> frames;
    bool enabled=false,muted=false;
    string track;
    int played=0,decoded=0;
    explicit Sound(Package &pack,bool allow=true):p(pack){
        if(!allow)return;
        if(FAILED(XAudio2Create(&device,0,XAUDIO2_DEFAULT_PROCESSOR)))return;
        if(FAILED(device->CreateMasteringVoice(&output,2)))return;
        output->SetVolume(0.64f);enabled=true;
    }
    static Sample wav(View b){
        Sample s{};
        if(b.size()<44 || memcmp(b.data(),"RIFF",4)||memcmp(b.data()+8,"WAVE",4))return {};
        for(size_t i=12;i+8<=b.size();){
            auto ptr=b.data()+i; size_t n=word32(ptr+4);i+=8;
            if(n>b.size()-i)return {};
            if(!memcmp(ptr,"fmt ",4)&&n>=16)memcpy(&s.format,b.data()+i,16);
            if(!memcmp(ptr,"data",4))s.bytes=b.subspan(i,n);
            i+=n+(n&1);
        }
        if(s.format.wFormatTag!=1 || !s.format.nBlockAlign || s.bytes.size()%s.format.nBlockAlign)return {};
        return s;
    }
    void mute(bool value){ muted=value; if(output)output->SetVolume(muted?0.f:.64f); }
    void active(bool a){if(enabled){if(a)device->StartEngine();else device->StopEngine();}}
    void retire(){
        for(auto it=mix.begin();it!=mix.end();){
            XAUDIO2_VOICE_STATE state{};
            it->voice->GetState(&state,XAUDIO2_VOICE_NOSAMPLESPLAYED);
            if(!state.BuffersQueued){it->voice->DestroyVoice();it=mix.erase(it);}else ++it;
        }
    }
    void effect(string_view name,float gain,float pan){
        if(!enabled||muted||gain<.001f||mix.size()>=40)return;
        auto it=effects.find(name);
        if(it==effects.end()){
            auto f=p.files.find("Audio/"+string(name));if(f==p.files.end())return;
            it=effects.emplace(string(name),wav(f->second)).first;
        }
        auto& s=it->second;if(s.bytes.empty())return;
        IXAudio2SourceVoice* v=nullptr;
        if(FAILED(device->CreateSourceVoice(&v,&s.format,0)))return;
        XAUDIO2_BUFFER b{};b.Flags=XAUDIO2_END_OF_STREAM;b.AudioBytes=UINT32(s.bytes.size());b.pAudioData=s.bytes.data();
        v->SetVolume(clamp(gain,0.f,1.2f));
        auto l=clamp(1-pan,0.f,1.f),r=clamp(1+pan,0.f,1.f);
        if(s.format.nChannels==1){float m[]={l,r};v->SetOutputMatrix(output,1,2,m);}
        else if(s.format.nChannels==2){float m[]={l,0,0,r};v->SetOutputMatrix(output,2,2,m);}
        if(FAILED(v->SubmitSourceBuffer(&b))||FAILED(v->Start())){v->DestroyVoice();return;}
        mix.push_back({v});played++;
    }
    void stop(){
        if(song){song->DestroyVoice();song=nullptr;}
        track.clear();frames.clear();
    }
    void music(string_view name,float gain){
        if(!enabled)return;
        const auto level=clamp(gain,0.f,1.f)*.70f;
        if(song&&name==track){song->SetVolume(level);return;}
        stop();
        auto it=p.files.find("Audio/"+string(name));if(it==p.files.end())return;
        auto a=it->second;
        drmp3_config c{};drmp3_uint64 n=0;
        auto raw=drmp3_open_memory_and_read_pcm_frames_s16(a.data(),a.size(),&c,&n,nullptr);
        if(!raw)return;
        frames.assign(raw,raw+c.channels*n);drmp3_free(raw,nullptr);
        WAVEFORMATEX f{1,WORD(c.channels),DWORD(c.sampleRate),DWORD(c.sampleRate*2*c.channels),WORD(2*c.channels),16,0};
        if(FAILED(device->CreateSourceVoice(&song,&f)))return;
        XAUDIO2_BUFFER b{};b.AudioBytes=UINT32(frames.size()*2);b.pAudioData=(const BYTE*)frames.data();
        b.LoopCount=XAUDIO2_LOOP_INFINITE;b.Flags=XAUDIO2_END_OF_STREAM;
        song->SetVolume(level);
        if(FAILED(song->SubmitSourceBuffer(&b))||FAILED(song->Start())){stop();return;}
        track=string(name);decoded++;
    }
    ~Sound(){
        stop();
        for(auto& a:mix)a.voice->DestroyVoice();
        if(output)output->DestroyVoice();
    }
};
