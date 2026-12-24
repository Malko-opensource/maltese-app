#include "graphics.hpp"
#include "coat.hpp"
#include <d3d11.h>
#include <wincodec.h>

namespace pups {
void Image::png(const wchar_t* name)const{
    ComPtr<IWICImagingFactory> factory;
    check(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)),"WIC");
    ComPtr<IWICStream> s;
    ComPtr<IWICBitmapEncoder> e;
    ComPtr<IWICBitmapFrameEncode> frame;
    check(factory->CreateStream(&s),"PNG stream");
    check(s->InitializeFromFilename(name,GENERIC_WRITE),"PNG file");
    check(factory->CreateEncoder(GUID_ContainerFormatPng,nullptr,&e),"PNG encoder");
    check(e->Initialize(s.Get(),WICBitmapEncoderNoCache),"PNG init");
    check(e->CreateNewFrame(&frame,nullptr),"PNG frame");
    check(frame->Initialize(nullptr),"PNG frame init");
    check(frame->SetSize(w,h),"PNG dimensions");
    WICPixelFormatGUID format=GUID_WICPixelFormat32bppBGRA;
    check(frame->SetPixelFormat(&format),"PNG format");
    std::vector<unsigned char> temp(w*h*4);
    for(int i=0;i<w*h;++i){
        unsigned a=pixels[i]>>24;
        for(int j=0;j<3;++j)
            temp[i*4+j]=a?min(255u,(((pixels[i]>>(j*8))&255)*255+a/2)/a):0;
        temp[i*4+3]=a;
    }
    check(frame->WritePixels(h,w*4,UINT(temp.size()),temp.data()),"PNG pixels");
    check(frame->Commit(),"PNG frame end");
    check(e->Commit(),"PNG end");
}

