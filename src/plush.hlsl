// Dandelion. Linear Blender normals, soft area lighting and sphere visibility.
// Color output is premultiplied display RGB, as required by UpdateLayeredWindow.
cbuffer Studio : register(b0) {
    float4 bones[120];
    float4 standing[120];
    float4 occ[14];
    float4 view;    // clip ratio (x,y) and clip-space origin
    float4 info;    // cos/sin elevation, geometry type, time
    float4 fx;      // nap, heart progress, star glint, ground shadow
    float4 focus;   // screen placement of head, size, floor lift
    float4 expression; // blink, pant, smiling eyes, surprised mouth
    float4 gesture;    // glance, cheeks, tongue bob, inverse unit
    float4 shape,mood,detail;
};
struct VertexIn {
    float3 p : POSITION;
    float3 n : NORMAL;
    float4 tint : COLOR;
    uint4 joint : BLENDINDICES;
    float4 weight : BLENDWEIGHT;
    float3 secondPos : POSITION1;
    float3 secondN : NORMAL1;
    uint4 secondJoint : BLENDINDICES1;
    float4 secondWeight : BLENDWEIGHT1;
};
struct VertexOut {
    float4 pos : SV_POSITION;
    float3 p : TEXCOORD0;
    float3 n : TEXCOORD1;
    float3 local : TEXCOORD2;
    nointerpolation float layer : TEXCOORD3;
    float4 tint : COLOR0;
};
float2 proj(float3 v) { return float2(v.x,v.y*info.y+v.z*info.x); }
float2 screen(float2 pos) { return pos*view.xy+view.zw; }
VertexOut skin(VertexIn v, uint instance:SV_InstanceID) {
    uint4 j=v.joint*3;
    float4 a=bones[j.x]*v.weight.x + bones[j.y]*v.weight.y + bones[j.z]*v.weight.z + bones[j.w]*v.weight.w;
    float4 b=bones[j.x+1]*v.weight.x + bones[j.y+1]*v.weight.y + bones[j.z+1]*v.weight.z + bones[j.w+1]*v.weight.w;
    float4 c=bones[j.x+2]*v.weight.x + bones[j.y+2]*v.weight.y + bones[j.z+2]*v.weight.z + bones[j.w+2]*v.weight.w;
    float4 p=float4(v.p,1);
    float3 q=float3(dot(a,p),dot(b,p),dot(c,p));
    float3 n=float3(dot(a.xyz,v.n),dot(b.xyz,v.n),dot(c.xyz,v.n));
    [branch] if(shape.x>0){
        uint4 k=v.secondJoint*3;float4 w=v.secondWeight;
        float4 r=standing[k.x]*w.x+standing[k.y]*w.y+standing[k.z]*w.z+standing[k.w]*w.w;
        float4 s=standing[k.x+1]*w.x+standing[k.y+1]*w.y+standing[k.z+1]*w.z+standing[k.w+1]*w.w;
        float4 t=standing[k.x+2]*w.x+standing[k.y+2]*w.y+standing[k.z+2]*w.z+standing[k.w+2]*w.w;
        float4 u=float4(v.secondPos,1);
        float3 a1=float3(dot(r,u),dot(s,u),dot(t,u));
        float3 n1=float3(dot(r.xyz,v.secondN),dot(s.xyz,v.secondN),dot(t.xyz,v.secondN));
        q=lerp(q,a1,shape.x);
        n=lerp(n,n1,shape.x);
    }
    VertexOut o;
    o.layer=instance;
    float kind=round(v.tint.a*255);
    float fleece=kind==1||kind==8?.012:kind==2||kind==9?.008:0;
    if(instance!=0) q+=n*fleece*instance*.50*smoothstep(-.07,.19,q.z);
    o.pos=float4(screen(proj(q)),.5+.075*(q.y*info.x-q.z*info.y),1);
    o.p=q;
    o.n=n;
    o.local=v.p;
    o.tint=v.tint;
    return o;
}
float grain(float3 x) {
    x=frac(x*float3(.1031,.1030,.0973));
    x+=dot(x,x.yzx+33.33);
    return frac((x.x+x.y)*x.z);
}
// One continuous noise cell around each tuft. A second offset sample
// lengthens the fibres in the direction of the coat.
float tuft(float3 p) {
    float3 f=frac(p);
    f=f*f*(3-2*f);
    float3 k=floor(p);
    float a=lerp(grain(k),grain(k+float3(1,0,0)),f.x);
    float b=lerp(grain(k+float3(0,1,0)),grain(k+float3(1,1,0)),f.x);
    float c=lerp(grain(k+float3(0,0,1)),grain(k+float3(1,0,1)),f.x);
    float d=lerp(grain(k+float3(0,1,1)),grain(k+1),f.x);
    return lerp(lerp(a,b,f.y),lerp(c,d,f.y),f.z);
}
float3 lightOcclusion(float3 p,float3 n,float3 l) {
    float ao=0,shadow=0;
    [unroll] for (int i=0;i<14;i++) {
        float3 delta=occ[i].xyz-p;
        float inv=rsqrt(max(.0001,dot(delta,delta)));
        float3 dir=delta*inv;
        float ratio=saturate(occ[i].w*inv);
        float g=saturate(dot(n,dir)+ratio*.61);
        ao+=g*ratio*ratio;
        shadow=max(shadow,ratio*g*smoothstep(.902-ratio*.69,1.11-ratio*.36,dot(dir,l)));
    }
    return float3(ao,shadow,0);
}
float oval(float2 p,float2 r) { return (length(p/r)-1)*min(r.x,r.y); }
float ink(float d, float aa) { return 1-smoothstep(-aa,aa,d); }
float3 paintFace(float3 coat,float2 uv,float aa,float light) {
    const float blink=expression.x,pant=expression.y,happy=expression.z,oh=expression.w;
    float x=abs(uv.x), y=uv.y;
    // All marks are signed distances on the cheek surface, including
    // the asymmetric lids, tongue and eyebrows. No face quads or eye meshes.
    float signX=uv.x<0?-1:1;
    float wink=saturate(mood.x*signX);
    float trouble=mood.y*(1-happy);
    float pout=mood.z*(1-happy);
    float shut=mood.w;
    float yawn=detail.x;
    float lick=detail.y;
    float bright=detail.z*(1-blink)*(1-happy)*(1-wink)*(1-shut);
    float close=max(max(blink,happy),wink);
    float ex=abs(uv.x-.021*gesture.x)-.231;
    float a=clamp(ex,-.053*close,.053*close);
    float arc=(.023-.052*max(happy,wink))*a*a/(.053*.053);
    float eye=length(float2(ex-a,y-.075+.009*happy+arc))-
              (.049-.028*close+.016*bright+.006*trouble);
    float sleepy=saturate(max(focus.z,fx.x)*(1-happy));
    eye=lerp(eye,oval(float2(ex,y-.08),float2(.057,.026)),sleepy);
    float squint=length(float2(ex-clamp(ex,-.044,.044),y-.081+.26*ex))-.022;
    eye=lerp(eye,squint,pout*(1-close));
    float squeeze=length(float2(ex-.046+1.39*clamp(abs(y-.073),0,.061),
                      max(0,abs(y-.073)-.061)))-.023;
    eye=lerp(eye,squeeze,shut);
    float bx=clamp(ex,-.047,.044);
    float brow=length(float2(ex-bx,y+.054-.477*bx-.002*signX))-.017;
    eye=min(eye,brow+.11*(1-trouble));
    float nose=oval(float2(x,y-.082),float2(.076,.059));
    float stalk=length(float2(x,y-clamp(y,.082,.228)))-.037;
    float limit=.206-.026*oh-.049*trouble-.034*pout;
    float2 a0=float2(0,.204),a1=float2(limit,.221-.016*happy+.053*trouble+.032*pout);
    float2 chord=a1-a0;
    float2 normal=float2(-chord.y,chord.x)/length(chord);
    float2 c=(a0+a1)*.5-(.115+.283*trouble+.324*pout)*normal;
    float2 mid=float2(x,y)-c;
    float r=length(a0-c);
    float nearestX=clamp(c.x+r*mid.x/max(length(mid),.0001),0,limit);
    float2 edge=float2(nearestX,c.y+sqrt(max(.0,r*r-(nearestX-c.x)*(nearestX-c.x))));
    float w=length(float2(x,y)-edge)-.039;
    float bottom=c.y+sqrt(max(.0,r*r-(clamp(x,0,limit)-c.x)*(clamp(x,0,limit)-c.x)));
    float jaw=oval(float2(x,y-.25),float2(.107+.046*pant,.025+.147*pant));
    float joy=min(w,max(max(jaw,bottom-y),.023-.134*pant));
    float o=oval(float2(x,y-.312-.011*yawn),float2(.114+.042*yawn,.132+.038*yawn));
    float mouth=lerp(joy,o,max(oh,yawn));
    float face=min(min(nose,stalk),min(eye,mouth));
    float d=oval(float2(x,y-.281-.044*pant-.008*gesture.z),float2(.087,.056));
    float t=oval(float2(x,y-.242),float2(.099,.005+.127*pant));
    float tint=max(max(max(d,t),bottom+.028-y),.064-.138*pant);
    float tongue=lerp(tint,oval(float2(x,y-.334-.049*yawn),float2(.064+.027*yawn,.076)),max(oh,yawn));
    float tx=uv.x-(.076+.079*sin(lick*3.14))*(info.z>.5?-1:1);
    float ty=y-.279+.138*lick;
    float lickInk=oval(float2(tx+.241*ty,ty),float2(.059,.074))+.134*(1-lick);
    face=min(face,lickInk);
    tongue=min(tongue,lickInk+.013);
    float2 cheeks=float2((x-.349)/.123,(y-.201)/.072);
    float warm=saturate(1-dot(cheeks,cheeks))*gesture.y;
    coat=lerp(coat,float3(1,.614,.525),warm*warm*.79);
    float3 lines=float3(.156,.106,.101)*(.847+.153*light);
    lines=lerp(lines,float3(.986,.447,.373)*(.84+.16*light),ink(tongue,aa));
    float glint=ink(length(float2(ex+.018*signX,y-.049))-.018,aa*.69)*bright;
    lines=lerp(lines,float3(1,.974,.882),glint);
    return lerp(coat,lines,ink(face,aa));
}
float4 shade(VertexOut v) : SV_Target {
    float3 n=normalize(v.n);
    float3 viewer=float3(0,-info.x,info.y);
    float3 key=normalize(float3(-.69,-.55,.72));
    float3 fill=normalize(float3(.77,-.23,.44));
    float3 back=normalize(float3(.52,.81,.87));
    float facing=saturate(dot(n,viewer));
    float edge=1-facing;
    float3 albedo=v.tint.rgb;
    int mat=(int)(v.tint.a*255+.5);
    bool portrait=mat==8||mat==9;
    if(mat==10 && info.z>.5)albedo=float3(1,.493,.331);
    mat=portrait?mat-7:mat;
    float2 uv=float2(v.local.x,1.43-v.local.z);
    float aa=clamp(.54*max(length(ddx(uv)),length(ddy(uv))),.001,.029);
    bool soft=mat==1 || mat==2 || mat==7;
    float opacity=1;
    if(v.layer>.5 && v.layer<2.5){
        if((mat!=1 && mat!=2) || facing>.562 || dot(n,viewer)<-.06)discard;
        float edgeShade=1-smoothstep(.044,.36,facing);
        float fuzz=grain(floor(v.local*154)+v.layer*4);
        opacity=saturate(1.11-v.layer*.42)*edgeShade*(.37+.58*fuzz);
        if(opacity<.055)discard;
    }
    float2 ao=0;
    if(info.z<1.5) ao=lightOcclusion(v.p,n,key).xy;
    float diffuse=saturate((dot(n,key)+.46)/1.46);
    float sky=saturate(n.z*.5+.5);
    float warm=pow(saturate(dot(n,back)),2.15);
    float l2=saturate(dot(n,fill));
    float3 value=float3(.665,.617,.619)+sky*float3(.075,.103,.13)
               +(.342*diffuse+.065*l2)*(1-.66*ao.y)*float3(1,.974,.914);
    value+=float3(.05,.022,.014)*pow(saturate(-n.z),3);
    float ground=saturate(1-v.p.z*3.42);
    value*=exp2(-min(1.9,ao.x)*float3(.372,.466,.523)-ground*.269);
    float3 col=albedo*value;
    float rim=pow(edge,2.7);
    col+=albedo*float3(.274,.228,.161)*warm;
    float gloss=pow(saturate(dot(normalize(viewer+key),n)),22);
    if(soft){
        float fluff=(mat==1?1.0:mat==2?.87:.35);
        float fleck=grain(floor(v.local*244))-.5;
        float3 groom=portrait?v.local-float3(0,-.68,1.29):float3(.11,.36,-.91);
        float3 fdir=normalize(groom+float3(.001,0,0));
        float3 sampleAt=v.local*112;
        float rough=(tuft(sampleAt)+tuft(sampleAt+fdir*1.24)-1)*.5;
        float rootMask=portrait?smoothstep(.69,1.02,length(float2(uv.x/.45,(uv.y-.19)/.34))):1;
        float tuftSize=1-smoothstep(.0033,.0118,aa);
        col+=albedo*rootMask*fluff*(.126*rough*tuftSize-.017+.005*fleck);
        float velour=pow(edge,2)*(sky*.84+.1)*fluff;
        col+=(fleck*.028*fluff+.018*velour+.021*gloss)*(.35+.65*diffuse);
        col+=float3(1,.935,.855)*velour*.067;
        col+=float3(.94,.82,.81)*rim*.044;
        if(mat==1)col+=float3(-.011,-.009,.006)*(1-diffuse);
    }else if(mat==4 || mat==3){
        // The small glint in the bead eyes must stay legible at 100% scale.
        float dot1=saturate(dot(n,normalize(float3(-.335,-.78,.53))));
        float glint=pow(dot1,64);
        col=albedo*(.58+.34*diffuse)+float3(.033,.032,.041)*rim;
        col+=mat==4?(glint*.284+gloss*.041+warm*.087):gloss*.048;
    }else if(mat==5){
        col+=float3(.94,.77,.38)*(gloss*.48+rim*.19+warm*.47);
    }else{
        col+=gloss*.071+rim*.032;
    }
    if(v.layer>2.5){
        float strandLight=(v.layer-3-.231);
        float tip=1.0-smoothstep(.058,.82,facing);
        col*=1+.392*strandLight;
        col+=float3(.028,.026,.021)*tip*(.5+sky);
        opacity=.21+.44*tip;
    }
    // Gentle shoulder on bright colors, retaining separation along the white ears.
    float3 white=max(col-.92,0);
    col=min(.92,col)+white/(1+white*8.5);
    if(portrait && v.local.y<-.925 && abs(uv.x)<.526 && abs(uv.y)<.515)col=paintFace(col,uv,aa,diffuse);
    return float4(saturate(col),1)*opacity;
}

