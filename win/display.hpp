#pragma once
#include "runtime.hpp"
class Display{
    struct Texture{ ComPtr<ID3D11ShaderResourceView> view; int w=0,h=0; };
    struct Batch{ID3D11ShaderResourceView* image; Blend blend; bool nearest; D3D11_RECT rect; UINT start,count;};
    Package &p;
    HWND window;
    ComPtr<ID3D11Device> d;
    ComPtr<ID3D11DeviceContext> c;
    ComPtr<IDXGISwapChain> swap;
    ComPtr<ID3D11RenderTargetView> target;
    ComPtr<ID3D11VertexShader> vs;
    ComPtr<ID3D11PixelShader> ps;
    ComPtr<ID3D11InputLayout> layout;
    ComPtr<ID3D11RasterizerState> raster;
    ComPtr<ID3D11SamplerState> sample[2];
    ComPtr<ID3D11BlendState> blend[4];
    ComPtr<ID3D11Buffer> vb;
    Texture white;
    std::unordered_map<string,Texture> textures;
    vector<MeshVertex> vertices;
    vector<Batch> queue;
    UINT capacity=0;
    float lw=0,lh=0;
    int cw=0,ch=0;
    static ComPtr<ID3DBlob> shader(const char* code,const char* kind){
        ComPtr<ID3DBlob> b,err;
        auto r=D3DCompile(code,strlen(code),nullptr,nullptr,nullptr,"main",kind,D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&b,&err);
        if(FAILED(r)&&err)throw runtime_error((const char*)err->GetBufferPointer());
        ensure(r,"D3DCompile");return b;
    }
    Texture upload(unsigned char* raw,int w,int h){
        D3D11_TEXTURE2D_DESC td{};td.Width=w;td.Height=h;td.MipLevels=1;td.ArraySize=1;
        td.Format=DXGI_FORMAT_R8G8B8A8_UNORM;td.SampleDesc.Count=1;td.Usage=D3D11_USAGE_IMMUTABLE;td.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA init{raw,UINT(w*4),0};ComPtr<ID3D11Texture2D> t;
        ensure(d->CreateTexture2D(&td,&init,&t),"CreateTexture2D");
        Texture v;v.w=w;v.h=h;
        ensure(d->CreateShaderResourceView(t.Get(),nullptr,&v.view),"Texture view");return v;
    }
    std::unordered_map<string,Texture> textCache;
    struct PrivateFont {
        HANDLE handle{};
        PrivateFont(){
            auto data=resource(204);DWORD count=0;
            handle=AddFontMemResourceEx((void*)data.data(),DWORD(data.size()),nullptr,&count);
        }
        ~PrivateFont(){if(handle)RemoveFontMemResourceEx(handle);}
    } face;
    Texture displayType(const string& utf8){
        auto line=widen(string_view(utf8).substr(2));
        static const auto font=resource(203);
        const int k=5,h=14*k;
        auto pitch=[](wchar_t c){return c<128?7:13;};
        int w=0;for(auto ch:line)w+=pitch(ch)*k;
        w=clamp(w,1,4080);
        vector<unsigned char> px(size_t(w)*h*4,255);
        for(int i=0;i<w*h;i++)px[i*4+3]=0;
        int pen=0;
        for(auto ch:line){
            int base=int(ch)*24;
            if(base+24>int(font.size()))continue;
            // Condensed, squared terminals with a one-pixel chamfer on outside corners.
            auto dot=[&](int x,int y){return y>=0&&y<12&&x>=0&&x<12&&(word16(font.data()+base+2*y)&(0x8000>>x));};
            for(int y=0;y<12;y++)for(int x=0;x<12;x++)if(dot(x,y)){
                const int originX=pen+k+x*k,originY=k+y*k;
                for(int i=-1;i<k+1;i++)for(int j=-1;j<k+1;j++){
                    int a=originX+j,b=originY+i;
                    if(a<0||a>=w||b<0||b>=h)continue;
                    bool edge=(j==-1&&!dot(x-1,y))||(j==k&&!dot(x+1,y));
                    bool end=(i==-1&&!dot(x,y-1))||(i==k&&!dot(x,y+1));
                    if(edge&&end)continue;
                    auto& value=px[(b*w+a)*4+3];
                    value=max(value,(unsigned char)(edge?175:end?126:255));
                }
            }
            pen+=pitch(ch)*k;
        }
        return upload(px.data(),w,h);
    }
    Texture rasterLabel(const string& name){
        if(name.size()>2&&name[1]=='^')return displayType(name);
        // A literal name can start with the headline marker or match a UI label.
        const auto line=widen(string_view(name).substr(name.starts_with("@\x01")?2:1));
        HDC dc=CreateCompatibleDC(nullptr);
        HFONT font=CreateFontW(-36,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,face.handle?L"Glow Sans SC Condensed":L"SimHei");
        auto oldFont=SelectObject(dc,font);SIZE sz{};
        GetTextExtentPoint32W(dc,line.c_str(),int(line.size()),&sz);
        int w=std::clamp<int>(int(sz.cx+2),1,4096),h=49;
        BITMAPINFO b{};b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        b.bmiHeader.biWidth=w;b.bmiHeader.biHeight=-h;b.bmiHeader.biPlanes=1;
        b.bmiHeader.biBitCount=32;b.bmiHeader.biCompression=BI_RGB;
        void* pixels=nullptr;auto bmp=CreateDIBSection(dc,&b,DIB_RGB_COLORS,&pixels,nullptr,0);
        if(!bmp||!pixels){DeleteDC(dc);DeleteObject(font);throw runtime_error("Text bitmap");}
        auto old=SelectObject(dc,bmp);
        memset(pixels,0,size_t(w)*h*4);
        SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(255,255,255));
        RECT bounds{0,0,w,h};
        DrawTextW(dc,line.data(),int(line.size()),&bounds,DT_NOPREFIX|DT_VCENTER|DT_SINGLELINE|DT_CENTER);
        GdiFlush();
        auto data=static_cast<unsigned char*>(pixels);
        for(int i=0;i<w*h;i++){auto p=data+i*4;p[3]=p[1];p[0]=p[1]=p[2]=255;}
        auto t=upload(data,w,h);
        SelectObject(dc,old);SelectObject(dc,oldFont);DeleteObject(bmp);DeleteObject(font);DeleteDC(dc);return t;
    }
    Texture& texture(const string& name,bool pre){
        if(name.empty())return white;
        if(name.front()=='@'){
            auto i=textCache.find(name);if(i!=textCache.end())return i->second;
            return textCache.emplace(name,rasterLabel(name)).first->second;
        }
        auto k=name+(pre?"#1":"#0");
        if(auto i=textures.find(k);i!=textures.end())return i->second;
        auto b=p.get(Package::path(name));int w,h,n;
        auto pixels=std::unique_ptr<unsigned char,decltype(&stbi_image_free)>(stbi_load_from_memory(b.data(),int(b.size()),&w,&h,&n,4),stbi_image_free);
        if(!pixels)throw runtime_error("Cannot decode "+name+" : "+stbi_failure_reason());
        if(pre)for(auto a=pixels.get(),end=a+size_t(w)*h*4;a<end;a+=4)
            for(int j=0;j<3;++j)a[j]=uint8_t((unsigned(a[j])*a[3]+127)/255);
        return textures.emplace(k,upload(pixels.get(),w,h)).first->second;
    }
    void batch(const Texture& tex,Blend b,bool nearFilter,const std::optional<Rect>& clip,std::span<const MeshVertex> data){
        if(data.size()<3)return;
        auto sx=[this](float v){return LONG(left+std::lround(clamp(v/lw,0.f,1.f)*width));};
        auto sy=[this](float v){return LONG(top+std::lround(clamp(v/lh,0.f,1.f)*height));};
        D3D11_RECT rect{left,top,left+width,top+height};
        if(clip)rect={sx(clip->x),sy(clip->y),sx(clip->x+clip->width),sy(clip->y+clip->height)};
        if(rect.left>=rect.right||rect.top>=rect.bottom)return;
        auto start=UINT(vertices.size());
        for(auto v:data){
            v.position.x=2.f*v.position.x/lw-1.f;v.position.y=1.f-2.f*v.position.y/lh;
            if(b==Blend::premultipliedAlpha){v.color.r*=v.color.a;v.color.g*=v.color.a;v.color.b*=v.color.a;}
            vertices.push_back(v);
        }
        queue.push_back({tex.view.Get(),b,nearFilter,rect,start,UINT(data.size())});
    }
    void sprite(const Sprite& s){
        auto r=s.destination;
        if(s.clip&&s.rotationDegrees==0.f&&(r.y+r.height<=s.clip->y||r.y>=s.clip->y+s.clip->height))return;
        if(lw>320.1f && s.sourcePx && (s.image=="Title.jpg"||s.image=="iPon_SelSlot_BG@2x.jpg"||s.image=="iPon_SelStage_Fore@2x.png")){
            if(s.sourcePx->width<=1.2f)return;
            if(s.image=="Title.jpg"&&r.width==320.f&&r.height==480.f){
                // Use the full cover as a single texture on 3:4 displays.
                r={0,r.y+(480.f-1.5f*lw)*.5f,lw,1.5f*lw};
            }else if(r.width==320.f&&s.sourcePx->width>=639){
                // Keep the slot labels centred at 1:1; use the outer cabinet panels to fill the extra width.
                float edge=(lw-256)/2;Sprite slab=s;
                slab.sourcePx->width=64;slab.destination.x=0;slab.destination.width=edge;sprite(slab);
                slab.sourcePx->x=576;slab.destination.x=lw-edge;sprite(slab);
                slab.sourcePx->x=64;slab.sourcePx->width=512;slab.destination.x=edge;slab.destination.width=256;sprite(slab);
                return;
            }
        }
        if(!std::isfinite(r.x+r.y+r.width+r.height)||r.width==0||r.height==0)return;
        auto& t=texture(s.image,s.blend==Blend::premultipliedAlpha);
        auto src=s.sourcePx.value_or(Rect{0,0,float(t.w),float(t.h)});
        float a=src.x/t.w,b=(src.x+src.width)/t.w,h=src.y/t.h,k=(src.y+src.height)/t.h;
        if(s.flipX)std::swap(a,b);if(s.flipY)std::swap(h,k);
        MeshVertex v[]={{{0,0},{a,h},s.color},{{r.width,0},{b,h},s.color},{{0,r.height},{a,k},s.color},{{r.width,r.height},{b,k},s.color}};
        float x=r.width*s.pivot.x,y=r.height*s.pivot.y,rad=s.rotationDegrees*0.01745329252f;
        float sn=std::sin(rad),cs=std::cos(rad);
        for(auto& u:v){float dx=u.position.x-x,dy=u.position.y-y;u.position={r.x+x+dx*cs-dy*sn,r.y+y+dy*cs+dx*sn};}
        batch(t,s.blend,s.nearest,s.clip,v);
    }
    void mesh(const TextureMesh& m){
        auto& t=texture(m.image,m.blend==Blend::premultipliedAlpha);
        batch(t,m.blend,false,{},m.vertices);
    }