struct Constants {
    Xform bones[MaxBones],standing[MaxBones];
    F4 occ[14];
    F4 view,info,fx,focus,expression,gesture,shape,mood,detail;
};
static_assert(sizeof(Constants)==16*(6*MaxBones+23));
using Device=ID3D11Device;
struct Surface {
    ComPtr<ID3D11Texture2D> color,depth,resolve,cpu;
    ComPtr<ID3D11RenderTargetView> target;
    ComPtr<ID3D11DepthStencilView> ds;
    int w=0,h=0;
};
struct Graphics::Impl {
    ComPtr<Device> device;
    ComPtr<ID3D11DeviceContext> ctx;
    ComPtr<ID3D11Buffer> cb,vert[MeshCount],idx[MeshCount];
    UINT num[MeshCount]{};
    ComPtr<ID3D11Buffer> hair[2],standingFur[2];
    UINT fibres[2]{};
    ComPtr<ID3D11InputLayout> input,roots;
    ComPtr<ID3D11VertexShader> vs,quad,tufts;
    ComPtr<ID3D11PixelShader> ps,shadow,dreams;
    ComPtr<ID3D11RasterizerState> raster;
    ComPtr<ID3D11DepthStencilState> testing,off;
    ComPtr<ID3D11BlendState> blend;
    Surface actors,ball;
    UINT msaa=1;
    static constexpr DXGI_FORMAT pixel=DXGI_FORMAT_B8G8R8A8_UNORM;
    HRESULT deviceFor(D3D_DRIVER_TYPE driver){
        D3D_FEATURE_LEVEL ok[]={D3D_FEATURE_LEVEL_11_1,D3D_FEATURE_LEVEL_11_0,D3D_FEATURE_LEVEL_10_1,D3D_FEATURE_LEVEL_10_0};
        return D3D11CreateDevice(nullptr,driver,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT|D3D11_CREATE_DEVICE_SINGLETHREADED,
             ok,4,D3D11_SDK_VERSION,&device,nullptr,&ctx);
    }
    void shaders(){
        Bytes v=resource(201),q=resource(202),p=resource(203),s=resource(204),d=resource(205);
        check(device->CreateVertexShader(v.data,v.size,nullptr,&vs),"Skinning");
        check(device->CreateVertexShader(q.data,q.size,nullptr,&quad),"Quad");
        check(device->CreatePixelShader(p.data,p.size,nullptr,&ps),"Lighting");
        check(device->CreatePixelShader(s.data,s.size,nullptr,&shadow),"Shadows");
        check(device->CreatePixelShader(d.data,d.size,nullptr,&dreams),"Details");
        D3D11_INPUT_ELEMENT_DESC fields[]={
            {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"COLOR",0,DXGI_FORMAT_R8G8B8A8_UNORM,0,24,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"BLENDINDICES",0,DXGI_FORMAT_R8G8B8A8_UINT,0,28,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"BLENDWEIGHT",0,DXGI_FORMAT_R8G8B8A8_UNORM,0,32,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"POSITION",1,DXGI_FORMAT_R32G32B32_FLOAT,1,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"NORMAL",1,DXGI_FORMAT_R32G32B32_FLOAT,1,12,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"BLENDINDICES",1,DXGI_FORMAT_R8G8B8A8_UINT,1,28,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"BLENDWEIGHT",1,DXGI_FORMAT_R8G8B8A8_UNORM,1,32,D3D11_INPUT_PER_VERTEX_DATA,0}
        };
        check(device->CreateInputLayout(fields,9,v.data,v.size,&input),"Vertex layout");
        auto groom=resource(206);
        check(device->CreateVertexShader(groom.data,groom.size,nullptr,&tufts),"Fur");
        for(auto& field:fields){
            field.InputSlotClass=D3D11_INPUT_PER_INSTANCE_DATA;
            field.InstanceDataStepRate=1;
        }
        check(device->CreateInputLayout(fields,9,groom.data,groom.size,&roots),"Fur layout");
    }
    void geometry(const Model& m,bool detail){
        auto buffer=[&](const void* data,size_t length,UINT type,ID3D11Buffer** obj){
            D3D11_BUFFER_DESC desc{};
            desc.ByteWidth=(UINT)length;desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=type;
            D3D11_SUBRESOURCE_DATA source{data,0,0};
            check(device->CreateBuffer(&desc,&source,obj),"Geometry");
        };
        for(int i=0;i<MeshCount;i++){
            auto& s=m.mesh[i];
            num[i]=(UINT)s.indices.size();
            if(i<2&&detail){
                std::vector<Vertex> pair;
                auto fibre=groom(s,i,m.mesh[i+StandingMesh],pair);
                buffer(pair.data(),pair.size()*sizeof(Vertex),D3D11_BIND_VERTEX_BUFFER,&standingFur[i]);
                buffer(fibre.data(),fibre.size()*sizeof(Vertex),D3D11_BIND_VERTEX_BUFFER,&hair[i]);
                fibres[i]=UINT(fibre.size());
            }
            buffer(s.vertices.data(),s.vertices.size()*sizeof(Vertex),D3D11_BIND_VERTEX_BUFFER,&vert[i]);
            buffer(s.indices.data(),s.indices.size()*4,D3D11_BIND_INDEX_BUFFER,&idx[i]);
        }
        D3D11_BUFFER_DESC desc{};
        desc.ByteWidth=sizeof(Constants);desc.Usage=D3D11_USAGE_DEFAULT;desc.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
        check(device->CreateBuffer(&desc,nullptr,&cb),"Rig constants");
    }