struct Quad {float4 pos:SV_POSITION;float2 local:TEXCOORD0;};
Quad base(uint id:SV_VertexID) {
    Quad v;
    float2 p=float2((id<<1)&2,id&2)*2-1;
    v.pos=float4(p,.98,1);
    v.local=(p-view.zw)/view.xy;
    return v;
}
float4 ground(Quad v):SV_Target {
    if(fx.w<.001)discard;
    float fade=0;
    // Soft, height-aware ambient shadow plus individual planted toes.
    [unroll] for(int j=0;j<8;j++) {
        float h=max(.0,occ[j].z-occ[j].w);
        float width=occ[j].w+.38*h;
        float2 d=v.local-float2(occ[j].x+.058*h,occ[j].y*info.y-.004);
        d/=max(.05,width)*float2(1,.231);
        float a=step(.001,occ[j].w)*exp2(-dot(d,d)*1.36)*saturate(1.0/(1+3.65*h));
        fade+=a*(j<4?.137:.284);
    }
    float a=min(.40,fade)*fx.w;
    if(a<.008)discard;
    return float4(.143,.074,.102,1)*a;
}
float seg(float2 p,float2 a,float2 b){
    float2 d=b-a;
    return length(p-a-d*saturate(dot(p-a,d)/dot(d,d)));
}
float4 dreams(Quad v):SV_Target {
    float alpha=0,edge=0;
    if(fx.x>.05){
        [unroll] for(int j=0;j<3;++j){
            float t=frac(info.w*.449+j*.333333);
            float s=.084+.084*t;
            float2 p=v.local-focus.xy-float2((info.z<.5?-1:1)*(.831+.125*sin(t*3.14)+.138*t),.557+.612*t);
            p=float2(p.x+.22*p.y,p.y-.22*p.x)/s;
            float z=min(seg(p,float2(-.417,.5),float2(.424,.5)),seg(p,float2(.424,.5),float2(-.417,-.5)));
            z=min(z,seg(p,float2(-.417,-.5),float2(.424,-.5)));
            float f=sin(t*3.141592)*fx.x;
            alpha=max(alpha,(1-smoothstep(.119,.24,z))*f);
            edge=max(edge,(1-smoothstep(.24,.38,z))*f);
        }
    }
    float4 res=float4(.284,.225,.366,1)*alpha+float4(.996,.962,.911,1)*(1-alpha)*edge;
    if(fx.z>.015){
        [unroll] for(int i=0;i<3;i++){
            float a=(i+1)*2.4;
            float k=frac(info.w*.89+.38*i);
            float2 t=float2(cos(a),sin(a)*.51+.5);
            float2 p=abs((v.local-focus.xy-float2(t.x*(1.10+k*.13),.789+.428*t.y))/.166);
            float d=(p.x+p.y*.73)+sqrt(p.x*p.y);
            float f=1-smoothstep(.84,.96,d);
            float m=fx.z*f*sin(3.14159*k);
            float3 c=lerp(float3(1,1,.93),float3(1,.74,.21),smoothstep(.31,.82,d));
            res=lerp(res,float4(c,1),m);
        }
    }
    if(res.a<.008)discard;
    return res;
}


