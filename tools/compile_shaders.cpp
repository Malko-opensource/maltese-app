#include <windows.h>
#include <d3dcompiler.h>
#include <cstdio>
#include <cstdlib>

void shader(const char* func,const char* version,int id){
    ID3DBlob *bin=nullptr,*errors=nullptr;
    HRESULT hr=D3DCompileFromFile(L"src/plush.hlsl",nullptr,nullptr,func,version,D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&bin,&errors);
    if(errors){
        fwrite(errors->GetBufferPointer(),1,errors->GetBufferSize(),stderr);
        errors->Release();
    }
    if(FAILED(hr)){fprintf(stderr,"Can't compile %s (%08lx)\n",func,hr);exit(1);}
    char out[50];snprintf(out,50,"build/%d.cso",id);
    FILE* f=fopen(out,"wb");
    if(!f)exit(2);
    fwrite(bin->GetBufferPointer(),1,bin->GetBufferSize(),f);
    fclose(f);
    bin->Release();
}
int main(){
    shader("skin","vs_4_0",201);
    shader("base","vs_4_0",202);
    shader("shade","ps_4_0",203);
    shader("ground","ps_4_0",204);
    shader("dreams","ps_4_0",205);
    shader("strand","vs_4_0",206);
}