    void setup(bool software){
        for(UINT samples: {4u,2u}){
            UINT c=0,z=0;
            device->CheckMultisampleQualityLevels(pixel,samples,&c);
            device->CheckMultisampleQualityLevels(DXGI_FORMAT_D24_UNORM_S8_UINT,samples,&z);
            if(c&&z){msaa=software?2:samples;break;}
        }
        D3D11_BLEND_DESC mix{};
        auto& b=mix.RenderTarget[0];
        b.BlendEnable=TRUE;
        b.SrcBlend=b.SrcBlendAlpha=D3D11_BLEND_ONE;
        b.DestBlend=b.DestBlendAlpha=D3D11_BLEND_INV_SRC_ALPHA;
        b.BlendOp=b.BlendOpAlpha=D3D11_BLEND_OP_ADD;
        b.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
        check(device->CreateBlendState(&mix,&blend),"Compositing");
        D3D11_DEPTH_STENCIL_DESC z{};
        z.DepthEnable=true;z.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ALL;z.DepthFunc=D3D11_COMPARISON_LESS;
        check(device->CreateDepthStencilState(&z,&testing),"Depth");
        z.DepthEnable=false;z.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;
        check(device->CreateDepthStencilState(&z,&off),"Overlay");
        D3D11_RASTERIZER_DESC rs{};
        rs.CullMode=D3D11_CULL_NONE;rs.FillMode=D3D11_FILL_SOLID;rs.DepthClipEnable=true;rs.MultisampleEnable=msaa>1;
        check(device->CreateRasterizerState(&rs,&raster),"Rasterizer");
        ctx->RSSetState(raster.Get());
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ctx->VSSetConstantBuffers(0,1,cb.GetAddressOf());
        ctx->PSSetConstantBuffers(0,1,cb.GetAddressOf());
        ctx->OMSetBlendState(blend.Get(),nullptr,0xffffffffu);
    }
    void resize(Surface& s,const Frame& f){
        if(s.w>=f.width && s.h>=f.height && f.width*2>s.w && (f.height*2>s.h||&s==&ball))return;
        ctx->OMSetRenderTargets(0,nullptr,nullptr);
        s=Surface{};
        s.w=((f.width+31)/32)*32;
        s.h=&s==&ball?max(int(ceilf(3.55f*f.unit)),f.height):((f.height+31)/32)*32;
        D3D11_TEXTURE2D_DESC d{};
        d.Width=s.w;d.Height=s.h;d.ArraySize=d.MipLevels=1;
        d.SampleDesc.Count=msaa;d.Format=pixel;
        d.BindFlags=D3D11_BIND_RENDER_TARGET;
        check(device->CreateTexture2D(&d,nullptr,&s.color),"Color target");
        check(device->CreateRenderTargetView(s.color.Get(),nullptr,&s.target),"Color view");
        d.Format=DXGI_FORMAT_D24_UNORM_S8_UINT;d.BindFlags=D3D11_BIND_DEPTH_STENCIL;
        check(device->CreateTexture2D(&d,nullptr,&s.depth),"Depth target");
        check(device->CreateDepthStencilView(s.depth.Get(),nullptr,&s.ds),"Depth view");
        d.SampleDesc.Count=1;d.Format=pixel;d.BindFlags=0;
        if(msaa>1)check(device->CreateTexture2D(&d,nullptr,&s.resolve),"Resolve");
        d.Usage=D3D11_USAGE_STAGING;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        check(device->CreateTexture2D(&d,nullptr,&s.cpu),"Readback");
    }
    void begin(Surface& s,Constants& c,const Frame& f){
        resize(s,f);
        c.view={2*f.unit/f.width,2*f.unit/f.height,2*f.ox/f.width-1,1-2*f.oy/f.height};
        D3D11_VIEWPORT vp{0,0,float(f.width),float(f.height),0,1};
        ctx->RSSetViewports(1,&vp);
        ctx->OMSetRenderTargets(1,s.target.GetAddressOf(),s.ds.Get());
        const float zero[4]={};
        ctx->ClearRenderTargetView(s.target.Get(),zero);
        ctx->ClearDepthStencilView(s.ds.Get(),D3D11_CLEAR_DEPTH,1,0);
    }
    void flat(const Constants& c,ID3D11PixelShader* shader){
        ctx->UpdateSubresource(cb.Get(),0,nullptr,&c,0,0);
        ctx->OMSetDepthStencilState(off.Get(),0);
        ctx->IASetInputLayout(nullptr);
        ctx->VSSetShader(quad.Get(),nullptr,0);
        ctx->PSSetShader(shader,nullptr,0);
        ctx->Draw(3,0);
    }
    void solid(const Constants& c,int mesh){
        ctx->UpdateSubresource(cb.Get(),0,nullptr,&c,0,0);
        ctx->OMSetDepthStencilState(testing.Get(),0);
        ctx->IASetInputLayout(input.Get());
        UINT stride=sizeof(Vertex),offset=0;
        ctx->IASetVertexBuffers(0,1,vert[mesh].GetAddressOf(),&stride,&offset);
        ctx->IASetVertexBuffers(1,1,vert[mesh<2?mesh+StandingMesh:mesh].GetAddressOf(),&stride,&offset);
        ctx->IASetIndexBuffer(idx[mesh].Get(),DXGI_FORMAT_R32_UINT,0);
        ctx->VSSetShader(vs.Get(),nullptr,0);
        ctx->PSSetShader(ps.Get(),nullptr,0);
        ctx->DrawIndexed(num[mesh],0,0);
        if(mesh<2&&fibres[mesh]){
            ctx->IASetInputLayout(roots.Get());
            ctx->IASetVertexBuffers(0,1,hair[mesh].GetAddressOf(),&stride,&offset);
            ctx->IASetVertexBuffers(1,1,standingFur[mesh].GetAddressOf(),&stride,&offset);
            ctx->VSSetShader(tufts.Get(),nullptr,0);
            float u=1/c.gesture.w;
            float density=mix(.235f,1.f,step(44.f,180.f,u));
            ctx->DrawInstanced(3,UINT(fibres[mesh]*density),0,0);
        }
    }
    void read(Surface& s,const Frame& f,Image& dst){
        ctx->OMSetRenderTargets(0,nullptr,nullptr);
        if(msaa>1)ctx->ResolveSubresource(s.resolve.Get(),0,s.color.Get(),0,pixel);
        D3D11_BOX b{0,0,0,UINT(f.width),UINT(f.height),1};
        ctx->CopySubresourceRegion(s.cpu.Get(),0,0,0,0,(msaa>1?s.resolve:s.color).Get(),0,&b);
        D3D11_MAPPED_SUBRESOURCE pixels{};
        dst.reset(f.width,f.height);
        check(ctx->Map(s.cpu.Get(),0,D3D11_MAP_READ,0,&pixels),"Desktop pixels");
        for(int k=0;k<dst.h;k++)memcpy(&dst.at(0,k),static_cast<const uint8_t*>(pixels.pData)+pixels.RowPitch*k,4*dst.w);
        ctx->Unmap(s.cpu.Get(),0);
    }
};