// A fine triangular fibre with a point-shaped tip. Use deformed normals from
// the body itself and the same lighting model on both sides of each fibre.
VertexOut strand(VertexIn v, uint corner : SV_VertexID) {
    VertexOut o=skin(v,0);
    float3 n=normalize(o.n);
    float3 attr=v.p*471.56;
    float3 r=float3(grain(attr),grain(attr+2.32),grain(attr-15.4));
    float3 viewer=float3(0,-info.x,info.y);
    float facing=abs(dot(viewer,n));
    float3 comb=v.tint.a*255>7.5?normalize(v.p-float3(0,-1.45,1.36)):float3(0,.44,-.64);
    float3 dir=normalize(n+.53*comb+.84*(r-.5));
    float length3=(.010+.020*r.x+.010*r.y)*(info.z>.5?.874:1);
    float2 across=proj(dir);
    float2 side=float2(across.y,-across.x)/max(length(across),.001);
    float2 offset=side*(.49+.26*r.z)*clamp(gesture.w,.004,.013);
    if (corner==2) {
        o.pos.xy+=proj(dir)*length3*view.xy;
        o.pos.z+=.075*length3*(dir.y*info.x-dir.z*info.y);
        o.p+=dir*length3;
    } else {
        o.pos.xy+=offset*view.xy*(corner?1:-1);
    }
    o.layer=3+.30*r.z+.22*r.y;
    o.n=n+.21*(r-.5);
    return o;
}