public:
    int left=0,top=0,width=0,height=0;
    bool software=false;
    Display(HWND hwnd,Package& pack,bool warp=false):p(pack),window(hwnd){
        DXGI_SWAP_CHAIN_DESC sd{};sd.BufferCount=2;sd.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        sd.SampleDesc.Count=1;sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sd.OutputWindow=hwnd;sd.Windowed=TRUE;
        sd.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;sd.BufferDesc.Width=16;sd.BufferDesc.Height=16;
        auto make=[&](D3D_DRIVER_TYPE driver){
            D3D_FEATURE_LEVEL fls[]={D3D_FEATURE_LEVEL_11_0,D3D_FEATURE_LEVEL_10_1,D3D_FEATURE_LEVEL_10_0};
            return D3D11CreateDeviceAndSwapChain(nullptr,driver,nullptr,0,fls,3,D3D11_SDK_VERSION,&sd,swap.ReleaseAndGetAddressOf(),d.ReleaseAndGetAddressOf(),nullptr,c.ReleaseAndGetAddressOf());
        };
        if(warp||FAILED(make(D3D_DRIVER_TYPE_HARDWARE))){software=true;ensure(make(D3D_DRIVER_TYPE_WARP),"D3D11 WARP");}
        ComPtr<IDXGIFactory> factory;
        if(SUCCEEDED(swap->GetParent(IID_PPV_ARGS(&factory))))factory->MakeWindowAssociation(hwnd,DXGI_MWA_NO_ALT_ENTER);
        auto sv=shader("struct V{float4 pos:SV_POSITION;float2 uv:TEXCOORD;float4 tint:COLOR;};V main(float2 p:POSITION,float2 uv:TEXCOORD,float4 tint:COLOR){V v;v.pos=float4(p,0,1);v.uv=uv;v.tint=tint;return v;}","vs_4_0");
        auto sp=shader("Texture2D img:register(t0);SamplerState samp:register(s0);float4 main(float4 p:SV_POSITION,float2 uv:TEXCOORD,float4 tint:COLOR):SV_TARGET{return img.Sample(samp,uv)*tint;}","ps_4_0");
        ensure(d->CreateVertexShader(sv->GetBufferPointer(),sv->GetBufferSize(),nullptr,&vs),"Vertex shader");
        ensure(d->CreatePixelShader(sp->GetBufferPointer(),sp->GetBufferSize(),nullptr,&ps),"Pixel shader");
        D3D11_INPUT_ELEMENT_DESC elem[]={
            {"POSITION",0,DXGI_FORMAT_R32G32_FLOAT,0,offsetof(MeshVertex,position),D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,offsetof(MeshVertex,uv),D3D11_INPUT_PER_VERTEX_DATA,0},
            {"COLOR",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,offsetof(MeshVertex,color),D3D11_INPUT_PER_VERTEX_DATA,0}};
        ensure(d->CreateInputLayout(elem,3,sv->GetBufferPointer(),sv->GetBufferSize(),&layout),"Input layout");
        D3D11_RASTERIZER_DESC rd{};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;rd.ScissorEnable=TRUE;rd.DepthClipEnable=TRUE;
        ensure(d->CreateRasterizerState(&rd,&raster),"Rasterizer");
        for(int i=0;i<2;i++){
            D3D11_SAMPLER_DESC ss{};ss.Filter=i?D3D11_FILTER_MIN_MAG_MIP_POINT:D3D11_FILTER_MIN_MAG_MIP_LINEAR;
            ss.AddressU=ss.AddressV=ss.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;ss.MaxLOD=D3D11_FLOAT32_MAX;ss.MaxAnisotropy=1;ss.ComparisonFunc=D3D11_COMPARISON_NEVER;
            ensure(d->CreateSamplerState(&ss,&sample[i]),"Sampler");
        }
        for(int i=0;i<4;i++){
            D3D11_BLEND_DESC desc{};auto& b=desc.RenderTarget[0];b.BlendEnable=Blend(i)!=Blend::opaque;
            b.SrcBlend=Blend(i)==Blend::premultipliedAlpha?D3D11_BLEND_ONE:D3D11_BLEND_SRC_ALPHA;
            b.DestBlend=Blend(i)==Blend::additive?D3D11_BLEND_ONE:D3D11_BLEND_INV_SRC_ALPHA;b.BlendOp=D3D11_BLEND_OP_ADD;
            b.SrcBlendAlpha=D3D11_BLEND_ONE;b.DestBlendAlpha=D3D11_BLEND_INV_SRC_ALPHA;b.BlendOpAlpha=D3D11_BLEND_OP_ADD;
            b.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
            ensure(d->CreateBlendState(&desc,&blend[i]),"Blending");
        }
        unsigned char pixel[4]={255,255,255,255};white=upload(pixel,1,1);
    }
    void fit(const Frame& f){
        RECT rect{};GetClientRect(window,&rect);int w=max(1L,rect.right),h=max(1L,rect.bottom);
        lw=f.logicalWidth;lh=f.logicalHeight;
        float s=min(w/lw,h/lh);width=max(1,int(std::round(lw*s)));height=max(1,int(std::round(lh*s)));
        left=(w-width)/2;top=(h-height)/2;
        if(cw!=w||ch!=h){
            c->OMSetRenderTargets(0,nullptr,nullptr);target.Reset();
            ensure(swap->ResizeBuffers(0,w,h,DXGI_FORMAT_UNKNOWN,0),"Window resize");
            ComPtr<ID3D11Texture2D> buffer;ensure(swap->GetBuffer(0,IID_PPV_ARGS(&buffer)),"Swap chain");
            ensure(d->CreateRenderTargetView(buffer.Get(),nullptr,&target),"Render target");cw=w;ch=h;
        }
    }
    void draw(const Frame& f){
        fit(f);
        vertices.clear();queue.clear();if(textCache.size()>420)textCache.clear();
        vector<const TextureMesh*> ordered;
        for(auto& m:f.meshes)ordered.push_back(&m);
        std::stable_sort(ordered.begin(),ordered.end(),[](auto a,auto b){return a->beforeSpriteIndex<b->beforeSpriteIndex;});
        auto it=ordered.begin();
        for(size_t i=0;i<f.sprites.size();i++){
            while(it!=ordered.end()&&(*it)->beforeSpriteIndex<=i)mesh(**it++);
            sprite(f.sprites[i]);
        }
        while(it!=ordered.end())mesh(**it++);
        float black[]={.012f,.018f,.022f,1};
        c->OMSetRenderTargets(1,target.GetAddressOf(),nullptr);c->ClearRenderTargetView(target.Get(),black);
        D3D11_VIEWPORT vp{float(left),float(top),float(width),float(height),0,1};c->RSSetViewports(1,&vp);
        c->RSSetState(raster.Get());c->IASetInputLayout(layout.Get());c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
        c->VSSetShader(vs.Get(),nullptr,0);c->PSSetShader(ps.Get(),nullptr,0);
        if(vertices.empty())return;
        if(vertices.size()>capacity){
            capacity=UINT(vertices.size()*2+2048);
            D3D11_BUFFER_DESC bd{};bd.ByteWidth=capacity*sizeof(MeshVertex);bd.Usage=D3D11_USAGE_DYNAMIC;
            bd.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;bd.BindFlags=D3D11_BIND_VERTEX_BUFFER;
            ensure(d->CreateBuffer(&bd,nullptr,vb.ReleaseAndGetAddressOf()),"Vertex buffer");
        }
        D3D11_MAPPED_SUBRESOURCE mem{};ensure(c->Map(vb.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&mem),"Upload frame");
        memcpy(mem.pData,vertices.data(),vertices.size()*sizeof(MeshVertex));c->Unmap(vb.Get(),0);
        UINT stride=sizeof(MeshVertex),offset=0;c->IASetVertexBuffers(0,1,vb.GetAddressOf(),&stride,&offset);
        const Batch* last=nullptr;
        for(auto& b:queue){
            if(!last||last->image!=b.image)c->PSSetShaderResources(0,1,&b.image);
            if(!last||last->nearest!=b.nearest)c->PSSetSamplers(0,1,sample[b.nearest].GetAddressOf());
            if(!last||last->blend!=b.blend)c->OMSetBlendState(blend[int(b.blend)].Get(),nullptr,0xffffffff);
            if(!last||memcmp(&last->rect,&b.rect,sizeof b.rect))c->RSSetScissorRects(1,&b.rect);
            c->Draw(b.count,b.start);last=&b;
        }
    }
    bool present(){
        HRESULT h=swap->Present(1,0);
        if(h==DXGI_ERROR_DEVICE_REMOVED||h==DXGI_ERROR_DEVICE_RESET)return false;
        ensure(h,"Display");return true;
    }
#ifdef MD_REGRESSION
    bool embeddedFontLoaded()const{return face.handle!=nullptr;}
    void capture(const string& file){
        ComPtr<ID3D11Texture2D> b,t;ensure(swap->GetBuffer(0,IID_PPV_ARGS(&b)),"Screenshot");
        D3D11_TEXTURE2D_DESC desc{};b->GetDesc(&desc);desc.Usage=D3D11_USAGE_STAGING;desc.BindFlags=0;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;desc.MiscFlags=0;
        ensure(d->CreateTexture2D(&desc,nullptr,&t),"Screenshot staging");c->CopyResource(t.Get(),b.Get());
        D3D11_MAPPED_SUBRESOURCE m{};ensure(c->Map(t.Get(),0,D3D11_MAP_READ,0,&m),"Screenshot pixels");
        std::ofstream f(file+".ppm",std::ios::binary);f<<"P6\n"<<width<<" "<<height<<"\n255\n";
        for(int y=0;y<height;y++){
            auto r=(const char*)m.pData+m.RowPitch*(y+top)+4*left;
            for(int x=0;x<width;x++)f.write(r+4*x,3);
        }
        c->Unmap(t.Get(),0);
    }
#endif
};