Graphics::Graphics(const Model& m,bool forceSoftware):p(new Impl()){
    if(forceSoftware||FAILED(p->deviceFor(D3D_DRIVER_TYPE_HARDWARE))){
        check(p->deviceFor(D3D_DRIVER_TYPE_WARP),"Direct3D 11");
        software=true;
    }
    p->shaders();
    p->geometry(m,!software);
    p->setup(software);
    samples=p->msaa;
}
Graphics::~Graphics()=default;
void Graphics::draw(Image& dest,const Frame& f,const Motion& m,const Pose& pose,bool separateBall){
    Constants c{};
    for(int j=0;j<JointCount;j++)c.bones[j]=Xform(pose.joint[j]);
    c.shape.x=pose.form;
    if(pose.form>0)for(int j=0;j<JointCount;j++)c.standing[j]=Xform(pose.second[j]);
    for(int j=0;j<14;j++)c.occ[j]=vec4(pose.occ[j],pose.radius[j]);
    c.info={cosElev,sinElev,(float)m.id,m.clock};
    c.mood={m.wink,m.worry,m.sulk,m.squeeze};
    c.detail={m.yawn,m.lick,m.shine,0};
    c.fx={m.asleep,m.heart,m.glow,1-m.dangle};
    c.focus={pose.head.x,projectUp(pose.head),max(m.doze,m.asleep),m.air};
    float jaw=mix(m.smile,1.f,m.pant);
    c.expression={max(m.blink,m.asleep),jaw*(1-m.asleep)*(1-m.ball),m.happy,max(m.surprise,m.voice)};
    c.gesture={m.gaze,m.blush,.5f+.5f*sinf(m.clock*10.f)+2.1f*m.pant,1/f.unit};
    p->begin(p->actors,c,f);
    if(c.fx.w>.01f)p->flat(c,p->shadow.Get());
    p->solid(c,m.id);
    c.shape.x=0;
    if(m.headwear>=2&&m.headwear<=5)p->solid(c,2+m.headwear);
    if(m.neckwear>=1&&m.neckwear<=3)p->solid(c,7+m.neckwear);
    if(m.meal>.014f){
        Vec place{1.49f*sinf(m.yaw),-1.49f*cosf(m.yaw),0};
        Mat dish=Mat::move(place)*Mat::Rz(m.yaw*.24f)*Mat::scale(1.16f*m.meal);
        Mat lower=Mat::move(Z*(.071f*(1-m.food)))*Mat::scale(.67f+.33f*m.food,.67f+.33f*m.food,step(0,.796f,m.food));
        Constants bowl=c;
        bowl.bones[Hip]=Xform(dish);
        bowl.bones[Chest]=Xform(dish*lower*Mat::scale(m.sip>.5f||m.food<.026f?0.f:1.f));
        p->solid(bowl,15);
        if(m.sip>.5f){
            float ripple=.036f*cosf(m.clock*12.f);
            bowl.bones[Hip]=Xform(dish*Mat::move(-Z*(.135f*(1-m.food)))*Mat::Ry(ripple));
            p->solid(bowl,16);
        }
    }
    if(m.ball>.01f&&!separateBall){
        c.info.z=2;
        c.bones[0]=Xform(Mat::move(pose.ball)*Mat::Rz(m.yaw)*Mat::Rx(.54f)*Mat::scale(.747f*m.ball));
        p->solid(c,2);
    }
    if(m.heart>0 && m.heart<1){
        c.info.z=3;
        float t=m.heart;
        float amp=.207f*gate(t,0,.22f,.68f,1)*(1+.12f*sinf(t*tau*2));
        Vec h=pose.head+Vec{.48f+.119f*sinf(t*tau),-.44f,.67f+.239f*m.hat+.534f*t};
        c.bones[0]=Xform(Mat::move(h)*Mat::Rx(-.22f)*Mat::Ry(.21f*sinf(t*tau))*Mat::Rz(.27f)*Mat::scale(amp));
        p->solid(c,3);
    }
    if(m.asleep>.04f||m.glow>.01f)p->flat(c,p->dreams.Get());
    p->read(p->actors,f,dest);
}
void Graphics::toy(Image& dest,const Frame& f,float height,float rotation,float size,int kind,float flaps){
    Constants c{};
    c.info={cosElev,sinElev,2,0};
    c.fx.w=sat(size);
    c.occ[0]={0,0,height,.252f*size};
    c.bones[0]=Xform(Mat::move(Z*height)*Mat::Ry(rotation)*Mat::Rx(.54f)*Mat::scale(size));
    if(kind==11){
        c.bones[0]=Xform(Mat::move(Z*height)*Mat::Ry(rotation)*Mat::Rx(-.13f)*Mat::scale(size));
    }else if(kind==12){
        Mat base=Mat::move(Z*height)*Mat::Ry(rotation)*Mat::Rx(-.27f)*Mat::scale(size);
        c.bones[0]=Xform(base);
        c.bones[EarL]=Xform(base*Mat::Rz(-flaps));c.bones[EarR]=Xform(base*Mat::Rz(flaps));
        c.fx.w*=.39f;
    }
    p->begin(p->ball,c,f);
    p->flat(c,p->shadow.Get());
    p->solid(c,kind);
    p->read(p->ball,f,dest);
}
}

